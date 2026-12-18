"""Stage 1: footprints, nets, outline, slots, hand-routed mains tracks.   board.py stage1.kicad_pcb"""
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
for ref, (value, sym, fpid, pins) in design.PARTS.items():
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
    fp.SetField("Datasheet", "~"); fp.GetField("Datasheet").SetVisible(False)
    for pad in fp.Pads():
        key = (ref, pad.GetNumber())
        if key in PADNET:
            pad.SetNet(net(PADNET[key]))
    fps[ref] = fp

# 3D stand-ins: KiCad ships no model for these terminal blocks
def model(ref, path, scale=(1, 1, 1)):
    m = pcbnew.FP_3DMODEL()
    m.m_Filename = "${KICAD10_3DMODEL_DIR}/" + path
    m.m_Scale.x, m.m_Scale.y, m.m_Scale.z = scale
    fps[ref].Models().clear()
    fps[ref].Add3DModel(m)
MKDS = "TerminalBlock_Phoenix.3dshapes/TerminalBlock_Phoenix_MKDS-1,5-%d_1x0%d_P5.00mm_Horizontal.step"
for ref, poles, stretch in (("J1", 2, 1.5), ("J2", 2, 1.5), ("J3", 4, 1.0), ("J5", 3, 1.0)):
    model(ref, MKDS % (poles, poles), (stretch, 1, 1))          # the 7.5 mm blocks are the 5 mm one stretched

# ------------------------------------------------------------------ outline with rounded corners
def seg(a, b):
    s = pcbnew.PCB_SHAPE(board); s.SetShape(pcbnew.SHAPE_T_SEGMENT); s.SetStart(V(*a)); s.SetEnd(V(*b)); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(MM(0.1)); board.Add(s)
def arc(a, mid, b):
    s = pcbnew.PCB_SHAPE(board); s.SetShape(pcbnew.SHAPE_T_ARC); s.SetArcGeometry(V(*a), V(*mid), V(*b)); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(MM(0.1)); board.Add(s)
R = CORNER_R; k = R * (1 - math.cos(math.pi / 4))
seg((R, 0), (W - R, 0)); arc((W - R, 0), (W - k, k), (W, R)); seg((W, R), (W, H - R)); arc((W, H - R), (W - k, H - k), (W - R, H))
seg((W - R, H), (R, H)); arc((R, H), (k, H - k), (0, H - R)); seg((0, H - R), (0, R)); arc((0, R), (k, k), (R, 0))

# ------------------------------------------------------------------ unplated slots for the modules
for i, (x, y, length, width) in enumerate(SLOTS):
    fp = pcbnew.FOOTPRINT(board)
    fp.SetReference(f"SL{i + 1}"); fp.SetValue("slot")
    fp.Reference().SetVisible(False); fp.Value().SetVisible(False)
    pad = pcbnew.PAD(fp)
    pad.SetAttribute(pcbnew.PAD_ATTRIB_NPTH)
    pad.SetShape(pcbnew.F_Cu, pcbnew.PAD_SHAPE_OVAL)
    pad.SetDrillShape(pcbnew.PAD_DRILL_SHAPE_OBLONG)
    pad.SetSize(pcbnew.F_Cu, pcbnew.VECTOR2I(MM(length), MM(width)))
    pad.SetDrillSize(pcbnew.VECTOR2I(MM(length), MM(width)))
    pad.SetLayerSet(pad.UnplatedHoleMask())
    fp.Add(pad)
    fp.SetAttributes(pcbnew.FP_BOARD_ONLY | pcbnew.FP_EXCLUDE_FROM_BOM | pcbnew.FP_EXCLUDE_FROM_POS_FILES)
    board.Add(fp)
    fp.SetPosition(V(x, y))

# ------------------------------------------------------------------ no copper under the screw heads
def rule_area(points, name):
    z = pcbnew.ZONE(board)
    z.SetIsRuleArea(True)
    z.SetZoneName(name)
    z.SetDoNotAllowTracks(True); z.SetDoNotAllowVias(True); z.SetDoNotAllowZoneFills(True)
    z.SetDoNotAllowPads(False); z.SetDoNotAllowFootprints(False)
    ls = pcbnew.LSET(); ls.AddLayer(pcbnew.F_Cu); ls.AddLayer(pcbnew.B_Cu); z.SetLayerSet(ls)
    ol = z.Outline(); ol.NewOutline()
    for p in points:
        ol.Append(V(*p).x, V(*p).y)
    board.Add(z)
for h in design.HOLES:
    cx, cy, _ = PLACE[h]
    rule_area([(cx + 3.5 * math.cos(a * math.pi / 8), cy + 3.5 * math.sin(a * math.pi / 8)) for a in range(16)], "screw " + h)

# ------------------------------------------------------------------ mains tracks, placed by hand (the router leaves them alone)
def pad(ref, num):
    p = [p for p in fps[ref].Pads() if p.GetNumber() == str(num)][0].GetPosition()
    return (round(pcbnew.ToMM(p.x) - OX, 4), round(pcbnew.ToMM(p.y) - OY, 4))

def track(netname, points, width, layer=pcbnew.F_Cu):
    for a, b in zip(points, points[1:]):
        if a == b: continue
        t = pcbnew.PCB_TRACK(board); t.SetStart(V(*a)); t.SetEnd(V(*b)); t.SetWidth(MM(width)); t.SetLayer(layer); t.SetNet(nets[netname]); board.Add(t)

MW = 1.5                                             # mains track width (the load is well under 0.2 A)
j1l, j1n = pad("J1", 1), pad("J1", 2)
f_out, f_in = pad("F1", 1), pad("F1", 2)             # F1 pad 2 is the unfused side
rv_l, rv_n = pad("RV1", 1), pad("RV1", 2)
ps_l, ps_n = pad("PS1", 1), pad("PS1", 2)
j2l, j2n = pad("J2", 1), pad("J2", 2)
# unfused live: input terminal -> fuse, and nothing else
track("/AC_L", [j1l, (f_in[0], 135.0), f_in], MW)
# fused live
track("/AC_L_FUSED", [f_out, (14.0, f_out[1]), (ps_l[0], 102.0), ps_l], MW)
track("/AC_L_FUSED", [ps_l, (j2l[0], 104.5), j2l], MW)
track("/AC_L_FUSED", [ps_l, (14.0, 109.0), (14.0, 124.0), rv_l], MW)
# neutral
track("/AC_N", [j1n, (rv_n[0], 138.0), rv_n, (rv_n[0], 116.5), ps_n], MW)
track("/AC_N", [ps_n, (27.0, ps_n[1]), (27.0, 80.0), (j2n[0], 80.0), j2n], MW, pcbnew.B_Cu)

ds = board.GetDesignSettings()
dc = ds.m_NetSettings.GetDefaultNetclass()
dc.SetTrackWidth(MM(0.4)); dc.SetClearance(MM(0.25)); dc.SetViaDiameter(MM(0.9)); dc.SetViaDrill(MM(0.5))
board.BuildConnectivity()
pcbnew.SaveBoard(sys.argv[1], board)
print("stage 1:", len(fps), "footprints,", len(nets), "nets,", len(board.GetTracks()), "mains tracks")
