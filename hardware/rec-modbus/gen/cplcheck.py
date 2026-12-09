"""Place JLCPCB's own footprints using only the CPL numbers; every pad must land on the matching board pad."""
import csv, math, pcbnew, design
from fpcheck import eda_pads, PADMAP, rot, centre

board = pcbnew.LoadBoard("../rec-modbus.kicad_pcb")
fps = {f.GetReference(): f for f in board.GetFootprints()}
rows = list(csv.DictReader(open("../fab/rec-modbus-cpl-jlcpcb.csv")))
worst = []
for r in rows:
    ref, lcsc = r["Designator"], design.PARTS[r["Designator"]][3]
    X, Y, A = float(r["Mid X"][:-2]), -float(r["Mid Y"][:-2]), float(r["Rotation"])
    eda, _ = eda_pads(lcsc)
    ours = {}
    for p in fps[ref].Pads():
        if p.GetNumber() and (p.IsOnLayer(pcbnew.F_Cu) or p.HasHole()):
            ours.setdefault(p.GetNumber(), []).append((pcbnew.ToMM(p.GetPosition().x), pcbnew.ToMM(p.GetPosition().y), 0, 0))
    pairs = PADMAP.get(lcsc) or {n: n for n in set(ours) & set(eda)}
    err = 0
    for kn, en in pairs.items():
        ex, ey = centre(eda[en]); dx, dy = rot(ex, ey, A)
        kx, ky = centre(ours[kn])
        err = max(err, math.hypot(X + dx - kx, Y + dy - ky))
    worst.append((err, ref, lcsc, int(A), len(pairs)))
worst.sort(reverse=True)
print(len(rows), "placements checked; largest pad offsets:")
for e, ref, lcsc, a, n in worst[:6]:
    print(f"  {ref:4s} {lcsc:10s} rotation {a:3d}  {e:.2f} mm over {n} pads")
assert worst[0][0] < 0.45, "a part would land off its pads"
