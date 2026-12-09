"""Factory and review files from the finished board.   export.py  (run with KiCad's python, from this folder)"""
import csv, json, math, os, shutil, subprocess, zipfile, pcbnew, design

OUT = ".."
BOARD = f"{OUT}/rec-modbus.kicad_pcb"
K = "/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli"
def run(*args):
    r = subprocess.run([K, *args], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f"kicad-cli {' '.join(args)}\n{r.stdout}{r.stderr}")

for d in ("fab", "img"):
    shutil.rmtree(f"{OUT}/{d}", ignore_errors=True)
    os.makedirs(f"{OUT}/{d}")

# ---- gerbers and drill, zipped
tmp = f"{OUT}/fab/gerbers"
os.makedirs(tmp)
run("pcb", "export", "gerbers", "-l", "F.Cu,B.Cu,F.Paste,F.SilkS,B.SilkS,F.Mask,B.Mask,Edge.Cuts", "--subtract-soldermask", "--check-zones", "-o", tmp + "/", BOARD)
run("pcb", "export", "drill", "--format", "excellon", "--excellon-separate-th", "-o", tmp + "/", BOARD)
with zipfile.ZipFile(f"{OUT}/fab/rec-modbus-gerbers.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for n in sorted(os.listdir(tmp)):
        z.write(f"{tmp}/{n}", n)
shutil.rmtree(tmp)

# ---- JLCPCB bill of materials and placement file
board = pcbnew.LoadBoard(BOARD)
fps = {f.GetReference(): f for f in board.GetFootprints()}
fit = json.load(open("fpfit.json"))
def order(r): return (r.rstrip("0123456789"), int(r[len(r.rstrip("0123456789")):]))

groups = {}
for ref, (value, sym, fp, lcsc, pins) in design.PARTS.items():
    if lcsc:
        groups.setdefault((lcsc, value, fp.split(":")[1]), []).append(ref)
with open(f"{OUT}/fab/rec-modbus-bom-jlcpcb.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["Comment", "Designator", "Footprint", "LCSC Part #"])
    for (lcsc, value, fp), refs in sorted(groups.items(), key=lambda kv: order(sorted(kv[1], key=order)[0])):
        w.writerow([value, ",".join(sorted(refs, key=order)), fp, lcsc])

def rot(x, y, deg):                       # counter-clockwise on screen, y down
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    return (x * c + y * s, -x * s + y * c)
with open(f"{OUT}/fab/rec-modbus-cpl-jlcpcb.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"])
    for ref in sorted((r for r in design.PARTS if design.PARTS[r][3]), key=order):
        fp = fps[ref]
        c = fit[design.PARTS[ref][3]]
        angle = fp.GetOrientationDegrees()
        local = rot(-c["t"][0], -c["t"][1], -c["delta"])          # JLC's origin, in KiCad footprint coordinates
        dx, dy = rot(*local, angle)
        x = pcbnew.ToMM(fp.GetPosition().x) + dx
        y = pcbnew.ToMM(fp.GetPosition().y) + dy
        w.writerow([ref, f"{x:.3f}mm", f"{-y:.3f}mm", "Top", int(round(angle - c["delta"])) % 360])

# ---- 3D model, drawings, pictures
run("pcb", "export", "step", "--subst-models", "--no-dnp", "--force", "-o", f"{OUT}/rec-modbus.step", BOARD)
run("sch", "export", "pdf", "-o", f"{OUT}/schematic.pdf", f"{OUT}/rec-modbus.kicad_sch")
pages = []
for i, (layers, extra) in enumerate((("F.Cu,F.SilkS,Edge.Cuts", []), ("B.Cu,B.SilkS,Edge.Cuts", []), ("F.Fab,Edge.Cuts", ["--black-and-white"]))):
    p = f"{OUT}/img/page{i}.pdf"
    run("pcb", "export", "pdf", "--mode-single", "-l", layers, "--scale", "0", *extra, "-o", p, BOARD)
    pages.append(p)
subprocess.run(["pdfunite", *pages, f"{OUT}/board-2d.pdf"], check=True)
for name, p in zip(("2d-top", "2d-bottom", "2d-assembly"), pages):
    subprocess.run(["pdftoppm", "-r", "150", "-png", "-singlefile", p, f"{OUT}/img/{name}"], check=True)
    os.remove(p)
subprocess.run(["pdftoppm", "-r", "130", "-png", "-singlefile", f"{OUT}/schematic.pdf", f"{OUT}/img/schematic"], check=True)

quality = ["--quality", "high", "--background", "opaque", "-w", "2000", "-h", "1400"]
run("pcb", "render", "--side", "top", *quality, "-o", f"{OUT}/img/3d-top.png", BOARD)
run("pcb", "render", "--side", "bottom", *quality, "-o", f"{OUT}/img/3d-bottom.png", BOARD)
run("pcb", "render", "--side", "top", "--rotate", "-40,0,25", "--perspective", "--floor", "--zoom", "0.9", *quality, "-o", f"{OUT}/img/3d-angle.png", BOARD)
print("exported:", sum(len(v) for v in groups.values()), "placed parts in", len(groups), "BOM lines")
