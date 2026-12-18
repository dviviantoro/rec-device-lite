"""Print the design rule check result and fail if anything is left.   drcshow.py drc.json"""
import json, sys
from board_place import OX, OY
d = json.load(open(sys.argv[1]))
total = 0
for key in ("violations", "unconnected_items", "schematic_parity"):
    items = d.get(key) or []
    total += len(items)
    print(key, len(items))
    for v in items[:25]:
        print("  ", v["severity"], v["type"], v["description"][:90], "|",
              " / ".join(f"{i['description'][:40]} @({i['pos']['x'] - OX:.1f},{i['pos']['y'] - OY:.1f})" for i in v["items"]))
sys.exit("DRC is not clean" if total else 0)
