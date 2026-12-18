"""Factory and review files from the finished board.   export.py  (any python 3, run from this folder)"""
import csv, os, shutil, subprocess, zipfile
import design

OUT = ".."
BOARD = f"{OUT}/rec-modular.kicad_pcb"
K = "/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli"
def run(*args):
    r = subprocess.run([K, *args], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f"kicad-cli {' '.join(args)}\n{r.stdout}{r.stderr}")

for d in ("fab", "img"):
    shutil.rmtree(f"{OUT}/{d}", ignore_errors=True)
    os.makedirs(f"{OUT}/{d}")

# ---- gerbers and drill, zipped: upload this to any PCB maker
tmp = f"{OUT}/fab/gerbers"
os.makedirs(tmp)
run("pcb", "export", "gerbers", "-l", "F.Cu,B.Cu,F.SilkS,B.SilkS,F.Mask,B.Mask,Edge.Cuts", "--subtract-soldermask", "--check-zones", "-o", tmp + "/", BOARD)
run("pcb", "export", "drill", "--format", "excellon", "--excellon-separate-th", "--excellon-oval-format", "route", "-o", tmp + "/", BOARD)
with zipfile.ZipFile(f"{OUT}/fab/rec-modular-gerbers.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for n in sorted(os.listdir(tmp)):
        z.write(f"{tmp}/{n}", n)
shutil.rmtree(tmp)

# ---- shopping list
with open(f"{OUT}/bom-indonesia.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["Group", "Designator", "Qty", "What to buy", "Search words (Tokopedia / Shopee)"])
    for row in design.BUY:
        w.writerow(row)

# ---- 3D pictures are slow: they run beside everything that follows
quality = ["--quality", "basic", "--background", "opaque", "-w", "1200", "-h", "1500"]
views = {"3d-top": ["--side", "top"], "3d-bottom": ["--side", "bottom"],
         "3d-angle": ["--side", "top", "--rotate", "-40,0,25", "--perspective", "--floor", "--zoom", "0.9"]}
renders = [subprocess.Popen([K, "pcb", "render", *v, *quality, "-o", f"{OUT}/img/{n}.png", BOARD],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL) for n, v in views.items()]    # at the same time: each is slow

# ---- 3D model, drawings, pictures
run("pcb", "export", "step", "--subst-models", "--no-dnp", "--force", "--user-origin", "100x40mm", "-o", f"{OUT}/rec-modular.step", BOARD)
run("sch", "export", "pdf", "-o", f"{OUT}/schematic.pdf", f"{OUT}/rec-modular.kicad_sch")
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

if any(r.wait() for r in renders):
    raise SystemExit("a 3D render failed")
print("exported gerbers, drill, STEP, drawings, pictures and the shopping list")
