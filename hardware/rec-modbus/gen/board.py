"""Stage 1: footprints, nets, outline, hand-routed power, keepouts.  Output: stage1.kicad_pcb"""
import json, math, sys, pcbnew, design, symlib
from board_place import *

FPDIR = "/Applications/KiCad/KiCad.app/Contents/SharedSupport/footprints"
MM = pcbnew.FromMM
def V(x, y): return pcbnew.VECTOR2I(MM(OX + x), MM(OY + y))

# net names exactly as KiCad's netlist writes them (local labels get a leading "/")
tree = symlib.parse(open("../work/netlist.net").read())
PADNET = {}
for sec in tree:
    if isinstance(sec, list) and sec[0] == "nets":
        for n in sec[1:]:
            name = [c for c in n if isinstance(c, list) and c[0] == "name"][0][1].strip('"')
            for c in n:
                if isinstance(c, list) and c[0] == "node":
                    f = {x[0]: x[1].strip('"') for x in c if isinstance(x, list) and len(x) > 1}
                    PADNET[(f["ref"], f["pin"])] = name

board = pcbnew.NewBoard(sys.argv[1])
nets = {}
def net(name):
    if name not in nets:
        ni = pcbnew.NETINFO_ITEM(board, name)
        board.Add(ni)
        nets[name] = ni
    return nets[name]

UUIDS = json.load(open("uuids.json"))
fps = {}
for ref, (value, sym, fpid, lcsc, pins) in design.PARTS.items():
    lib, name = fpid.split(":")
    fp = pcbnew.FootprintLoad(f"{FPDIR}/{lib}.pretty", name)
    fp.SetFPID(pcbnew.LIB_ID(lib, name))
    fp.SetReference(ref)
    fp.SetValue(value)
    x, y, rot = PLACE[ref]
    board.Add(fp)
    fp.SetPosition(V(x, y))
    fp.SetOrientationDegrees(rot)
    fp.SetPath(pcbnew.KIID_PATH("/" + UUIDS[ref]))
    fp.SetField("LCSC", lcsc or "")
    fp.GetField("LCSC").SetVisible(False)
    if not lcsc:
        fp.SetExcludedFromBOM(True)
    fp.SetField("Datasheet", "~"); fp.GetField("Datasheet").SetVisible(False)
    for pad in fp.Pads():
        key = (ref, pad.GetNumber())
        if key in PADNET:
            pad.SetNet(net(PADNET[key]))
    fps[ref] = fp

# 3D stand-ins for the parts KiCad ships no model for
def model(ref, path, scale=(1, 1, 1)):
    m = pcbnew.FP_3DMODEL()
    m.m_Filename = "${KICAD10_3DMODEL_DIR}/" + path
    m.m_Scale.x, m.m_Scale.y, m.m_Scale.z = scale
    fps[ref].Models().clear()
    fps[ref].Add3DModel(m)
for ref in ("J1", "J2", "J3"):
    model(ref, "TerminalBlock_Phoenix.3dshapes/TerminalBlock_Phoenix_MKDS-1,5-2_1x02_P5.00mm_Horizontal.step")
model("J4", "TerminalBlock_Phoenix.3dshapes/TerminalBlock_Phoenix_MKDS-1,5-3_1x03_P5.00mm_Horizontal.step")
model("F1", "Resistor_SMD.3dshapes/R_2512_6332Metric.step", (1.17, 1.6, 1.3))

# ------------------------------------------------------------------ outline: 3 mm rounded corners
def seg(a, b, layer=pcbnew.Edge_Cuts, w=0.1):
    s = pcbnew.PCB_SHAPE(board); s.SetShape(pcbnew.SHAPE_T_SEGMENT); s.SetStart(V(*a)); s.SetEnd(V(*b)); s.SetLayer(layer); s.SetWidth(MM(w)); board.Add(s)
def arc(a, mid, b):
    s = pcbnew.PCB_SHAPE(board); s.SetShape(pcbnew.SHAPE_T_ARC); s.SetArcGeometry(V(*a), V(*mid), V(*b)); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(MM(0.1)); board.Add(s)
R = 3.0; k = R * (1 - math.cos(math.pi / 4))
seg((R, 0), (W - R, 0)); arc((W - R, 0), (W - k, k), (W, R)); seg((W, R), (W, H - R)); arc((W, H - R), (W - k, H - k), (W - R, H))
seg((W - R, H), (R, H)); arc((R, H), (k, H - k), (0, H - R)); seg((0, H - R), (0, R)); arc((0, R), (k, k), (R, 0))

# ------------------------------------------------------------------ keepouts: isolation strip and around the screw heads
def rule_area(points, name, tracks=True, vias=True, pour=True):
    z = pcbnew.ZONE(board)
    z.SetIsRuleArea(True)
    z.SetZoneName(name)
    z.SetDoNotAllowTracks(tracks); z.SetDoNotAllowVias(vias); z.SetDoNotAllowZoneFills(pour)
    z.SetDoNotAllowPads(False); z.SetDoNotAllowFootprints(False)
    ls = pcbnew.LSET(); ls.AddLayer(pcbnew.F_Cu); ls.AddLayer(pcbnew.B_Cu); z.SetLayerSet(ls)
    ol = z.Outline(); ol.NewOutline()
    for p in points:
        ol.Append(V(*p).x, V(*p).y)
    board.Add(z)
rule_area([(BAR_L, 0), (BAR_R, 0), (BAR_R, H), (BAR_L, H)], "isolation barrier")
for h in design.HOLES:
    cx, cy, _ = PLACE[h]
    rule_area([(cx + 3.5 * math.cos(a * math.pi / 8), cy + 3.5 * math.sin(a * math.pi / 8)) for a in range(16)], "screw " + h)

# ------------------------------------------------------------------ hand-routed power (wide, short; the router leaves it alone)
def pad(ref, num, nth=0):
    ps = [p for p in fps[ref].Pads() if p.GetNumber() == str(num)]
    p = ps[nth].GetPosition()
    return (round(pcbnew.ToMM(p.x) - OX, 4), round(pcbnew.ToMM(p.y) - OY, 4))

def track(netname, points, width, layer=pcbnew.F_Cu):
    for a, b in zip(points, points[1:]):
        if a == b: continue
        t = pcbnew.PCB_TRACK(board); t.SetStart(V(*a)); t.SetEnd(V(*b)); t.SetWidth(MM(width)); t.SetLayer(layer); t.SetNet(nets[netname]); board.Add(t)

# 24 V input chain
a, b = pad("J1", 1), pad("F1", 1)
track("/VIN_RAW", [a, (8.6, a[1]), (b[0] - 0.4, b[1]), b], 1.6)
a, b, c = pad("F1", 2), pad("D1", 1), pad("D2", 2)
track("/VIN_FUSED", [a, (22.8, a[1]), c], 1.6); track("/VIN_FUSED", [(22.8, a[1]), b], 1.6)
# VIN: D2 cathode -> C1 -> C2/C3 -> C4 -> U1 pins 2 and 3
d, c1 = pad("D2", 1), pad("C1", 1)
track("/VIN", [d, c1], 1.8)
c2, c3, c4, u2, u3 = pad("C2", 1), pad("C3", 1), pad("C4", 1), pad("U1", 2), pad("U1", 3)
track("/VIN", [c1, (c1[0], 15.8), (34.0, 18.6), (34.0, 21.5)], 1.8)
track("/VIN", [(34.0, 21.5), c3, c2], 1.8)
track("/VIN", [(34.0, 21.5), (34.0, 22.6), c4], 0.8)
track("/VIN", [c4, (36.4, u2[1]), u2], 0.6)
track("/VIN", [(36.4, u2[1]), (36.4, u3[1]), u3], 0.6)
track("/VIN", [c2, (26.0, c2[1]), (26.0, pad("TP1", 1)[1] + 1.0), pad("TP1", 1)], 0.5)
# switch node: U1.8 -> D3 cathode -> L1; bootstrap
sw, k, l1 = pad("U1", 8), pad("D3", 1), pad("L1", 1)
track("/SW", [sw, (43.6, sw[1]), (44.6, k[1]), k], 0.7)
track("/SW", [k, (50.0, k[1]), l1], 2.0)
c5b, c5s, boot = pad("C5", 1), pad("C5", 2), pad("U1", 1)
track("/BOOT", [boot, (38.2, boot[1]), (38.2, c5b[1] + 0.6), c5b], 0.4)
track("/SW", [c5s, (42.0, c5s[1]), (43.0, c5s[1] + 1.0), (43.0, sw[1]), sw], 0.5)
# +5 V: inductor -> output capacitors
l2, p7, p8, p9 = pad("L1", 2), pad("C7", 1), pad("C8", 1), pad("C9", 1)
track("+5V", [l2, (p7[0] + 1.6, l2[1] + 1.6), (p7[0] + 1.6, p9[1]), p9], 1.4)
track("+5V", [(p7[0] + 1.6, p7[1]), p7], 1.4); track("+5V", [(p7[0] + 1.6, p8[1]), p8], 1.4)
# +5 V on to the display terminal (bottom layer, away from the switch node) and to the 3V3 regulator
def via(netname, at, size=0.8, drill=0.4):
    v = pcbnew.PCB_VIA(board); v.SetPosition(V(*at)); v.SetWidth(MM(size)); v.SetDrill(MM(drill)); v.SetNet(nets[netname]); board.Add(v)
vs = [(59.9, 31.3), (59.9, 32.8), (59.9, 34.3)]
track("+5V", [p9, (59.9, p9[1]), vs[2]], 1.2); track("+5V", [(59.9, p9[1]), vs[0]], 1.2)
for v_ in vs: via("+5V", v_, 1.0, 0.5)
j2 = pad("J2", 1)
track("+5V", [vs[2], (59.9, 34.6), (56.5, 34.6), (22.0, 34.6), (16.0, 40.6), j2], 1.6, pcbnew.B_Cu)
track("+5V", [vs[0], vs[2]], 1.2, pcbnew.B_Cu)
u2in, c10 = pad("U2", 3), pad("C10", 1)
via("+5V", (40.2, 37.9), 1.0, 0.5); via("+5V", (38.9, 37.9), 1.0, 0.5)
track("+5V", [(40.2, 37.9), (38.9, 37.9)], 1.0); track("+5V", [(40.2, 37.9), (40.2, 34.6)], 1.2, pcbnew.B_Cu); track("+5V", [(38.9, 37.9), (38.9, 34.6)], 1.2, pcbnew.B_Cu)
track("+5V", [(40.2, 37.9), c10], 1.0); track("+5V", [c10, u2in], 0.9)

# keep GND_VISO and the isolated supply local to U4 (ADI: pins 11/14 reach the ground plane only through FB2)
p11, p14 = pad("U4", 11), pad("U4", 14)
track("/GND_VISO", [p14, (71.4, p14[1])], 0.5)

# ------------------------------------------------------------------ vias under the regulator's thermal pad
for dx in (-0.65, 0.65):
    for dy in (-0.9, 0.0, 0.9):
        cx, cy, _ = PLACE["U1"]
        via("GND", (cx + dx, cy + dy), 0.6, 0.3)

# areas where the isolated ground plane must not reach (ADI: keep it away from the VISOOUT / GND_VISO nodes and ferrites)
NOPOUR = (BAR_R, 43.2, 80.2, 51.2)
x1, y1, x2, y2 = NOPOUR
rule_area([(x1, y1), (x2, y1), (x2, y2), (x1, y2)], "no plane at VISOOUT", tracks=False, vias=False, pour=True)

# ------------------------------------------------------------------ one via to the ground plane for every surface-mount ground pad
GROUNDS = ("GND", "/GND_ISO", "GND_ISO")
def box(p):
    bb = p.GetBoundingBox()
    return (pcbnew.ToMM(bb.GetLeft()) - OX, pcbnew.ToMM(bb.GetTop()) - OY, pcbnew.ToMM(bb.GetRight()) - OX, pcbnew.ToMM(bb.GetBottom()) - OY)
def d_box(pt, b):
    return math.hypot(max(b[0] - pt[0], 0, pt[0] - b[2]), max(b[1] - pt[1], 0, pt[1] - b[3]))
def d_seg(pt, a, b):
    ax, ay = a; bx, by = b; px, py = pt
    L = (bx - ax) ** 2 + (by - ay) ** 2
    t = 0 if L == 0 else max(0, min(1, ((px - ax) * (bx - ax) + (py - ay) * (by - ay)) / L))
    return math.hypot(px - ax - t * (bx - ax), py - ay - t * (by - ay))

allpads = [(ref, p.GetNumber(), box(p), p.GetNetname(), p.HasHole()) for ref, f in fps.items() for p in f.Pads()]
segs, viapts = [], []
def mm(v): return (pcbnew.ToMM(v.x) - OX, pcbnew.ToMM(v.y) - OY)
for t in board.GetTracks():
    if t.Type() == pcbnew.PCB_VIA_T:
        viapts.append((mm(t.GetPosition()), pcbnew.ToMM(t.GetWidth(pcbnew.F_Cu)) / 2, t.GetNetname()))
    else:
        segs.append((mm(t.GetStart()), mm(t.GetEnd()), pcbnew.ToMM(t.GetWidth()) / 2, t.GetNetname()))

def via_ok(pt, netname, ref, num):
    r = 0.3
    x, y = pt
    if not (0.8 < x < W - 0.8 and 0.8 < y < H - 0.8): return False
    iso = netname != "GND"
    if not iso and x > BAR_L - 0.5: return False
    if iso and x < BAR_R + 0.5: return False
    if iso and NOPOUR[0] - 0.4 < x < NOPOUR[2] + 0.4 and NOPOUR[1] - 0.4 < y < NOPOUR[3] + 0.4: return False
    for h in design.HOLES:
        if math.hypot(x - PLACE[h][0], y - PLACE[h][1]) < 3.9: return False
    for pref, pnum, b, pn, hole in allpads:
        if d_box(pt, b) < r + (0.25 if pn != netname else 0.15): return False
    for a, b, hw, n in segs:
        if d_seg(pt, a, b) < r + hw + (0.25 if n != netname else 0.1): return False
    for c, vr, n in viapts:
        if math.dist(pt, c) < r + vr + 0.25: return False
    return True

def stub_ok(a, b, hw, netname, ref, num):
    for i in range(0, 21):
        pt = (a[0] + (b[0] - a[0]) * i / 20, a[1] + (b[1] - a[1]) * i / 20)
        for pref, pnum, bx, pn, hole in allpads:
            if (pref, pnum) != (ref, num) and pn != netname and d_box(pt, bx) < hw + 0.2: return False
        for sa, sb, shw, n in segs:
            if n != netname and d_seg(pt, sa, sb) < hw + shw + 0.2: return False
        for c, vr, n in viapts:
            if n != netname and math.dist(pt, c) < hw + vr + 0.2: return False
    return True

failed = []
HEAVY = {"D1": 3, "D3": 4, "C1": 3, "C2": 3, "C3": 3, "C7": 3, "C8": 3, "C9": 3}      # pads that carry real current
for ref, f in fps.items():
    for p in f.Pads():
        n = p.GetNetname()
        if n not in GROUNDS or p.HasHole() or (ref == "U1" and p.GetNumber() == "9"): continue
        c = mm(p.GetPosition()); b = box(p)
        hw = min(0.4 if ref in HEAVY else 0.25, min(b[2] - b[0], b[3] - b[1]) / 2)
        placed = 0
        for dist in [x * 0.1 for x in range(8, 41)]:
            for ang in (0, 90, 180, 270, 45, 135, 225, 315, 22, 68, 112, 158, 202, 248, 292, 338):
                pt = (round(c[0] + dist * math.cos(math.radians(ang)), 3), round(c[1] + dist * math.sin(math.radians(ang)), 3))
                if placed < HEAVY.get(ref, 1) and via_ok(pt, n, ref, p.GetNumber()) and stub_ok(c, pt, hw, n, ref, p.GetNumber()):
                    track(n, [c, pt], hw * 2); via(n, pt, 0.6, 0.3)
                    segs.append((c, pt, hw, n)); viapts.append((pt, 0.3, n))
                    placed += 1
        if not placed: failed.append(f"{ref}.{p.GetNumber()}")
        elif placed < HEAVY.get(ref, 1): print(f"  only {placed} ground vias fit at {ref}.{p.GetNumber()}")
print("ground fan-out failed for:", failed)

# ------------------------------------------------------------------ design rules used by the router
ds = board.GetDesignSettings()
dc = ds.m_NetSettings.GetDefaultNetclass()
dc.SetTrackWidth(MM(0.25)); dc.SetClearance(MM(0.2)); dc.SetViaDiameter(MM(0.6)); dc.SetViaDrill(MM(0.3))
board.BuildConnectivity()
pcbnew.SaveBoard(sys.argv[1], board)

print("stage 1:", len(fps), "footprints,", len(nets), "nets,", len(board.GetTracks()), "hand-placed tracks and vias")
