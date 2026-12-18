"""Draws rec-modular.kicad_sch from design.py: one frame per function, nets joined by labels."""
import json, os, sys, uuid
import design, symlib

OUT = sys.argv[1]
NAME = "rec-modular"
NS = uuid.UUID("3b0a6d52-6f1d-4c0e-9a52-7d2e4c9b1f10")
def uid(key): return str(uuid.uuid5(NS, key))
ROOT = uid("root")

# ------------------------------------------------------------------ library symbols
def ser(n):
    return "(" + " ".join(ser(c) for c in n) + ")" if isinstance(n, list) else n

def embedded(lib_id):
    lib, name = lib_id.split(":")
    syms = symlib.load(lib)
    node = syms[name]
    ext = [c for c in node if isinstance(c, list) and c[0] == "extends"]
    if not ext:
        return ["symbol", f'"{lib_id}"'] + node[2:]
    parent_name = ext[0][1].strip('"')
    parent = syms[parent_name]
    child_props = {c[1]: c for c in node if isinstance(c, list) and c[0] == "property"}
    merged = ["symbol", f'"{lib_id}"']
    for c in parent[2:]:
        if isinstance(c, list) and c[0] == "property":
            merged.append(child_props.pop(c[1], c))
        elif isinstance(c, list) and c[0] == "symbol":
            merged.append(["symbol", c[1].replace(parent_name, name)] + c[2:])
        else:
            merged.append(c)
    merged[2:2] = list(child_props.values())
    return merged

def pins_of(node):
    """pin number -> (x, y, angle) in library coordinates (y up)"""
    out = {}
    def walk(n):
        for c in n:
            if isinstance(c, list):
                if c[0] == "pin":
                    d = {x[0]: x for x in c if isinstance(x, list)}
                    out[d["number"][1].strip('"')] = (float(d["at"][1]), float(d["at"][2]), int(float(d["at"][3])))
                else:
                    walk(c)
    walk(node)
    return out

libs = {}
def lib(lib_id):
    if lib_id not in libs:
        libs[lib_id] = embedded(lib_id)
    return libs[lib_id]

# ------------------------------------------------------------------ drawing
G = 1.27
def sn(v): return round(round(v / G) * G, 4)

symbols, wires, labels, texts, rects, power = [], [], [], [], [], []
POWER = {"GND": "power:GND", "+5V": "power:+5V", "+3V3": "power:+3V3"}

def pwr(lib_id, value, at):
    lib(lib_id)
    power.append((lib_id, value, sn(at[0]), sn(at[1])))

def place(ref, x, y):
    """put the symbol and give every pin a short wire ending in a label or power symbol"""
    value, lib_id, fp, nets = design.PARTS[ref]
    x, y = sn(x), sn(y)
    pins = pins_of(lib(lib_id))
    symbols.append((ref, value, lib_id, fp, x, y, list(pins)))
    used = set()
    for num, (px, py, ang) in pins.items():
        net = nets.get(num)
        a = (round(x + px, 4), round(y - py, 4))
        if net is None or a in used:                 # stacked pins share one stub
            continue
        used.add(a)
        dx, dy, side = {0: (-1, 0, "left"), 180: (1, 0, "right"), 90: (0, 1, "down"), 270: (0, -1, "up")}[ang]
        length = 5.08
        # a power symbol hanging under a side pin must clear the labels of the pins below it
        if net in POWER and side in ("left", "right") and any(o[2] == ang and o[1] < py for o in pins.values()):
            length = 17.78
        b = (sn(a[0] + dx * length), sn(a[1] + dy * length))
        wires.append((a, b))
        if net in POWER:
            pwr(POWER[net], net, b)
        else:
            ang_l, just = {"right": (0, "left bottom"), "left": (180, "right bottom"), "up": (90, "left bottom"), "down": (270, "right bottom")}[side]
            labels.append((net, b[0], b[1], ang_l, just))

def flag(net, x, y):
    a = (sn(x), sn(y)); b = (sn(x), sn(y + 5.08))
    pwr("power:PWR_FLAG", "PWR_FLAG", a)
    wires.append((a, b))
    labels.append((net, b[0], b[1], 270, "right bottom"))

def frame(title, x1, y1, x2, y2, note=""):
    rects.append((x1, y1, x2, y2))
    texts.append((title, x1 + 2, y1 + 5, 2.2, True))
    if note:
        texts.append((note, x1 + 2, y2 - 3, 1.3, False))

frame("1  Mains input, 220 V AC  (DANGEROUS VOLTAGE)", 12, 14, 204, 106,
      "F1 before everything else. RV1 clamps surges. PS1 is the only part between mains and the low-voltage side.")
place("J1", 35, 45); place("F1", 62, 45); place("RV1", 86, 45); place("PS1", 122, 45); place("J2", 180, 45)
flag("AC_L_FUSED", 62, 76); flag("AC_N", 90, 76)

frame("2  5 V and 3.3 V rails", 210, 14, 408, 106, "U1 makes 3.3 V for the RS-485 module so its logic matches the ESP32.")
place("C1", 225, 45); place("C2", 245, 45); place("C3", 265, 45); place("U1", 298, 45); place("C4", 332, 45); place("C5", 352, 45)
place("R5", 372, 45); place("D1", 394, 45)

frame("3  Cable to the ESP32-3248S035 display", 12, 112, 108, 196, "Take JP1 off before plugging USB into the display.")
place("JP1", 40, 140); place("J3", 80, 160)

frame("4  RS-485 module slot", 114, 112, 318, 196,
      "JP3: caps on 1-2 and 3-4 = straight, on 1-3 and 2-4 = swapped.  JP2: cap 1-2 = RS-485 meter, 2-3 = PZEM.")
place("M1", 140, 145); place("JP3", 178, 145); place("R3", 210, 145); place("JP2", 236, 145); place("R6", 278, 145)
place("M2", 140, 176); place("J5", 185, 176); place("JP4", 228, 176); place("R4", 255, 176)

frame("5  PZEM-004T v3 (TTL side)", 324, 112, 408, 196, "R1 and R2 bring the 5 V output of the PZEM down to 3.3 V logic.")
place("J4", 352, 145); place("R1", 374, 145); place("R2", 394, 165)

frame("6  Test points and mounting holes", 12, 202, 318, 245)
for i, ref in enumerate(design.TESTPOINTS):
    place(ref, 40 + i * 35, 222)
for i, ref in enumerate(design.HOLES):
    place(ref, 160 + i * 30, 222)

# ------------------------------------------------------------------ write
def q(s): return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'
def eff(size=1.27, just=None, hide=False, bold=False):
    s = f"(effects (font (size {size} {size}){' (bold yes)' if bold else ''})"
    if just: s += f" (justify {just})"
    if hide: s += " (hide yes)"
    return s + ")"

out = ['(kicad_sch (version 20250114) (generator "eeschema") (generator_version "9.0")', f'(uuid "{ROOT}")', '(paper "A3")',
       '(title_block (title "REC modular carrier for ESP32-3248S035") (date "2026-12-18") (rev "A")'
       ' (comment 1 "220 V AC input, PZEM-004T v3 or RS-485 meter, plug-in modules") (comment 2 "NOT YET BUILT OR TESTED"))']
power_out = []
for i, (lib_id, value, x, y) in enumerate(power):
    ref = f"#FLG{i:02d}" if "FLAG" in lib_id else f"#PWR{i:02d}"
    key = f"pwr{i}"
    vy = y + (4.8 if lib_id == "power:GND" else -4.8 if lib_id.startswith("power:+") else -3.6)
    power_out.append(f'(symbol (lib_id "{lib_id}") (at {x} {y} 0) (unit 1) (exclude_from_sim no) (in_bom yes) (on_board yes) (dnp no) (uuid "{uid(key)}") '
        f'(property "Reference" "{ref}" (at {x} {y} 0) {eff(hide=True)}) (property "Value" "{value}" (at {x} {vy} 0) {eff(1.0, hide="FLAG" in lib_id)}) '
        f'(property "Footprint" "" (at {x} {y} 0) {eff(hide=True)}) (property "Datasheet" "" (at {x} {y} 0) {eff(hide=True)}) '
        f'(pin "1" (uuid "{uid(key + "p")}")) (instances (project "{NAME}" (path "/{ROOT}" (reference "{ref}") (unit 1)))))')
out.append("(lib_symbols")
for node in libs.values():
    out.append(ser(node))
out.append(")")
for i, (a, b) in enumerate(wires):
    out.append(f'(wire (pts (xy {a[0]} {a[1]}) (xy {b[0]} {b[1]})) (stroke (width 0) (type default)) (uuid "{uid(f"w{i}")}"))')
for i, (net, x, y, ang, just) in enumerate(labels):
    out.append(f'(label {q(net)} (at {x} {y} {ang}) {eff(1.1, just)} (uuid "{uid(f"l{i}")}"))')
for i, (s, x, y, size, bold) in enumerate(texts):
    out.append(f'(text {q(s)} (exclude_from_sim no) (at {x} {y} 0) {eff(size, "left bottom", bold=bold)} (uuid "{uid(f"t{i}")}"))')
for i, (x1, y1, x2, y2) in enumerate(rects):
    out.append(f'(rectangle (start {x1} {y1}) (end {x2} {y2}) (stroke (width 0.15) (type dash)) (fill (type none)) (uuid "{uid(f"r{i}")}"))')
for ref, value, lib_id, fp, x, y, pins in symbols:
    def field(name, val, dx, dy, hide=False):
        return f'(property {q(name)} {q(val)} (at {round(x + dx, 3)} {round(y + dy, 3)} 0) {eff(1.1, None, hide)})'
    # reference above, value below; keep them clear of tall symbols
    h = max([abs(p[1]) for p in pins_of(libs[lib_id]).values()] + [2.54]) + 3.0
    in_bom = "no" if ref.startswith(("H", "TP")) else "yes"
    s = f'(symbol (lib_id "{lib_id}") (at {x} {y} 0) (unit 1) (exclude_from_sim no) (in_bom {in_bom}) (on_board yes) (dnp no) (uuid "{uid("s" + ref)}") '
    s += field("Reference", ref, 7.0, -h + 1.0) + field("Value", value, 7.0, h - 1.0)
    s += field("Footprint", fp, 0, 0, True) + field("Datasheet", "~", 0, 0, True)
    for n in pins:
        s += f' (pin "{n}" (uuid "{uid(ref + "." + n)}"))'
    s += f' (instances (project "{NAME}" (path "/{ROOT}" (reference "{ref}") (unit 1)))))'
    out.append(s)
out += power_out
out.append('(sheet_instances (path "/" (page "1"))) (embedded_fonts no))')
open(os.path.join(OUT, f"{NAME}.kicad_sch"), "w").write("\n".join(out) + "\n")
json.dump({r: uid("s" + r) for r in design.PARTS}, open("uuids.json", "w"))
missing = set(design.PARTS) - {s[0] for s in symbols}
print("placed", len(symbols), "symbols; unplaced:", sorted(missing))
if missing:
    sys.exit(1)
