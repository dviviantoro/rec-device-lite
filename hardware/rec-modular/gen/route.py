"""Stage 2: grid maze router (A*) for the ground, low-voltage and bus nets.   route.py stage1.kicad_pcb stage2.kicad_pcb
Adapted from rec-modbus/gen/route.py.  Mains is routed by hand in stage 1 and left alone here.  Extra room is kept around mains and bus copper."""
import heapq, math, sys, time
from array import array
import pcbnew, design
from board_place import *

G = 0.2                                        # grid pitch, mm
NX, NY = int(round(W / G)) + 1, int(round(H / G)) + 1
N0 = NX * NY
CLR, VIA_D, VIA_DRILL, EDGE = 0.25, 0.9, 0.5, 0.8
GROUNDS = set()                                # ground is routed too, so no pad can be cut off from the planes
MAINS = {"/" + n for n in design.MAINS_NETS}
BUS = {"/" + n for n in design.BUS_NETS}
WIDTH = {"GND": 0.8, "+3V3": 0.6, "+5V": 1.2, "/+5V_DISP": 1.2}
DEFAULT_W = 0.4
FIRST = ["/BUS_SG", "/BUS_A", "/BUS_B", "/TERM", "+5V", "/+5V_DISP", "GND"]

def clearance(a, b):
    if a in MAINS or b in MAINS:
        return 8.0 if not (a in MAINS and b in MAINS) else 3.0
    if (a in BUS) != (b in BUS):
        return 3.0
    return CLR

board = pcbnew.LoadBoard(sys.argv[1])
MM = pcbnew.FromMM
def mm(v): return (pcbnew.ToMM(v.x) - OX, pcbnew.ToMM(v.y) - OY)
def V(x, y): return pcbnew.VECTOR2I(MM(OX + x), MM(OY + y))

# ---------------------------------------------------------------- copper already on the board
pads, segs, vias = [], [], []          # pads: (net, box, layers, centre); segs: (net, a, b, half width, layer); vias: (net, p, radius)
for fp in board.GetFootprints():
    for p in fp.Pads():
        if not (p.IsOnLayer(pcbnew.F_Cu) or p.IsOnLayer(pcbnew.B_Cu)) or fp.GetReference() in design.HOLES:
            continue
        bb = p.GetBoundingBox()
        box = (pcbnew.ToMM(bb.GetLeft()) - OX, pcbnew.ToMM(bb.GetTop()) - OY, pcbnew.ToMM(bb.GetRight()) - OX, pcbnew.ToMM(bb.GetBottom()) - OY)
        pads.append((p.GetNetname(), box, (0, 1) if p.HasHole() else (0,), mm(p.GetPosition())))
for t in board.GetTracks():
    if t.Type() == pcbnew.PCB_VIA_T:
        vias.append((t.GetNetname(), mm(t.GetPosition()), pcbnew.ToMM(t.GetWidth(pcbnew.F_Cu)) / 2))
    else:
        segs.append((t.GetNetname(), mm(t.GetStart()), mm(t.GetEnd()), pcbnew.ToMM(t.GetWidth()) / 2, 0 if t.GetLayer() == pcbnew.F_Cu else 1))
pads.sort(); segs.sort(); vias.sort()                      # KiCad's own order varies from run to run; ours must not
HOLE_XY = [PLACE[h][:2] for h in design.HOLES]
NETOBJ = {n.GetNetname(): n for n in board.GetNetInfo().NetsByNetcode().asdict().values()}

# ---------------------------------------------------------------- rasterising
def span(grid, base, iy, x0, x1, val=1):
    a, b = max(0, math.ceil(x0 / G - 1e-6)), min(NX - 1, math.floor(x1 / G + 1e-6))
    if b >= a:
        s = base + iy * NX
        grid[s + a:s + b + 1] = bytes([val]) * (b - a + 1)

def rows(y0, y1):
    return range(max(0, math.ceil(y0 / G - 1e-6)), min(NY - 1, math.floor(y1 / G + 1e-6)) + 1)

def paint_box(grid, layer, box, r, val=1):
    x0, y0, x1, y1 = box
    for iy in rows(y0 - r, y1 + r):
        y = iy * G
        dy = max(y0 - y, 0, y - y1)
        dx = math.sqrt(max(r * r - dy * dy, 0))
        span(grid, layer * N0, iy, x0 - dx, x1 + dx, val)

def paint_capsule(grid, layer, a, b, r, val=1):
    (ax, ay), (bx, by) = a, b
    L = math.hypot(bx - ax, by - ay)
    nx, ny = ((-(by - ay) / L * r, (bx - ax) / L * r) if L else (0, 0))
    edges = [((ax + nx, ay + ny), (bx + nx, by + ny)), ((ax - nx, ay - ny), (bx - nx, by - ny))] if L else []
    for iy in rows(min(ay, by) - r, max(ay, by) + r):
        y = iy * G
        xs = []
        for cx, cy in (a, b):
            if abs(y - cy) <= r:
                d = math.sqrt(r * r - (y - cy) ** 2)
                xs += [cx - d, cx + d]
        for (px, py), (qx, qy) in edges:
            if min(py, qy) <= y <= max(py, qy) and py != qy:
                xs.append(px + (qx - px) * (y - py) / (qy - py))
        if xs:
            span(grid, layer * N0, iy, min(xs), max(xs), val)

def obstacles(netname, width):
    """blocked[cell] for the track centre, noVia[cell] for a via centre"""
    blocked, novia = bytearray(2 * N0), bytearray(2 * N0)
    for n, box, layers, _ in pads:
        c = clearance(netname, n) if n else max(clearance(netname, n), 0.7)       # unplated slots and holes
        if n != netname or not n:
            for l in layers:
                paint_box(blocked, l, box, c + width / 2 + 0.012)
        paint_box(novia, 0, box, VIA_D / 2 + (0.3 if n == netname else c) + 0.005)   # never a via in or against a pad
    for n, a, b, hw, l in segs:
        if n != netname:
            c = clearance(netname, n)
            paint_capsule(blocked, l, a, b, hw + c + width / 2 + 0.012)
            paint_capsule(novia, 0, a, b, hw + c + VIA_D / 2 + 0.012)
    for n, p, vr in vias:
        if n != netname:
            c = clearance(netname, n)
            for l in (0, 1):
                paint_capsule(blocked, l, p, p, vr + c + width / 2 + 0.012)
        paint_capsule(novia, 0, p, p, vr + VIA_D / 2 + (clearance(netname, n) if n != netname else 0.25))
    e, ev = EDGE + width / 2, EDGE + VIA_D / 2
    for grid, edge, extra in ((blocked, e, width / 2), (novia, ev, VIA_D / 2)):
        layers = (0, 1) if grid is blocked else (0,)
        for l in layers:
            boxes = [(-9, -9, W + 9, edge), (-9, H - edge, W + 9, H + 9), (-9, -9, edge, H + 9), (W - edge, -9, W + 9, H + 9),
                     (-9, MAINS_Y - extra, MAINS_X + extra, H + 9)]                    # the mains corner
            for x0, y0, x1, y1 in boxes:
                for iy in rows(y0, y1):
                    span(grid, l * N0, iy, x0, x1)
            for hx, hy in HOLE_XY:
                paint_capsule(grid, l, (hx, hy), (hx, hy), 3.5 + extra + 0.02)
    return blocked, novia

# ---------------------------------------------------------------- what is already connected
def inbox(p, box, tol=0.0):
    return box[0] - tol <= p[0] <= box[2] + tol and box[1] - tol <= p[1] <= box[3] + tol
def dseg(p, a, b):
    (ax, ay), (bx, by), (px, py) = a, b, p
    L = (bx - ax) ** 2 + (by - ay) ** 2
    t = 0 if L == 0 else max(0, min(1, ((px - ax) * (bx - ax) + (py - ay) * (by - ay)) / L))
    return math.hypot(px - ax - t * (bx - ax), py - ay - t * (by - ay))

def touches(u, v):
    if not set(u["layers"]) & set(v["layers"]):
        return False
    for a, b in ((u, v), (v, u)):
        for p in a["anchors"]:
            if b["kind"] == "pad" and inbox(p, b["box"], 0.001):
                return True
            if b["kind"] == "seg" and dseg(p, b["a"], b["b"]) <= b["hw"] * 0.9:
                return True
            if b["kind"] == "via" and math.dist(p, b["p"]) <= b["r"] * 0.9:
                return True
    return False

def clusters(netname):
    items = [{"kind": "pad", "box": box, "layers": layers, "anchors": [c], "c": c} for n, box, layers, c in pads if n == netname]
    items += [{"kind": "seg", "a": a, "b": b, "hw": hw, "layers": (l,), "anchors": [a, b]} for n, a, b, hw, l in segs if n == netname]
    items += [{"kind": "via", "p": p, "r": r, "layers": (0, 1), "anchors": [p]} for n, p, r in vias if n == netname]
    root = list(range(len(items)))
    def find(i):
        while root[i] != i:
            root[i] = root[root[i]]
            i = root[i]
        return i
    for i in range(len(items)):
        for j in range(i + 1, len(items)):
            if find(i) != find(j) and touches(items[i], items[j]):
                root[find(i)] = find(j)
    out = {}
    for i, it in enumerate(items):
        out.setdefault(find(i), []).append(it)
    return list(out.values())

def cells(item, blocked, width):
    out = []
    if item["kind"] == "pad":
        x0, y0, x1, y1 = item["box"]
        mx, my = min(width / 2, (x1 - x0) / 2 - 0.05), min(width / 2, (y1 - y0) / 2 - 0.05)
        for l in item["layers"]:
            for iy in rows(y0 + my, y1 - my):
                for ix in range(math.ceil((x0 + mx) / G), math.floor((x1 - mx) / G) + 1):
                    out.append(l * N0 + iy * NX + ix)
    else:
        a, b = (item["a"], item["b"]) if item["kind"] == "seg" else (item["p"], item["p"])
        steps = max(1, int(math.dist(a, b) / G))
        for i in range(steps + 1):
            x, y = a[0] + (b[0] - a[0]) * i / steps, a[1] + (b[1] - a[1]) * i / steps
            for l in item["layers"]:
                out.append(l * N0 + int(round(y / G)) * NX + int(round(x / G)))
    return [c for c in out if not blocked[c]]

# ---------------------------------------------------------------- A*
DIRS = [(1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)]
STEP = [(dx + dy * NX, 1.0 if not (dx and dy) else 1.41421) for dx, dy in DIRS]
VIA_COST, BOTTOM = 30.0, 1.15
INF = float("inf")

def search(sources, targets, blocked, novia, extra):
    goal = set(targets)
    xs, ys = [c % NX for c in targets], [(c % N0) // NX for c in targets]
    tx0, tx1, ty0, ty1 = min(xs), max(xs), min(ys), max(ys)
    def h(c):
        x, y = c % NX, (c % N0) // NX
        dx = tx0 - x if x < tx0 else (x - tx1 if x > tx1 else 0)
        dy = ty0 - y if y < ty0 else (y - ty1 if y > ty1 else 0)
        return dx + dy - 0.5858 * (dx if dx < dy else dy)
    g = array("d", [INF]) * (2 * N0)
    came = array("i", [-1]) * (2 * N0)
    heap = []
    for c in sources:
        g[c] = 0.0
        heap.append((h(c), 0.0, c, -1))
    heapq.heapify(heap)
    while heap:
        _, cost, c, d = heapq.heappop(heap)
        if cost > g[c]:
            continue
        if c in goal:
            path = [c]
            while came[path[-1]] >= 0:
                path.append(came[path[-1]])
            return path[::-1]
        layer = c // N0
        mult = BOTTOM if layer else 1.0
        for k, (off, step) in enumerate(STEP):
            n = c + off
            if blocked[n]:
                continue
            ng = cost + step * mult * (extra.get(n, 1.0) if extra else 1.0) + (0.2 if d >= 0 and d != k else 0.0)
            if ng < g[n]:
                g[n], came[n] = ng, c
                heapq.heappush(heap, (ng + h(n), ng, n, k))
        if not novia[c % N0]:
            n = c + N0 if layer == 0 else c - N0
            if not blocked[n] and not blocked[c]:
                ng = cost + VIA_COST
                if ng < g[n]:
                    g[n], came[n] = ng, c
                    heapq.heappush(heap, (ng + h(n), ng, n, -1))
    return None

def xy(c):
    return (round((c % NX) * G, 3), round(((c % N0) // NX) * G, 3))

def corners(path):
    """merge straight runs"""
    out = [path[0]]
    for a, b, c in zip(path, path[1:], path[2:]):
        if b - a != c - b:
            out.append(b)
    out.append(path[-1])
    return out

def clear_line(a, b, layer, blocked):
    steps = max(1, int(math.dist(a, b) / (G / 2)))
    return all(not blocked[layer * N0 + int(round((a[1] + (b[1] - a[1]) * i / steps) / G)) * NX + int(round((a[0] + (b[0] - a[0]) * i / steps) / G))] for i in range(steps + 1))

def add_path(netname, path, width, blocked, ends):
    runs, run = [], [path[0]]
    for c in path[1:]:
        if c // N0 != run[-1] // N0:
            runs.append(run)
            vias.append((netname, xy(c), VIA_D / 2))
            new.append(("via", netname, xy(c)))
            run = [c]
        else:
            run.append(c)
    runs.append(run)
    for i, run in enumerate(runs):
        layer = run[0] // N0
        pts = [xy(c) for c in corners(run)] if len(run) > 1 else [xy(run[0])]
        for at in (0, -1):          # run the ends on into the pad centre when that is clear
            if (at == 0 and i == 0) or (at == -1 and i == len(runs) - 1):
                end = pts[at]
                for it in ends:
                    if it["kind"] == "pad" and layer in it["layers"] and inbox(end, it["box"]) and clear_line(end, it["c"], layer, blocked):
                        centre = (round(it["c"][0], 4), round(it["c"][1], 4))
                        if math.dist(end, centre) > 0.02:
                            pts.insert(0 if at == 0 else len(pts), centre)
                        break
        for a, b in zip(pts, pts[1:]):
            if math.dist(a, b) > 0.005:
                segs.append((netname, a, b, width / 2, layer))
                new.append(("seg", netname, a, b, width, layer))

def route_net(netname, new_extra):
    width = WIDTH.get(netname, DEFAULT_W)
    while True:
        cl = clusters(netname)
        if len(cl) == 1:
            return True
        cl.sort(key=lambda c: -len(c))
        done = False
        for w in [width] + ([DEFAULT_W] if width > DEFAULT_W else []):
            blocked, novia = obstacles(netname, w)
            src = [x for it in cl[0] for x in cells(it, blocked, w)]
            dst = [x for c in cl[1:] for it in c for x in cells(it, blocked, w)]
            if not src or not dst:
                continue
            path = search(src, dst, blocked, novia, new_extra)
            if path:
                add_path(netname, path, w, blocked, [it for c in cl for it in c])
                if w != width:
                    necked.add((netname, w))
                done = True
                break
        if not done:
            return False

names = sorted({n for n, *_ in pads if n and n not in GROUNDS and n not in MAINS and not n.startswith("unconnected")})
def spread(n):
    pts = [c for m, b, l, c in pads if m == n]
    return (max(p[0] for p in pts) - min(p[0] for p in pts)) + (max(p[1] for p in pts) - min(p[1] for p in pts))
order = [n for n in FIRST if n in names] + sorted((n for n in names if n not in FIRST), key=spread)

base = (len(segs), len(vias))
for attempt in range(25):
    del segs[base[0]:], vias[base[1]:]
    new, necked, failed = [], set(), None
    t0 = time.time()
    for n in order:
        if not route_net(n, None):
            failed = n
            break
    print(f"attempt {attempt + 1}: {'all routed' if not failed else 'stuck on ' + failed} ({time.time() - t0:.0f} s)", flush=True)
    if not failed:
        break
    order.remove(failed)
    order.insert(0, failed)
else:
    sys.exit("router gave up")

for item in new:
    if item[0] == "via":
        v = pcbnew.PCB_VIA(board); v.SetPosition(V(*item[2])); v.SetWidth(MM(VIA_D)); v.SetDrill(MM(VIA_DRILL)); v.SetNet(NETOBJ[item[1]]); board.Add(v)
    else:
        _, n, a, b, w, l = item
        t = pcbnew.PCB_TRACK(board); t.SetStart(V(*a)); t.SetEnd(V(*b)); t.SetWidth(MM(w)); t.SetLayer(pcbnew.F_Cu if l == 0 else pcbnew.B_Cu); t.SetNet(NETOBJ[n]); board.Add(t)
board.BuildConnectivity()
pcbnew.SaveBoard(sys.argv[2], board)
print(f"added {sum(1 for i in new if i[0] == 'seg')} segments and {sum(1 for i in new if i[0] == 'via')} vias; narrower than planned: {sorted(necked) or 'none'}")
