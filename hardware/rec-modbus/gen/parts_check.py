import json, urllib.request, time, os, design
os.makedirs("cache", exist_ok=True)
def get(url, name):
    p = f"cache/{name}.json"
    if os.path.exists(p): return json.load(open(p))
    for attempt in range(3):
        try:
            time.sleep(3 + 12 * attempt)
            req = urllib.request.Request(url, headers={"User-Agent": "parts-lookup"})
            d = json.load(urllib.request.urlopen(req, timeout=30))
            json.dump(d, open(p, "w"))
            return d
        except Exception as e:
            err = e
    print("   !!", name, err)
    return {}
codes = {}
for ref, (v, s, f, l, p) in design.PARTS.items():
    if l: codes.setdefault(l, []).append((ref, v, f))
info = {}
for c, uses in codes.items():
    r = get(f"https://wmsc.lcsc.com/ftps/wm/product/detail?productCode={c}", "lcsc_" + c).get("result") or {}
    e = get(f"https://easyeda.com/api/products/{c}/components?version=6.4.19.5", "eda_" + c).get("result") or {}
    info[c] = {"model": r.get("productModel"), "stock": r.get("stockNumber"), "eda": bool(e.get("packageDetail"))}
    print(f"{c:10s} {str(r.get('productModel'))[:26]:26s} stock {r.get('stockNumber')!s:>8s}  footprint:{'yes' if info[c]['eda'] else 'NO '}  {','.join(u[0] for u in uses)}", flush=True)
