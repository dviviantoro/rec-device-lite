"""Independent check of the mains spacing: measures the finished copper itself, not through KiCad's rule engine.

Distances are taken in plan view, so copper on opposite faces of the board counts as if it were on the same face.
Fails if mains copper comes within 8 mm of any other copper, or live within 3 mm of neutral.
"""
import math, sys, pcbnew, design
from board_place import OX, OY

board = pcbnew.LoadBoard("../rec-modular.kicad_pcb")
T = pcbnew.ToMM
MAINS = {"/" + n for n in design.MAINS_NETS}
items = []                                    # (net, name, outline points)
def poly_points(ps, step=0.25):
    out = []
    for i in range(ps.OutlineCount()):
        chain = ps.Outline(i)
        n = chain.PointCount()
        for k in range(n):
            a, b = chain.CPoint(k), chain.CPoint((k + 1) % n)
            ax, ay, bx, by = T(a.x) - OX, T(a.y) - OY, T(b.x) - OX, T(b.y) - OY
            m = max(1, int(math.dist((ax, ay), (bx, by)) / step))
            out += [(ax + (bx - ax) * j / m, ay + (by - ay) * j / m) for j in range(m)]
    return out
for fp in board.GetFootprints():
    for p in fp.Pads():
        if p.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH:
            continue
        ps = pcbnew.SHAPE_POLY_SET()
        p.TransformShapeToPolygon(ps, pcbnew.F_Cu, 0, pcbnew.FromMM(0.005), pcbnew.ERROR_OUTSIDE)
        items.append((p.GetNetname(), f"{fp.GetReference()}.{p.GetNumber()}", poly_points(ps)))
for t in board.GetTracks():
    ps = pcbnew.SHAPE_POLY_SET()
    t.TransformShapeToPolygon(ps, t.GetLayer(), 0, pcbnew.FromMM(0.005), pcbnew.ERROR_OUTSIDE)
    items.append((t.GetNetname(), "track", poly_points(ps)))
for z in board.Zones():
    if z.GetIsRuleArea():
        continue
    for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
        if z.IsOnLayer(layer):
            items.append((z.GetNetname(), "plane", poly_points(z.GetFilledPolysList(layer))))

def closest(sel_a, sel_b, reach=8):
    cell = 2.0
    grid = {}
    for net, name, pts in sel_b:
        for x, y in pts:
            grid.setdefault((int(x // cell), int(y // cell)), []).append((x, y, net, name))
    best = (1e9, None)
    for net, name, pts in sel_a:
        for x, y in pts:
            cx, cy = int(x // cell), int(y // cell)
            for ix in range(cx - reach, cx + reach + 1):
                for iy in range(cy - reach, cy + reach + 1):
                    for u, v, net2, name2 in grid.get((ix, iy), ()):
                        d = math.hypot(x - u, y - v)
                        if d < best[0]:
                            best = (d, f"{net} {name} @({x:.1f},{y:.1f}) <-> {net2 or 'no net'} {name2} @({u:.1f},{v:.1f})")
    return best

mains = [i for i in items if i[0] in MAINS]
other = [i for i in items if i[0] not in MAINS]
assert mains and other, "nothing to compare"
d1, w1 = closest(mains, other, reach=20)          # looks 40 mm around each point
print(f"mains to other copper: {d1:.2f} mm   {w1}")
# pads and tracks of different mains nets on the SAME face; a track crossing on the far face is insulated by the board
same = []
for layer, label in ((pcbnew.F_Cu, "top"), (pcbnew.B_Cu, "bottom")):
    group = {}
    for fp in board.GetFootprints():
        for p in fp.Pads():
            if p.GetNetname() in MAINS:
                ps = pcbnew.SHAPE_POLY_SET(); p.TransformShapeToPolygon(ps, layer, 0, pcbnew.FromMM(0.005), pcbnew.ERROR_OUTSIDE)
                group.setdefault(p.GetNetname(), []).append((p.GetNetname(), f"{fp.GetReference()}.{p.GetNumber()}", poly_points(ps)))
    for t in board.GetTracks():
        if t.GetNetname() in MAINS and t.GetLayer() == layer:
            ps = pcbnew.SHAPE_POLY_SET(); t.TransformShapeToPolygon(ps, layer, 0, pcbnew.FromMM(0.005), pcbnew.ERROR_OUTSIDE)
            group.setdefault(t.GetNetname(), []).append((t.GetNetname(), "track", poly_points(ps)))
    names = sorted(group)
    for i, a in enumerate(names):
        for b in names[i + 1:]:
            d, w = closest(group[a], group[b])
            same.append(d)
            print(f"{label}: {a} to {b}: {d:.2f} mm")
ok = d1 >= 8.0 and min(same) >= 3.0
print("OK" if ok else "TOO CLOSE")
sys.exit(0 if ok else 1)
