"""Draws rec-modbus.kicad_sch (plus the project symbol library) from design.py."""
import math, os, sys, uuid, json
import design, symlib

OUT = sys.argv[1]
NS = uuid.UUID("8d2f3c1a-9b7e-4d55-9a10-1f0c2b6e7a44")
def uid(key): return str(uuid.uuid5(NS, key))
ROOT = uid("root")

# ------------------------------------------------------------------ project symbol: LMR16030SDDA (pins per TI SNVSAH9A)
def pin(num, name, etype, x, y, ang):
    return (f'(pin {etype} line (at {x} {y} {ang}) (length 2.54) (name "{name}" (effects (font (size 1.27 1.27)))) '
            f'(number "{num}" (effects (font (size 1.27 1.27)))))')

def lmr_symbol(name):
    pins = [pin(2, "VIN", "power_in", -12.7, 7.62, 0), pin(3, "EN", "input", -12.7, 2.54, 0), pin(4, "RT/SYNC", "passive", -12.7, -2.54, 0),
            pin(6, "SS", "passive", -12.7, -7.62, 0), pin(1, "BOOT", "passive", 12.7, 7.62, 180), pin(8, "SW", "output", 12.7, 2.54, 180),
            pin(5, "FB", "input", 12.7, -7.62, 180), pin(7, "GND", "power_in", -2.54, -12.7, 90), pin(9, "PAD", "passive", 2.54, -12.7, 90)]
    prop = lambda k, v, x, y, hide=False: (f'(property "{k}" "{v}" (at {x} {y} 0) (effects (font (size 1.27 1.27)){" (hide yes)" if hide else ""}))')
    return (f'(symbol "{name}" (exclude_from_sim no) (in_bom yes) (on_board yes) '
            + prop("Reference", "U", -10.16, 11.43) + prop("Value", "LMR16030SDDA", 3.81, 11.43)
            + prop("Footprint", "Package_SO:HSOP-8-1EP_3.9x4.9mm_P1.27mm_EP2.41x3.1mm", 0, -16.51, True)
            + prop("Datasheet", "https://www.ti.com/lit/ds/symlink/lmr16030.pdf", 0, -19.05, True)
            + prop("Description", "60 V 3 A step-down converter, soft-start version", 0, -21.59, True)
            + f'(symbol "{name.split(":")[-1]}_0_1" (rectangle (start -10.16 10.16) (end 10.16 -10.16) (stroke (width 0.254) (type default)) (fill (type background))))'
            + f'(symbol "{name.split(":")[-1]}_1_1" ' + " ".join(pins) + '))')

with open(os.path.join(OUT, "rec-modbus.kicad_sym"), "w") as f:
    f.write('(kicad_symbol_lib (version 20241209) (generator "rec_gen") (generator_version "9.0")\n' + lmr_symbol("LMR16030SDDA") + ')\n')
with open(os.path.join(OUT, "sym-lib-table"), "w") as f:
    f.write('(sym_lib_table\n  (version 7)\n  (lib (name "rec-modbus")(type "KiCad")(uri "${KIPRJMOD}/rec-modbus.kicad_sym")(options "")(descr "Parts not in the KiCad libraries"))\n)\n')

# ------------------------------------------------------------------ embedded library symbols
def ser(n):
    if isinstance(n, list): return "(" + " ".join(ser(c) for c in n) + ")"
    return n

def embedded(lib_id):
    lib, name = lib_id.split(":")
    if lib == "rec-modbus":
        return symlib.parse(lmr_symbol(lib_id))
    syms = symlib.load(lib)
    node = syms[name]
    ext = [c for c in node if isinstance(c, list) and c[0] == "extends"]
    if ext:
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
    return ["symbol", f'"{lib_id}"'] + node[2:]

def pins_of(node):
    out = {}
    def walk(n):
        for c in n:
            if isinstance(c, list):
                if c[0] == "pin":
                    d = {x[0]: x for x in c if isinstance(x, list)}
                    out[d["number"][1].strip('"')] = (float(d["at"][1]), float(d["at"][2]))
                else:
                    walk(c)
    walk(node)
    return out

# ------------------------------------------------------------------ drawing primitives
G = 1.27
def sn(v): return round(round(v / G) * G, 4)

symbols, wires, labels, texts, rects, power, noconn = [], [], [], [], [], [], []
placed = {}
libs = {}

def lib(lib_id):
    if lib_id not in libs:
        libs[lib_id] = embedded(lib_id)
    return libs[lib_id]

def xform(px, py, rot, mirror):
    if mirror == "y": px = -px
    c, s = round(math.cos(math.radians(rot))), round(math.sin(math.radians(rot)))
    return (px * c - py * s, px * s + py * c)

def place(ref, x, y, rot=0, mirror=None, rp=None, vp=None, hide_value=False):
    value, lib_id, fp, lcsc, _ = design.PARTS[ref]
    x, y = sn(x), sn(y)
    node = lib(lib_id)
    pp = {}
    for num, (px, py) in pins_of(node).items():
        dx, dy = xform(px, py, rot, mirror)
        pp[num] = (round(x + dx, 4), round(y - dy, 4))
    placed[ref] = pp
    two = len(pp) == 2
    vertical = two and abs(list(pp.values())[0][0] - list(pp.values())[1][0]) < 0.01
    if rp is None:
        rp = (2.54, -1.27, "left") if vertical else (0, -3.81, None)
    if vp is None:
        vp = (2.54, 1.27, "left") if vertical else (0, 3.81, None)
    symbols.append((ref, value, lib_id, fp, lcsc, x, y, rot, mirror, rp, vp, hide_value, list(pp)))

def P(ref, num): return placed[ref][str(num)]

def wire(*pts):
    pts = [(sn(a), sn(b)) for a, b in pts]
    for a, b in zip(pts, pts[1:]):
        if a == b: continue
        assert abs(a[0] - b[0]) < 0.01 or abs(a[1] - b[1]) < 0.01, f"diagonal wire {a} {b}"
        wires.append((a, b))

def label(net, at, side="right"):
    """side = direction the text runs from the anchor point."""
    ang, just = {"right": (0, "left bottom"), "left": (180, "right bottom"), "up": (90, "left bottom"), "down": (270, "right bottom")}[side]
    labels.append((net, sn(at[0]), sn(at[1]), ang, just))

def pwr(kind, at, net=None, rot=0):
    lib_id = {"GND": "power:GND", "+5V": "power:+5V", "+3V3": "power:+3V3", "ISO": "power:GND2", "FLAG": "power:PWR_FLAG"}[kind]
    value = net or {"GND": "GND", "+5V": "+5V", "+3V3": "+3V3", "ISO": "GND_ISO", "FLAG": "PWR_FLAG"}[kind]
    lib(lib_id)
    power.append((lib_id, value, sn(at[0]), sn(at[1]), rot))

def stub(ref, num, net, side, length=2.54):
    a = P(ref, num)
    d = {"right": (length, 0), "left": (-length, 0), "up": (0, -length), "down": (0, length)}[side]
    b = (a[0] + d[0], a[1] + d[1])
    wire(a, b)
    if net == "GND" and side == "down": pwr("GND", b)
    elif net == "GND_ISO" and side == "down": pwr("ISO", b)
    elif net in ("+5V", "+3V3") and side == "up": pwr(net, b)
    else: label(net, b, side)

def text(s, x, y, size=1.5, bold=False): texts.append((s, x, y, size, bold))
def frame(title, x1, y1, x2, y2):
    rects.append((x1, y1, x2, y2)); text(title, x1 + 2, y1 + 4.5, 2.2, True)

# ================================================================== the drawing
# ---- 24 V input
frame("1  24 V input and protection", 12, 14, 108, 92)
place("J1", 25.4, 40.64, mirror="y", rp=(0, -5.08, None), vp=(-1.27, 7.62, None))
place("F1", 43.18, 40.64, rot=90)
place("D1", 55.88, 48.26, rot=270)
place("D2", 78.74, 40.64, rot=180)
wire(P("J1", 1), P("F1", 1))
wire(P("F1", 2), (55.88, 40.64), P("D2", 2))
wire((55.88, 40.64), P("D1", 1))
label("VIN_RAW", (31.75, 40.64)); label("VIN_FUSED", (49.53, 40.64))
wire(P("D2", 1), (96.52, 40.64)); label("VIN", (96.52, 40.64))
wire(P("J1", 2), (33.02, P("J1", 2)[1]), (33.02, 55.88)); pwr("GND", (33.02, 55.88))
stub("D1", 2, "GND", "down")
wire((88.9, 40.64), (88.9, 35.56)); pwr("FLAG", (88.9, 35.56))
pwr("FLAG", (43.18, 66.04)); wire((43.18, 66.04), (43.18, 71.12)); pwr("GND", (43.18, 71.12))
text("9 to 36 V DC. F1 resettable fuse, D1 surge clamp,\nD2 blocks a reversed supply.", 16, 81)

# ---- buck
frame("2  5 V / 3 A step-down regulator (500 kHz)", 112, 14, 306, 92)
place("C1", 121.92, 50.8); place("C2", 137.16, 50.8); place("C3", 152.4, 50.8); place("C4", 167.64, 50.8)
place("U1", 205.74, 48.26, rp=(-6.35, -13.97, None), vp=(3.81, -13.97, None))
wire((118.11, 40.64), P("U1", 2)); label("VIN", (118.11, 40.64), "left")
for c in ("C1", "C2", "C3", "C4"):
    x = P(c, 1)[0]; wire((x, 40.64), P(c, 1)); stub(c, 2, "GND", "down")
wire(P("U1", 3), (190.5, P("U1", 3)[1]), (190.5, 40.64))
place("R1", 182.88, 66.04, rp=(-2.54, -1.27, "right"), vp=(-2.54, 1.27, "right")); place("C6", 190.5, 66.04)
wire(P("U1", 4), (182.88, P("U1", 4)[1]), P("R1", 1)); label("RT", (182.88, P("U1", 4)[1]))
wire(P("U1", 6), (P("C6", 1)[0], P("U1", 6)[1]), P("C6", 1)); label("SS", (190.5, P("U1", 6)[1]), "left")
stub("R1", 2, "GND", "down"); stub("C6", 2, "GND", "down")
wire(P("U1", 7), (P("U1", 7)[0], 63.5), (P("U1", 9)[0], 63.5), P("U1", 9)); wire((205.74, 63.5), (205.74, 66.04)); pwr("GND", (205.74, 66.04))
place("C5", 226.06, 33.02, rot=90, rp=(0, -3.81, None), vp=(10.16, 0, None))
wire(P("U1", 1), (220.98, P("U1", 1)[1]), (220.98, 33.02), P("C5", 1))
wire(P("C5", 2), (231.14, 33.02), (231.14, P("U1", 8)[1]))
label("BOOT", (220.98, P("U1", 1)[1]), "right")
place("D3", 236.22, 53.34, rot=270)
place("L1", 246.38, 45.72, rot=90)
wire(P("U1", 8), (236.22, P("U1", 8)[1]), P("L1", 1)); wire((236.22, P("U1", 8)[1]), P("D3", 1)); label("SW", (220.98, P("U1", 8)[1]))
stub("D3", 2, "GND", "down")
stub("U1", 5, "FB", "right")
rail = P("L1", 2)[1]
wire(P("L1", 2), (292.1, rail)); pwr("+5V", (256.54, rail)); pwr("FLAG", (252.73, rail))
place("R2", 256.54, 53.34); place("R3", 256.54, 68.58)
wire((256.54, rail), P("R2", 1)); wire(P("R2", 2), P("R3", 1)); wire((256.54, 60.96), (251.46, 60.96)); label("FB", (251.46, 60.96), "left")
stub("R3", 2, "GND", "down")
for ref, x in (("C7", 259.08), ("C8", 266.7), ("C9", 274.32)):
    place(ref, x + 7.62, 53.34, rp=(-1.27, 6.35, None), vp=(-1.27, 8.89, None), hide_value=True)
    wire((P(ref, 1)[0], rail), P(ref, 1)); stub(ref, 2, "GND", "down", 8.89)
place("R4", 292.1, 53.34, rp=(-2.54, -1.27, "right"), vp=(-2.54, 1.27, "right"))
place("D4", 292.1, 66.04, rot=90, rp=(6.35, -1.27, None), vp=(8.89, 1.27, None))
wire((292.1, rail), P("R4", 1)); wire(P("R4", 2), P("D4", 2)); label("LED_PWR", (292.1, 59.69), "left"); stub("D4", 1, "GND", "down")
text("Vout = 0.75 V x (1 + R2 / R3) = 4.96 V. Values per TI LMR16030 datasheet. C7, C8, C9: 22 uF 25 V each.", 116, 87)

# ---- 3V3
frame("3  3.3 V for the logic side", 310, 14, 408, 92)
place("U2", 355.6, 45.72, rp=(0, -6.35, None), vp=(0, -3.81, None))
place("C10", 332.74, 53.34); place("C11", 378.46, 53.34)
wire((332.74, P("U2", 3)[1]), P("U2", 3)); wire((332.74, P("U2", 3)[1]), P("C10", 1)); pwr("+5V", (332.74, P("U2", 3)[1]))
wire(P("U2", 2), (378.46, P("U2", 2)[1]), P("C11", 1)); pwr("+3V3", (378.46, P("U2", 2)[1]))
stub("C10", 2, "GND", "down"); stub("C11", 2, "GND", "down"); stub("U2", 1, "GND", "down")

# ---- cable to the display
frame("4  Cable to the ESP32-3248S035", 12, 96, 108, 192)
place("J2", 25.4, 116.84, mirror="y", rp=(0, -5.08, None), vp=(0, 7.62, None))
wire(P("J2", 1), (38.1, P("J2", 1)[1]), (38.1, 111.76)); pwr("+5V", (38.1, 111.76))
wire(P("J2", 2), (35.56, P("J2", 2)[1]), (35.56, 127)); pwr("GND", (35.56, 127))
text("J2 pin 1: 5 V to the display\nJ2 pin 2: GND", 48, 118)
place("J3", 25.4, 149.86, mirror="y", rp=(0, -5.08, None), vp=(0, 7.62, None))
place("R5", 55.88, 149.86, rot=90)
place("R7", 55.88, 167.64, rot=270)
place("R6", 68.58, 142.24); place("R8", 83.82, 160.02)
wire(P("J3", 1), P("R5", 1)); label("ESP_TX", (35.56, P("J3", 1)[1]))
wire(P("R5", 2), (91.44, 149.86)); label("TXD", (91.44, 149.86))
wire(P("R6", 2), (68.58, 149.86)); pwr("+3V3", P("R6", 1))
wire(P("J3", 2), (43.18, P("J3", 2)[1]), (43.18, 167.64), P("R7", 2)); label("ESP_RX", (43.18, 167.64))
wire(P("R7", 1), (91.44, 167.64)); label("RXD", (91.44, 167.64))
wire(P("R8", 2), (83.82, 167.64)); pwr("+3V3", P("R8", 1))
text("J3 pin 1: from IO22 (ESP TX)\nJ3 pin 2: to IO35 (ESP RX)\nR6, R8 hold both lines idle (high).", 16, 181)

# ---- direction control and LEDs
frame("5  Automatic transmit direction", 112, 96, 212, 192)
place("U3", 152.4, 134.62, rp=(2.54, -7.62, "left"), vp=(2.54, -5.08, "left"))
stub("U3", 2, "TXD", "left")
stub("U3", 5, "+3V3", "up"); stub("U3", 3, "GND", "down")
place("C12", 124.46, 121.92); stub("C12", 1, "+3V3", "up"); stub("C12", 2, "GND", "down")
wire(P("U3", 4), (180.34, P("U3", 4)[1])); label("DE", (180.34, P("U3", 4)[1]))
place("R9", 172.72, 147.32); place("D5", 172.72, 160.02, rot=90, rp=(8.89, -1.27, None), vp=(8.89, 1.27, None))
wire((172.72, P("U3", 4)[1]), P("R9", 1)); wire(P("R9", 2), P("D5", 2)); label("LED_TX", (172.72, 153.67), "left"); stub("D5", 1, "GND", "down")
place("D6", 198.12, 147.32, rot=90, rp=(7.62, -1.27, None), vp=(7.62, 1.27, None)); place("R10", 198.12, 160.02)
stub("D6", 2, "+3V3", "up"); wire(P("D6", 1), P("R10", 1)); label("LED_RX", (198.12, 153.67), "left"); stub("R10", 2, "RXD", "down")
text("DE = NOT TXD: the driver is on only while a 0 bit\nis sent. Ones are held by the bias resistors R13, R14.\nRE follows DE, so we never hear our own request.", 116, 180)

# ---- isolated transceiver
frame("6  Isolated RS-485 transceiver with built-in isolated supply (2.5 kVrms)", 216, 96, 408, 192)
U4X, U4Y = 297.18, 149.86
place("U4", U4X, U4Y, rp=(-10.16, -20.32, None), vp=(7.62, -20.32, None))
wire(P("U4", 8), (276.86, P("U4", 8)[1])); wire(P("U4", 2), (276.86, P("U4", 2)[1]), (276.86, P("U4", 8)[1]), (276.86, 129.54)); pwr("+3V3", (276.86, 129.54))
stub("U4", 4, "RXD", "left", 12.7)
wire(P("U4", 5), (274.32, P("U4", 5)[1])); wire(P("U4", 6), (274.32, P("U4", 6)[1]), (274.32, P("U4", 5)[1]), (269.24, P("U4", 5)[1])); label("DE", (269.24, P("U4", 5)[1]), "left")
for n in (7, 1, 3, 9, 10):
    wire(P("U4", n), (276.86, P("U4", n)[1]))
wire((276.86, P("U4", 7)[1]), (276.86, 167.64)); pwr("GND", (276.86, 167.64))
for ref, x in (("C13", 228.6), ("C14", 238.76), ("C15", 248.92), ("C16", 259.08)):
    place(ref, x, 113.03); stub(ref, 1, "+3V3", "up"); stub(ref, 2, "GND", "down")
text("C13, C14 at pins 1-2\nC15, C16 at pins 8-9", 224, 133)
wire(P("U4", 12), (345.44, P("U4", 12)[1])); label("VISO_OUT", (320.04, P("U4", 12)[1]))
place("FB1", 355.6, P("U4", 12)[1], rot=90, rp=(0, -3.81, None), vp=(0, 2.54, None))
wire((345.44, P("U4", 12)[1]), P("FB1", 1)); wire(P("FB1", 2), (370.84, P("U4", 12)[1])); label("VISO", (370.84, P("U4", 12)[1]))
pwr("FLAG", (365.76, P("U4", 12)[1]))
stub("U4", 19, "VISO", "right", 7.62)
wire(P("U4", 18), (320.04, P("U4", 18)[1])); wire(P("U4", 13), (320.04, P("U4", 13)[1]), (320.04, P("U4", 18)[1]), (327.66, P("U4", 18)[1])); label("LINE_A", (327.66, P("U4", 18)[1]))
wire(P("U4", 17), (317.5, P("U4", 17)[1]), (317.5, P("U4", 15)[1])); wire(P("U4", 15), (317.5, P("U4", 15)[1]), (327.66, P("U4", 15)[1])); label("LINE_B", (327.66, P("U4", 15)[1]))
wire(P("U4", 11), (320.04, P("U4", 11)[1])); wire(P("U4", 14), (320.04, P("U4", 14)[1]), (320.04, P("U4", 11)[1]), (327.66, P("U4", 11)[1])); label("GND_VISO", (327.66, P("U4", 11)[1]))
wire(P("U4", 16), (317.5, P("U4", 16)[1])); wire(P("U4", 20), (317.5, P("U4", 20)[1]), (317.5, P("U4", 16)[1])); wire((317.5, P("U4", 20)[1]), (317.5, 167.64)); pwr("ISO", (317.5, 167.64))
for ref, x, top, bot in (("C17", 330.2, "VISO_OUT", "GND_VISO"), ("C18", 342.9, "VISO_OUT", "GND_VISO"), ("C19", 375.92, "VISO", "GND_ISO"), ("C20", 391.16, "VISO", "GND_ISO")):
    place(ref, x, 118.11); stub(ref, 1, top, "up"); stub(ref, 2, bot, "down")
place("FB2", 355.6, 175.26, rot=90, rp=(0, -3.81, None), vp=(0, 2.54, None))
wire((340.36, 175.26), P("FB2", 1)); label("GND_VISO", (340.36, 175.26), "left")
wire(P("FB2", 2), (375.92, 175.26)); wire((375.92, 175.26), (375.92, 180.34)); pwr("ISO", (375.92, 180.34))
pwr("FLAG", (345.44, 175.26)); pwr("FLAG", (370.84, 175.26))
text("C17, C18 at pins 12-11. C19, C20 at pins 19-20. FB1, FB2 reduce radio emissions of the isolated converter.", 220, 188)

# ---- bus side
frame("7  Bus side: protection, bias, termination", 216, 196, 408, 251)
AY, BY = 213.36, 238.76
place("R11", 238.76, AY, rot=90); place("R12", 238.76, BY, rot=90)
wire((228.6, AY), P("R11", 1)); label("LINE_A", (228.6, AY), "left")
wire((228.6, BY), P("R12", 1)); label("LINE_B", (228.6, BY), "left")
place("J4", 396.24, 226.06, rp=(0, -7.62, None), vp=(-2.54, 7.62, None))
wire(P("R11", 2), (378.46, AY), (378.46, P("J4", 1)[1]), P("J4", 1)); label("RS485_A", (345.44, AY))
wire(P("R12", 2), (381, BY), (381, P("J4", 2)[1]), P("J4", 2)); label("RS485_B", (345.44, BY))
wire(P("J4", 3), (386.08, P("J4", 3)[1]), (386.08, 241.3)); pwr("ISO", (386.08, 241.3))
place("D7", 264.16, 226.06, rot=270, rp=(5.08, -1.27, "left"), vp=(5.08, 1.27, "left"))
wire(P("D7", 1), (264.16, AY)); wire(P("D7", 2), (264.16, BY)); wire(P("D7", 3), (254, P("D7", 3)[1]), (254, 232.41)); pwr("ISO", (254, 232.41))
place("R13", 294.64, 205.74); place("R14", 294.64, 243.84)
stub("R13", 1, "VISO", "up"); wire(P("R13", 2), (294.64, AY)); wire((294.64, BY), P("R14", 1)); stub("R14", 2, "GND_ISO", "down", 0)
place("SW1", 320.04, 220.98, rot=270, rp=(3.81, -1.27, "left"), vp=(3.81, 1.27, "left"))
place("R15", 320.04, 233.68, rp=(2.54, -1.27, "left"), vp=(2.54, 1.27, "left"))
wire((320.04, AY), P("SW1", 1)); wire(P("SW1", 2), P("R15", 1)); label("TERM", P("SW1", 2)); wire(P("R15", 2), (320.04, BY))
text("A = D+, B = D-, SG = isolated ground.\nSW1 ON adds 120 ohm: use it when this\nboard is at an end of the bus.\nMeter silent? Try swapping A and B.", 333, 235)

# ---- test points and holes
frame("8  Test points and mounting", 12, 196, 212, 280)
for i, (ref, net) in enumerate(design.TESTPOINTS.items()):
    x = 25.4 + (i % 5) * 35.56; y = 215.9 + (i // 5) * 22.86
    place(ref, x, y, rp=(2.54, -5.08, "left"), vp=(0, -7.62, None), hide_value=True)
    if net in ("GND", "GND_ISO"):
        wire(P(ref, 1), (x, y + 2.54)); pwr("GND" if net == "GND" else "ISO", (x, y + 2.54))
    elif net in ("+5V", "+3V3"):
        wire(P(ref, 1), (x, y + 2.54), (x + 5.08, y + 2.54)); pwr(net, (x + 5.08, y + 2.54))
    else:
        wire(P(ref, 1), (x, y + 2.54), (x + 5.08, y + 2.54)); label(net, (x + 5.08, y + 2.54))
for i, ref in enumerate(design.HOLES):
    place(ref, 25.4 + i * 25.4, 264.16, rp=(0, -5.08, None), vp=(0, 5.08, None))
text("H1 to H4: M3, unplated, no copper near them.", 130, 264)

# ================================================================== emit
def junctions():
    pts = {}
    ends = [p for w in wires for p in w]
    pinpts = [p for pp in placed.values() for p in pp.values()] + [(x, y) for _l, _v, x, y, _r in power]
    def inside(p, w):
        (a, b) = w
        if abs(a[0] - b[0]) < 0.01:
            return abs(p[0] - a[0]) < 0.01 and min(a[1], b[1]) + 0.01 < p[1] < max(a[1], b[1]) - 0.01
        return abs(p[1] - a[1]) < 0.01 and min(a[0], b[0]) + 0.01 < p[0] < max(a[0], b[0]) - 0.01
    # split wires wherever an end or a pin touches their middle
    changed = True
    while changed:
        changed = False
        for i, w in enumerate(wires):
            for p in set(ends) | set(pinpts):
                if inside(p, w):
                    wires[i] = (w[0], p); wires.append((p, w[1])); changed = True
                    break
            if changed: break
    count = {}
    for a, b in wires:
        count[a] = count.get(a, 0) + 1; count[b] = count.get(b, 0) + 1
    for p in set(pinpts):
        if p in count: count[p] += 1
    return [p for p, n in count.items() if n >= 3]

def q(s): return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'
def eff(size=1.27, just=None, hide=False, bold=False):
    s = f"(effects (font (size {size} {size}){' (bold yes)' if bold else ''})"
    if just: s += f" (justify {just})"
    if hide: s += " (hide yes)"
    return s + ")"

out = ['(kicad_sch (version 20250114) (generator "eeschema") (generator_version "9.0")', f'(uuid "{ROOT}")', '(paper "A3")',
       '(title_block (title "REC RS-485 / Modbus RTU interface for ESP32-3248S035") (date "2026-12-09") (rev "A")'
       ' (comment 1 "Isolated, 9-36 V DC input, powers the display board") (comment 2 "NOT YET BUILT OR TESTED"))']
out.append("(lib_symbols")
j = junctions()
power_out = []
for i, (lib_id, value, x, y, rot) in enumerate(power):
    ref = f"#FLG{i:02d}" if "FLAG" in lib_id else f"#PWR{i:02d}"
    key = f"pwr{i}"
    hidden = "FLAG" in lib_id
    vy = y + (4.8 if lib_id in ("power:GND", "power:GND2") else -4.8 if lib_id.startswith("power:+") else -3.6)
    power_out.append(f'(symbol (lib_id "{lib_id}") (at {x} {y} {rot}) (unit 1) (exclude_from_sim no) (in_bom yes) (on_board yes) (dnp no) (uuid "{uid(key)}") '
        f'(property "Reference" "{ref}" (at {x} {y} 0) {eff(hide=True)}) (property "Value" "{value}" (at {x} {vy} 0) {eff(1.0, hide=hidden)}) '
        f'(property "Footprint" "" (at {x} {y} 0) {eff(hide=True)}) (property "Datasheet" "" (at {x} {y} 0) {eff(hide=True)}) '
        f'(pin "1" (uuid "{uid(key + "p")}")) (instances (project "rec-modbus" (path "/{ROOT}" (reference "{ref}") (unit 1)))))')
for lib_id, node in libs.items():
    out.append(ser(node))
out.append(")")
for p in j:
    out.append(f'(junction (at {p[0]} {p[1]}) (diameter 0) (color 0 0 0 0) (uuid "{uid(f"j{p}")}"))')
for i, (a, b) in enumerate(wires):
    out.append(f'(wire (pts (xy {a[0]} {a[1]}) (xy {b[0]} {b[1]})) (stroke (width 0) (type default)) (uuid "{uid(f"w{i}")}"))')
for i, (net, x, y, ang, just) in enumerate(labels):
    out.append(f'(label {q(net)} (at {x} {y} {ang}) {eff(1.1, just)} (uuid "{uid(f"l{i}")}"))')
for i, (s, x, y, size, bold) in enumerate(texts):
    out.append(f'(text {q(s)} (exclude_from_sim no) (at {x} {y} 0) {eff(size, "left bottom", bold=bold)} (uuid "{uid(f"t{i}")}"))')
for i, (x1, y1, x2, y2) in enumerate(rects):
    out.append(f'(rectangle (start {x1} {y1}) (end {x2} {y2}) (stroke (width 0.15) (type dash)) (fill (type none)) (uuid "{uid(f"r{i}")}"))')
for (ref, value, lib_id, fp, lcsc, x, y, rot, mirror, rp, vp, hide_value, pins) in symbols:
    in_bom = "yes" if lcsc else "no"
    # field angle is relative to the symbol: counter-rotate so text stays horizontal
    fang = 90 if rot in (90, 270) else 0
    def field(name, val, off, hide=False):
        dx, dy, just = off
        if rot == 180 and just: just = {"left": "right", "right": "left"}[just]
        return f'(property {q(name)} {q(val)} (at {round(x + dx, 3)} {round(y + dy, 3)} {fang}) {eff(1.1, just, hide)})'
    s = f'(symbol (lib_id "{lib_id}") (at {x} {y} {rot})' + (f" (mirror {mirror})" if mirror else "")
    s += f' (unit 1) (exclude_from_sim no) (in_bom {in_bom}) (on_board yes) (dnp no) (uuid "{uid("s" + ref)}") '
    s += field("Reference", ref, rp) + field("Value", value, vp, hide_value) + field("Footprint", fp, (0, 0, None), True)
    s += field("Datasheet", "~", (0, 0, None), True) + field("LCSC", lcsc, (0, 0, None), True)
    for n in pins:
        s += f' (pin "{n}" (uuid "{uid(ref + "." + n)}"))'
    s += f' (instances (project "rec-modbus" (path "/{ROOT}" (reference "{ref}") (unit 1)))))'
    out.append(s)
out += power_out
out.append(f'(sheet_instances (path "/" (page "1"))) (embedded_fonts no))')
open(os.path.join(OUT, "rec-modbus.kicad_sch"), "w").write("\n".join(out) + "\n")
json.dump({r: uid("s" + r) for r in design.PARTS}, open("uuids.json", "w"))
missing = set(design.PARTS) - set(placed)
print("placed", len(placed), "symbols;", len(wires), "wire segments;", len(j), "junctions; unplaced:", sorted(missing))
