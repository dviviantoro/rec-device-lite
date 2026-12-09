import json, sys, collections
d = json.load(open(sys.argv[1]))
OX, OY = 100.0, 60.0
for key in ("violations", "unconnected_items", "schematic_parity"):
    items = d.get(key) or []
    c = collections.Counter((v["severity"], v["type"]) for v in items)
    print(key, len(items), dict((f"{s}:{t}", n) for (s, t), n in c.items()))
    show = [v for v in items if v["type"] not in (sys.argv[3].split(",") if len(sys.argv) > 3 else [])]
    for v in show[:int(sys.argv[2]) if len(sys.argv) > 2 else 15]:
        if key == "unconnected_items": continue
        print("  ", v["type"], v["description"][:70], "|", " / ".join(f"{i['description'][:46]} @({i['pos']['x']-OX:.1f},{i['pos']['y']-OY:.1f})" for i in v["items"]))
