"""Stage 3: ground planes, silkscreen, project rules.   finish.py stage2.kicad_pcb ../rec-modular.kicad_pcb"""
import json, math, os, sys, pcbnew, design
from board_place import *

board = pcbnew.LoadBoard(sys.argv[1])
out = sys.argv[2]
MM = pcbnew.FromMM
def V(x, y): return pcbnew.VECTOR2I(MM(OX + x), MM(OY + y))
fps = {f.GetReference(): f for f in board.GetFootprints()}
nets = {n.GetNetname(): n for n in board.GetNetInfo().NetsByNetcode().asdict().values()}

# ------------------------------------------------------------------ ground planes on both layers, never in the mains corner
for layer, side in ((pcbnew.F_Cu, "top"), (pcbnew.B_Cu, "bottom")):
    z = pcbnew.ZONE(board)
    z.SetLayer(layer); z.SetNet(nets["GND"]); z.SetZoneName(f"GND {side}")
    outline = z.Outline(); outline.NewOutline()
    for x, y in ((0.6, 0.6), (W - 0.6, 0.6), (W - 0.6, H - 0.6), (MAINS_X, H - 0.6), (MAINS_X, MAINS_Y), (0.6, MAINS_Y)):
        outline.Append(MM(OX + x), MM(OY + y))
    z.SetLocalClearance(MM(0.3)); z.SetMinThickness(MM(0.25))
    z.SetThermalReliefGap(MM(0.4)); z.SetThermalReliefSpokeWidth(MM(0.6))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
    z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    board.Add(z)

# ------------------------------------------------------------------ silkscreen
labels = []
def text(s, x, y, size=1.0, rot=0, layer=pcbnew.F_SilkS, bold=False):
    t = pcbnew.PCB_TEXT(board)
    t.SetText(s); t.SetPosition(V(x, y)); t.SetLayer(layer)
    t.SetTextSize(pcbnew.VECTOR2I(MM(size * 0.9), MM(size)))
    t.SetTextThickness(MM(0.25 if bold else 0.15))
    t.SetTextAngle(pcbnew.EDA_ANGLE(rot, pcbnew.DEGREES_T))
    if layer == pcbnew.B_SilkS:
        t.SetMirrored(True)
    board.Add(t)
    if layer == pcbnew.F_SilkS:
        labels.append(t)

def line(x1, y1, x2, y2, width=0.2):
    s = pcbnew.PCB_SHAPE(board, pcbnew.SHAPE_T_SEGMENT)
    s.SetStart(V(x1, y1)); s.SetEnd(V(x2, y2)); s.SetLayer(pcbnew.F_SilkS); s.SetWidth(MM(width)); board.Add(s)

def dashed(x1, y1, x2, y2, width=0.6):
    n = int(math.dist((x1, y1), (x2, y2)) // 4)
    for i in range(n):
        a, b = i / n, (i + 0.6) / n
        line(x1 + (x2 - x1) * a, y1 + (y2 - y1) * a, x1 + (x2 - x1) * b, y1 + (y2 - y1) * b, width)

def box(x1, y1, x2, y2, dash=False):
    f = dashed if dash else line
    for a, b in (((x1, y1), (x2, y1)), ((x2, y1), (x2, y2)), ((x2, y2), (x1, y2)), ((x1, y2), (x1, y1))):
        f(*a, *b, 0.2)

# mains corner
dashed(1.0, MAINS_Y + 0.8, MAINS_X - 2.0, MAINS_Y + 0.8)
for y1, y2 in ((MAINS_Y + 0.8, PZEM_BAY[1] - 1.0), (PZEM_BAY[3] + 1.0, 95.0), (123.0, H - 1.0)):
    if y2 - y1 >= 4:
        dashed(MAINS_X - 2.0, y1, MAINS_X - 2.0, y2)
    else:
        line(MAINS_X - 2.0, y1, MAINS_X - 2.0, y2, 0.6)
text("BAHAYA 220V", 36.0, 135.0, 1.6, rot=90, bold=True)
text("220V AC IN", 17.8, 148.0, 1.2, bold=True)
text("L", 8.0, 137.5, 2.0, bold=True); text("N", 27.6, 141.0, 2.0, bold=True)
text("220V TO PZEM", 33.5, 86.0, 1.2, rot=90, bold=True)
text("L", 21.5, 93.5, 1.5, bold=True); text("N", 14.0, 93.5, 1.5, bold=True)
text("F1 1A SLOW", 2.3, 107.0, 1.1, rot=90, bold=True)
# module bays
box(*PZEM_BAY, dash=False)
text("PZEM-004T v3  (M3 nylon or zip ties)", 43.0, 56.0, 1.3, bold=True)
text("220V END", 14.0, 62.0, 1.4, bold=True)
text("TTL END ->", 68.0, 62.0, 1.4, bold=True)
box(*RS485_BAY)
text("RS-485 MODULE", 36.0, 20.0, 1.5, bold=True)
text("check VCC/GND order before plugging in", 36.0, 24.0, 1.0)
for s, y in (("3V3", 17.0), ("SIG1", 19.54), ("SIG2", 22.08), ("GND", 24.62)):
    text(s, 14.0, y, 0.9, bold=True)
for s, y in (("A", 17.0), ("B", 19.54), ("G", 22.08)):
    text(s, 71.0, y, 0.9, bold=True)
# jumpers
text("JP3 SWAP", 75.3, 6.6, 1.0, bold=True)
text("RS485", 73.0, 25.0, 0.9, bold=True); text("PZEM", 80.0, 25.0, 0.9, bold=True); text("JP2 METER", 76.0, 17.8, 0.9, bold=True)
text("JP4 120R TERM", 85.0, 122.6, 1.0, bold=True)
text("JP1 DISPLAY 5V", 57.0, 126.0, 1.0, bold=True)
text("remove for USB", 57.0, 134.0, 0.9)
# terminals
for s, x in (("5V", 56.0), ("GND", 61.0), ("IO22", 66.0), ("IO35", 71.0)):
    text(s, x, 136.3, 1.0, bold=True)
text("TO DISPLAY", 63.5, 148.5, 1.2, bold=True)
for s, x in (("A", 79.0), ("B", 84.0), ("SG", 89.0)):
    text(s, x, 136.3, 1.1, bold=True)
text("RS-485", 84.0, 148.5, 1.2, bold=True)
# PZEM TTL header, order as printed on the PZEM
for s, y in (("5V", 54.0), ("RX", 56.5), ("TX", 59.0), ("GND", 61.5)):
    text(s, 95.5, y, 0.9, bold=True)
text("PZEM TTL", 89.0, 48.6, 1.0, bold=True)
text("PWR", 92.3, 35.6, 1.0, bold=True)
# title
text("REC MODULAR", 70.0, 76.0, 1.8, bold=True)
text("rev A  2026-12", 70.0, 79.0, 1.1)
for s_, y, size in (("REC MODULAR CARRIER  rev A", 54.0, 2.0), ("JP2: 1-2 RS-485 meter, 2-3 PZEM", 58.0, 1.2),
                    ("JP3: 1-2 + 3-4 straight, 1-3 + 2-4 swapped", 61.0, 1.2),
                    ("Unplug mains before opening the case", 65.0, 1.6), ("Cabut listrik sebelum membuka kotak", 68.0, 1.6)):
    text(s_, 45.0, y, size, layer=pcbnew.B_SilkS, bold=size > 1.5)
text("220V AC  -  DANGER", 36.0, 112.0, 2.0, rot=90, layer=pcbnew.B_SilkS, bold=True)

# ------------------------------------------------------------------ reference designators: a free spot beside each part, else hidden
def rect(bb):
    return (pcbnew.ToMM(bb.GetLeft()) - OX, pcbnew.ToMM(bb.GetTop()) - OY, pcbnew.ToMM(bb.GetRight()) - OX, pcbnew.ToMM(bb.GetBottom()) - OY)
def hit(a, b, gap=0.0):
    return a[0] < b[2] + gap and b[0] < a[2] + gap and a[1] < b[3] + gap and b[1] < a[3] + gap

courts, busy = {}, []
for ref, f in fps.items():
    if ref.startswith("SL"):
        busy += [rect(p.GetBoundingBox()) for p in f.Pads()]
        continue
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

hidden = []
for ref in sorted(courts, key=lambda r: (courts[r][2] - courts[r][0]) * (courts[r][3] - courts[r][1])):
    f = fps[ref]
    field = f.Reference()
    for g in f.GraphicalItems():                     # library "${REFERENCE}" copies belong on the fab layer only
        if isinstance(g, pcbnew.PCB_TEXT) and g.GetLayer() == pcbnew.F_SilkS:
            g.SetLayer(pcbnew.F_Fab)
    f.Value().SetVisible(False)
    if ref.startswith(("TP", "H")):
        field.SetVisible(False)
        continue
    field.SetTextSize(pcbnew.VECTOR2I(MM(0.9), MM(1.0)))
    field.SetTextThickness(MM(0.15))
    field.SetKeepUpright(True)
    x1, y1, x2, y2 = courts[ref]
    cx, cy = (x1 + x2) / 2, (y1 + y2) / 2
    spots = []
    for off in (0.7, 1.1, 1.7):
        spots += [(cx, y1 - off, 0), (cx, y2 + off, 0), (x1 - off, cy, 90), (x2 + off, cy, 90),
                  (x1 - off - 0.8, cy, 0), (x2 + off + 0.8, cy, 0)]
    for x, y, rot in spots:
        field.SetTextAngle(pcbnew.EDA_ANGLE(rot, pcbnew.DEGREES_T))
        field.SetPosition(V(x, y))
        bx = rect(field.GetBoundingBox())
        if bx[0] < 0.4 or bx[1] < 0.4 or bx[2] > W - 0.4 or bx[3] > H - 0.4:
            continue
        if any(hit(bx, b, 0.1) for b in busy) or any(hit(bx, c) for r2, c in courts.items() if r2 != ref):
            continue
        busy.append(bx)
        break
    else:
        field.SetVisible(False)
        hidden.append(ref)

# ------------------------------------------------------------------ fill and save
pcbnew.ZONE_FILLER(board).Fill(board.Zones())
board.BuildConnectivity()
prj = os.path.splitext(out)[0] + ".kicad_pro"
pcbnew.SaveBoard(out, board)

p = json.load(open(os.path.splitext(sys.argv[1])[0] + ".kicad_pro"))      # a complete settings tree written by KiCad
base = p["net_settings"]["classes"][0]
def cls(name, **kw):
    c = dict(base); c.update(name=name, **kw); return c
base.update(clearance=0.25, track_width=0.4, via_diameter=0.9, via_drill=0.5)
p["net_settings"]["classes"] = [base, cls("Mains", priority=0, track_width=1.5), cls("Bus", priority=1), cls("Power", priority=2, track_width=1.2)]
p["net_settings"]["netclass_patterns"] = ([{"netclass": "Mains", "pattern": "/" + n} for n in sorted(design.MAINS_NETS)]
    + [{"netclass": "Bus", "pattern": "/" + n} for n in sorted(design.BUS_NETS)]
    + [{"netclass": "Power", "pattern": n} for n in ("+5V", "/+5V_DISP")])
p["board"]["design_settings"]["rules"].update(min_clearance=0.2, min_track_width=0.3, min_via_diameter=0.6, min_via_annular_width=0.15,
                                              min_through_hole_diameter=0.4, min_copper_edge_clearance=0.5, min_hole_to_hole=0.3)
p["meta"]["filename"] = os.path.basename(prj)
json.dump(p, open(prj, "w"), indent=2)

open(os.path.splitext(out)[0] + ".kicad_dru", "w").write('''(version 1)

# Mains to anything else: 8 mm through the air and over the board surface.
(rule "mains to low voltage clearance"
  (condition "A.NetClass == 'Mains' && B.NetClass != 'Mains'")
  (constraint clearance (min 8.0mm)))

(rule "mains to low voltage creepage"
  (condition "A.NetClass == 'Mains' && B.NetClass != 'Mains' && B.NetName != ''")
  (constraint creepage (min 8.0mm)))

(rule "live to neutral"
  (condition "A.NetClass == 'Mains' && B.NetClass == 'Mains' && A.NetName != B.NetName")
  (constraint clearance (min 3.0mm)))

# An isolated RS-485 module keeps the bus apart from the logic; the carrier must not undo that.
(rule "bus to logic"
  (condition "A.NetClass == 'Bus' && B.NetClass != 'Bus' && B.NetClass != 'Mains' && B.NetName != ''")
  (constraint clearance (min 3.0mm)))
''')
print("saved", out, "| references hidden on silkscreen:", sorted(hidden))
