import sys, design, symlib
tree = symlib.parse(open(sys.argv[1]).read())
nets = {}
for sec in tree:
    if isinstance(sec, list) and sec[0] == "nets":
        for n in sec[1:]:
            d = {c[0]: c for c in n if isinstance(c, list) and c[0] in ("name",)}
            name = d["name"][1].strip('"').lstrip("/")
            nodes = []
            for c in n:
                if isinstance(c, list) and c[0] == "node":
                    f = {x[0]: x[1].strip('"') for x in c if isinstance(x, list) and len(x) > 1}
                    nodes.append((f["ref"], f["pin"]))
            nets[name] = sorted(nodes)
want = {k: sorted(v) for k, v in design.nets().items()}
got = {k: v for k, v in nets.items() if not k.startswith("unconnected-")}
bad = 0
for k in sorted(set(want) | set(got)):
    if want.get(k) != got.get(k):
        bad += 1
        print("DIFF", k, "\n   design:", want.get(k), "\n   schematic:", got.get(k))
print(f"{len(want)} nets in design, {len(got)} in schematic, {bad} differences")
print("unconnected pins in schematic:", [k for k in nets if k.startswith("unconnected-")])
