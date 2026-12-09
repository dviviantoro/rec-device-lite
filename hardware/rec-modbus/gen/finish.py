"""Stage 3: ground planes, silkscreen, project rules.   finish.py stage2.kicad_pcb ../rec-modbus.kicad_pcb"""
import json, math, os, sys, pcbnew, design
from board_place import *

board = pcbnew.LoadBoard(sys.argv[1])
out = sys.argv[2]
MM = pcbnew.FromMM
def V(x, y): return pcbnew.VECTOR2I(MM(OX + x), MM(OY + y))
fps = {f.GetReference(): f for f in board.GetFootprints()}
nets = {n.GetNetname(): n for n in board.GetNetInfo().NetsByNetcode().asdict().values()}

# ------------------------------------------------------------------ ground planes, both layers, each on its own side of the barrier
def zone(netname, x1, x2, layer, name):
    z = pcbnew.ZONE(board)
    z.SetLayer(layer); z.SetNet(nets[netname]); z.SetZoneName(name)
    outline = z.Outline(); outline.NewOutline()
    for x, y in ((x1, 0.3), (x2, 0.3), (x2, H - 0.3), (x1, H - 0.3)):
        outline.Append(MM(OX + x), MM(OY + y))
    z.SetLocalClearance(MM(0.25)); z.SetMinThickness(MM(0.2))
    z.SetThermalReliefGap(MM(0.3)); z.SetThermalReliefSpokeWidth(MM(0.5))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
    z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    board.Add(z)
for layer, side in ((pcbnew.F_Cu, "top"), (pcbnew.B_Cu, "bottom")):
    zone("GND", 0.3, BAR_L, layer, f"GND {side}")
    zone("GND_ISO", BAR_R, W - 0.3, layer, f"GND_ISO {side}")
for p in fps["U1"].Pads():
    if p.GetNumber() == "9":
        p.SetLocalZoneConnection(pcbnew.ZONE_CONNECTION_FULL)

# ------------------------------------------------------------------ silkscreen labels
labels = []
def text(s, x, y, size=1.0, rot=0, layer=pcbnew.F_SilkS, bold=False):
    t = pcbnew.PCB_TEXT(board)
    t.SetText(s); t.SetPosition(V(x, y)); t.SetLayer(layer)
    t.SetTextSize(pcbnew.VECTOR2I(MM(size * 0.9), MM(size)))
    t.SetTextThickness(MM(0.2 if bold else 0.15))
    t.SetTextAngle(pcbnew.EDA_ANGLE(rot, pcbnew.DEGREES_T))
    if layer == pcbnew.B_SilkS:
        t.SetMirrored(True)
    board.Add(t)
    if layer == pcbnew.F_SilkS:
        labels.append(t)

def line(x1, y1, x2, y2, width=0.2):
    s = pcbnew.PCB_SHAPE(board, pcbnew.SHAPE_T_SEGMENT)
    s.SetStart(V(x1, y1)); s.SetEnd(V(x2, y2)); s.SetLayer(pcbnew.F_SilkS); s.SetWidth(MM(width)); board.Add(s)

# power input
text("+24V", 12.4, 12.5, 1.2, bold=True); text("0V", 11.6, 17.5, 1.2, bold=True)
text("9-36V DC", 5.4, 22.3, 1.0)
# display cable
for s, x in (("5V", 16.0), ("GND", 21.0), ("IO22", 28.2), ("IO35", 33.2)):
    text(s, x, 52.9, 1.1, bold=True)
text("TO DISPLAY", 18.5, 50.6, 1.2, bold=True)
# bus terminal
for s, y in (("A", 46.0), ("B", 41.0), ("SG", 36.0)):
    text(s, 84.9, y, 1.2, bold=True)
text("RS-485 MODBUS", 79.6, 54.2, 1.3, bold=True)
text("A=D+  B=D-", 79.6, 56.6, 1.1)
text("120R TERM", 80.5, 20.3, 1.1, bold=True)
# LEDs
for s, x in (("PWR", 49.2), ("TX", 53.8), ("RX", 58.4)):
    text(s, x, 11.1, 1.0, bold=True)
# test points
for s, x, y in (("VIN", 24.0, 21.1), ("5V", 59.2, 16.2), ("3V3", 53.0, 45.6), ("GND", 23.5, 38.3), ("DE", 43.0, 54.7),
                ("VISO", 73.5, 5.8), ("ISOG", 73.5, 15.2), ("A", 79.0, 5.8), ("B", 79.0, 15.2)):
    text(s, x, y, 0.9)
# barrier
for x in (BAR_L + 0.4, BAR_R - 0.4):
    for y1, y2 in ((1.0, 33.5), (50.5, H - 1.0)):
        y = y1
        while y < y2:
            line(x, y, x, min(y + 2.0, y2)); y += 3.2
text("ISOLATION BARRIER", 65.75, 17.0, 1.3, rot=90, bold=True)
text("NO COPPER", 65.75, 56.5, 1.0, rot=90)
# title
text("REC MODBUS INTERFACE", 49.0, 57.6, 1.5, bold=True)
text("for ESP32-3248S035   rev A", 49.0, 60.2, 1.0)
for s_, y, size in (("REC MODBUS INTERFACE  rev A", 10.0, 1.8), ("J1: 9-36 V DC    J2: 5V GND    J3: IO22 IO35", 13.8, 1.1),
                    ("J4: A(D+)  B(D-)  SG", 16.2, 1.1), ("Unplug J2 5V while the display is on USB", 19.0, 1.1),
                    ("Isolation is functional only. Not for mains.", 21.4, 1.1)):
    text(s_, 31.0, y, size, layer=pcbnew.B_SilkS, bold=size > 1.5)

# ------------------------------------------------------------------ reference designators: find a free spot beside each part, else hide
def rect(bb):
    return (pcbnew.ToMM(bb.GetLeft()) - OX, pcbnew.ToMM(bb.GetTop()) - OY, pcbnew.ToMM(bb.GetRight()) - OX, pcbnew.ToMM(bb.GetBottom()) - OY)
def hit(a, b, gap=0.0):
    return a[0] < b[2] + gap and b[0] < a[2] + gap and a[1] < b[3] + gap and b[1] < a[3] + gap

courts, busy = {}, []
for ref, f in fps.items():
    courts[ref] = rect(f.GetCourtyard(pcbnew.F_CrtYd).BBox())
    for p in f.Pads():
        busy.append(rect(p.GetBoundingBox()))
    for g in f.GraphicalItems():
        if g.GetLayer() == pcbnew.F_SilkS:
            busy.append(rect(g.GetBoundingBox()))
busy += [rect(t.GetBoundingBox()) for t in labels]
for d in board.GetDrawings():
    if d.GetLayer() == pcbnew.F_SilkS and isinstance(d, pcbnew.PCB_SHAPE):
        busy.append(rect(d.GetBoundingBox()))
for h in design.HOLES:
    x, y = PLACE[h][:2]
    busy.append((x - 3.0, y - 3.0, x + 3.0, y + 3.0))

hidden = []
for ref, f in sorted(fps.items(), key=lambda kv: (courts[kv[0]][2] - courts[kv[0]][0]) * (courts[kv[0]][3] - courts[kv[0]][1])):
    field = f.Reference()
    for g in f.GraphicalItems():                     # library "${REFERENCE}" copies belong on the fab layer only
        if isinstance(g, pcbnew.PCB_TEXT) and g.GetLayer() == pcbnew.F_SilkS:
            g.SetLayer(pcbnew.F_Fab)
    f.Value().SetVisible(False)
    if ref.startswith(("TP", "H")) or ref in ("J2", "J3"):      # J2/J3: the pin labels say more
        field.SetVisible(False)
        continue
    field.SetTextSize(pcbnew.VECTOR2I(MM(0.8), MM(0.9)))
    field.SetTextThickness(MM(0.15))
    field.SetKeepUpright(True)
    x1, y1, x2, y2 = courts[ref]
    cx, cy = (x1 + x2) / 2, (y1 + y2) / 2
    spots = []
    for off in (0.55, 0.9, 1.4):
        spots += [(cx, y1 - off, 0), (cx, y2 + off, 0), (x1 - off, cy, 90), (x2 + off, cy, 90),
                  (x1 - off - 0.8, cy, 0), (x2 + off + 0.8, cy, 0)]
    for x, y, rot in spots:
        field.SetTextAngle(pcbnew.EDA_ANGLE(rot, pcbnew.DEGREES_T))
        field.SetPosition(V(x, y))
        box = rect(field.GetBoundingBox())
        if box[0] < 0.4 or box[1] < 0.4 or box[2] > W - 0.4 or box[3] > H - 0.4:
            continue
        if any(hit(box, b, 0.1) for b in busy):
            continue
        if any(hit(box, c) for r2, c in courts.items() if r2 != ref):
            continue
        busy.append(box)
        break
    else:
        field.SetVisible(False)
        hidden.append(ref)

# ------------------------------------------------------------------ stitching vias tie the top and bottom planes together
def mm_(v): return (pcbnew.ToMM(v.x) - OX, pcbnew.ToMM(v.y) - OY)
def box_(bb): return (pcbnew.ToMM(bb.GetLeft()) - OX, pcbnew.ToMM(bb.GetTop()) - OY, pcbnew.ToMM(bb.GetRight()) - OX, pcbnew.ToMM(bb.GetBottom()) - OY)
def d_box_(p, b): return math.hypot(max(b[0] - p[0], 0, p[0] - b[2]), max(b[1] - p[1], 0, p[1] - b[3]))
def d_seg_(p, a, b):
    (ax, ay), (bx, by), (px, py) = a, b, p
    L = (bx - ax) ** 2 + (by - ay) ** 2
    t = 0 if L == 0 else max(0, min(1, ((px - ax) * (bx - ax) + (py - ay) * (by - ay)) / L))
    return math.hypot(px - ax - t * (bx - ax), py - ay - t * (by - ay))
padboxes = [box_(p.GetBoundingBox()) for f in fps.values() for p in f.Pads()]
bodies = [box_(f.GetCourtyard(pcbnew.F_CrtYd).BBox()) for f in fps.values()]
lettering = [box_(d.GetBoundingBox()) for d in board.GetDrawings() if isinstance(d, pcbnew.PCB_TEXT)]
lettering += [box_(f.Reference().GetBoundingBox()) for f in fps.values() if f.Reference().IsVisible()]
bodies += lettering
tr = [(mm_(t.GetStart()), mm_(t.GetEnd()), pcbnew.ToMM(t.GetWidth()) / 2) for t in board.GetTracks() if t.Type() != pcbnew.PCB_VIA_T]
vi = [mm_(t.GetPosition()) for t in board.GetTracks() if t.Type() == pcbnew.PCB_VIA_T]
stitched = 0
y = 2.0
while y < H - 1.5:
    x = 2.0
    while x < W - 1.5:
        p, x = (round(x, 2), round(y, 2)), x + 4.0
        side = "GND" if p[0] < BAR_L - 1.0 else ("GND_ISO" if p[0] > BAR_R + 1.0 else None)
        if side is None: continue
        if side == "GND_ISO" and p[0] < 80.9 and 42.5 < p[1] < 52.0: continue                  # no plane at VISOOUT
        if any(math.dist(p, PLACE[h][:2]) < 4.5 for h in design.HOLES): continue
        if any(d_box_(p, b) < 0.9 for b in padboxes) or any(d_box_(p, b) < 0.4 for b in bodies): continue
        if any(d_seg_(p, a, b) < hw + 0.8 for a, b, hw in tr) or any(math.dist(p, v) < 1.5 for v in vi): continue
        v = pcbnew.PCB_VIA(board); v.SetPosition(V(*p)); v.SetWidth(MM(0.6)); v.SetDrill(MM(0.3)); v.SetNet(nets[side]); board.Add(v)
        stitched += 1
    y += 4.0
print("stitching vias:", stitched)

# ------------------------------------------------------------------ fill and save
pcbnew.ZONE_FILLER(board).Fill(board.Zones())
board.BuildConnectivity()
prj = os.path.splitext(out)[0] + ".kicad_pro"
pcbnew.SaveBoard(out, board)

p = json.load(open(os.path.splitext(sys.argv[1])[0] + ".kicad_pro"))      # a complete settings tree written by KiCad
base = p["net_settings"]["classes"][0]
def cls(name, **kw):
    c = dict(base); c.update(name=name, **kw); return c
base.update(clearance=0.2, track_width=0.25, via_diameter=0.6, via_drill=0.3)
p["net_settings"]["classes"] = [base, cls("Isolated", priority=0, track_width=0.35), cls("Power", priority=1, track_width=0.5)]
iso = ["/VISO_OUT", "/VISO", "/GND_VISO", "GND_ISO", "/LINE_A", "/LINE_B", "/RS485_A", "/RS485_B", "/TERM"]
power = ["+5V", "+3V3", "/VIN_RAW", "/VIN_FUSED", "/VIN", "/SW"]
p["net_settings"]["netclass_patterns"] = [{"netclass": "Isolated", "pattern": n} for n in iso] + [{"netclass": "Power", "pattern": n} for n in power]
p["board"]["design_settings"]["rules"].update(min_clearance=0.15, min_track_width=0.2, min_via_diameter=0.5, min_via_annular_width=0.13,
                                              min_through_hole_diameter=0.3, min_copper_edge_clearance=0.3, min_hole_to_hole=0.25)
p["meta"]["filename"] = os.path.basename(prj)
json.dump(p, open(prj, "w"), indent=2)

open(os.path.splitext(out)[0] + ".kicad_dru", "w").write('''(version 1)

# At least 7 mm between the bus side and everything else, through air and over the board surface.
(rule "isolation barrier clearance"
  (condition "A.NetClass == 'Isolated' && B.NetName != '' && B.NetClass != 'Isolated'")
  (constraint clearance (min 7.0mm)))

(rule "isolation barrier creepage"
  (condition "A.NetClass == 'Isolated' && B.NetName != '' && B.NetClass != 'Isolated'")
  (constraint creepage (min 7.0mm)))
''')
print("saved", out, "| references hidden on silkscreen:", sorted(hidden))
