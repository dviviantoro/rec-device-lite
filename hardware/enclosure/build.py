"""Build, check, export and draw the cases.     python build.py modbus | modular

Writes stl/<case>-<part>.stl (already turned the way it prints), step/<case>.step (assembled) and img/*.png.
Exits with an error if a part is not one solid, parts collide with each other or with the electronics,
an STL is not watertight, or a part does not fit a 220 x 220 mm print bed.
"""
import sys
from pathlib import Path

import cadquery as cq
import trimesh

import case_modbus
import case_modular
from common import V, overlap
from render import render

HERE = Path(__file__).resolve().parent
CASES = {"modbus": case_modbus, "modular": case_modular}
COLORS = {"rear_box": (0.82, 0.82, 0.8), "front_lid": (0.2, 0.22, 0.25), "mains_cover": (0.95, 0.55, 0.1)}
BED = 220.0


def printable(name, solid):
    """turn each part so that its flat face is on the bed"""
    if name in ("front_lid", "mains_cover"):
        solid = solid.rotate(V(0, 0, 0), V(1, 0, 0), 180)
    b = solid.BoundingBox()
    return solid.translate(V(-(b.xmin + b.xmax) / 2, -(b.ymin + b.ymax) / 2, -b.zmin))


def main(key):
    case = CASES[key]
    for d in ("stl", "step", "img"):
        (HERE / d).mkdir(exist_ok=True)
    problems = []
    parts = case.parts()
    shown, solids = case.reference()

    for name, solid in parts.items():
        n = len(solid.Solids())
        if n != 1 or not solid.isValid():
            problems.append(f"{name}: {n} solids, valid={solid.isValid()}")
        p = printable(name, solid)
        b = p.BoundingBox()
        if b.xlen > BED or b.ylen > BED:
            problems.append(f"{name}: {b.xlen:.0f} x {b.ylen:.0f} mm does not fit the bed")
        path = HERE / "stl" / f"{case.NAME}-{name.replace('_', '-')}.stl"
        cq.exporters.export(p, str(path), tolerance=0.03, angularTolerance=0.15)
        mesh = trimesh.load_mesh(str(path))
        if not mesh.is_watertight:
            problems.append(f"{path.name}: mesh is not watertight")
        print(f"{case.NAME} {name:12s} {b.xlen:6.1f} x {b.ylen:6.1f} x {b.zlen:5.1f} mm   {solid.Volume() / 1000:6.1f} cm3")

    names = list(parts)
    for i, a in enumerate(names):
        for b in names[i + 1:]:
            v = overlap(parts[a], parts[b])
            if v > 0.5:
                problems.append(f"{a} and {b} overlap by {v:.1f} mm3")
    checked = 0
    for part, solid in parts.items():
        for ref, other in solids.items():
            v = overlap(solid, other)
            checked += 1
            if v > 0.5:
                bb = other.BoundingBox()
                problems.append(f"{part} runs into {ref}: {v:.1f} mm3 (x {bb.xmin:.1f}..{bb.xmax:.1f}, y {bb.ymin:.1f}..{bb.ymax:.1f}, z {bb.zmin:.1f}..{bb.zmax:.1f})")
    print(f"{case.NAME}: {checked} part-against-electronics checks")

    asm = cq.Assembly(name=case.NAME)
    for name, solid in parts.items():
        asm.add(cq.Workplane().newObject([solid]), name=name, color=cq.Color(*COLORS[name]))
    asm.export(str(HERE / "step" / f"{case.NAME}.step"))

    # pictures: closed, lid off, and pulled apart
    lid_shift = V(0, 0, 90)
    everything = [(s, c, 1.0) for s, c in shown.values()]
    closed = [(s, COLORS[n], 1.0) for n, s in parts.items() if n != "mains_cover"] + [v for v in everything]
    render(closed, HERE / "img" / f"{case.NAME}-closed.png", azimuth=28, elevation=18)
    inside = [(parts["rear_box"], COLORS["rear_box"], 1.0)] + [(s, c, 1.0) for k, (s, c) in shown.items() if not k.startswith("display")]
    render(inside, HERE / "img" / f"{case.NAME}-open.png", azimuth=18, elevation=14)
    if "mains_cover" in parts:
        render(inside + [(parts["mains_cover"], COLORS["mains_cover"], 1.0)], HERE / "img" / f"{case.NAME}-cover.png", azimuth=18, elevation=14)
    exploded = list(inside)
    if "mains_cover" in parts:
        exploded.append((parts["mains_cover"].translate(V(0, 0, 45)), COLORS["mains_cover"], 1.0))
    exploded.append((parts["front_lid"].translate(lid_shift), COLORS["front_lid"], 1.0))
    exploded += [(s.translate(lid_shift - V(0, 0, 25)), c, 1.0) for k, (s, c) in shown.items() if k.startswith("display")]
    render(exploded, HERE / "img" / f"{case.NAME}-exploded.png", azimuth=55, elevation=18)
    render([(parts["front_lid"], COLORS["front_lid"], 1.0)], HERE / "img" / f"{case.NAME}-lid-inside.png", azimuth=180, elevation=0)

    for p in problems:
        print("PROBLEM:", p)
    print(f"{case.NAME}: {'OK' if not problems else str(len(problems)) + ' problem(s)'}")
    return 1 if problems else 0


if __name__ == "__main__":
    if len(sys.argv) != 2 or sys.argv[1] not in CASES:
        sys.exit("usage: python build.py modbus|modular")
    sys.exit(main(sys.argv[1]))
