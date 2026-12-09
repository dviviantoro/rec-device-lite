import json, math, pcbnew, design
FPDIR = "/Applications/KiCad/KiCad.app/Contents/SharedSupport/footprints"
U = 0.254  # EasyEDA unit in mm

def kicad_pads(fp):
    lib, name = fp.split(":")
    f = pcbnew.FootprintLoad(f"{FPDIR}/{lib}.pretty", name)
    d = {}
    for p in f.Pads():
        n = p.GetNumber()
        if not n: continue
        d.setdefault(n, []).append((pcbnew.ToMM(p.GetPosition().x), pcbnew.ToMM(p.GetPosition().y), pcbnew.ToMM(p.GetSizeX()), pcbnew.ToMM(p.GetSizeY())))
    return d

def eda_pads(code):
    r = json.load(open(f"cache/eda_{code}.json"))["result"]
    ds = r["packageDetail"]["dataStr"]
    ox, oy = float(ds["head"]["x"]), float(ds["head"]["y"])
    d = {}
    for s in ds["shape"]:
        if s.startswith("PAD~"):
            a = s.split("~")
            d.setdefault(a[8], []).append(((float(a[2]) - ox) * U, (float(a[3]) - oy) * U, float(a[4]) * U, float(a[5]) * U))
    names = {}
    for s in (r.get("dataStr") or {}).get("shape", []):
        if s.startswith("P~"):
            parts = s.split("^^")
            try: names[parts[4].split("~")[4]] = parts[3].split("~")[4]
            except IndexError: pass
    return d, names

def rot(x, y, deg):   # counter-clockwise on screen (y points down)
    c, s = round(math.cos(math.radians(deg))), round(math.sin(math.radians(deg)))
    return (x * c + y * s, -x * s + y * c)

def centre(l):
    return (sum(p[0] for p in l) / len(l), sum(p[1] for p in l) / len(l))

# KiCad pad number -> JLCPCB pad number, where matching by number would be wrong
PADMAP = {"C2286": {"1": "2", "2": "1"},   # this LED's JLC footprint calls the ANODE pad 1 (KiCad pad 1 is the cathode)
          "C6186": {"1": "1", "3": "3"}}   # SOT-223: JLC numbers the tab 4, KiCad numbers it 2; fit on pins 1 and 3

def fit(code, fp):
    k = kicad_pads(fp); e, names = eda_pads(code)
    if code in PADMAP:
        m = PADMAP[code]
        k = {m[n]: k[n] for n in m}
        e = {n: e[n] for n in m.values()}
    common = sorted(set(k) & set(e))
    best = None
    for delta in (0, 90, 180, 270):
        kr = {n: rot(*centre(k[n]), delta) for n in common}
        ec = {n: centre(e[n]) for n in common}
        tx = sum(ec[n][0] - kr[n][0] for n in common) / len(common)
        ty = sum(ec[n][1] - kr[n][1] for n in common) / len(common)
        err = max(math.hypot(kr[n][0] + tx - ec[n][0], kr[n][1] + ty - ec[n][1]) for n in common)
        if best is None or err < best[0] - 1e-6: best = (err, delta, (tx, ty))
    return best, sorted(k), sorted(e), names

if __name__ == "__main__":
    seen = {}
    for ref, (v, s, fp, code, pins) in design.PARTS.items():
        if code and (code, fp) not in seen:
            seen[(code, fp)] = ref
    out = {}
    for (code, fp), ref in seen.items():
        (err, delta, t), kn, en, names = fit(code, fp)
        out[code] = {"delta": delta, "t": t, "err": err}
        flag = "" if err < 0.45 and kn == en else "   <-- CHECK"
        print(f"{ref:4s} {code:10s} rot {delta:3d}  max pad err {err:5.2f} mm  kicad {kn if len(kn)<8 else len(kn)} jlc {en if len(en)<8 else len(en)} {flag}")
        if names and (ref[0] in "DCU" and len(names) <= 5):
            print(f"       JLC pin names: {names}")
    json.dump(out, open("fpfit.json", "w"), indent=1)
