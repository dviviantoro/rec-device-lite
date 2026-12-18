import re, sys, os
BASE = "/Applications/KiCad/KiCad.app/Contents/SharedSupport/symbols"

def tokenize(s):
    return re.findall(r'"(?:\\.|[^"\\])*"|\(|\)|[^\s()"]+', s)

def parse(s):
    stack = [[]]
    for t in tokenize(s):
        if t == "(":
            stack.append([])
        elif t == ")":
            x = stack.pop(); stack[-1].append(x)
        else:
            stack[-1].append(t)
    return stack[0][0]

def libpath(lib):
    p = f"{BASE}/{lib}.kicad_sym"
    if os.path.exists(p): return [p]
    d = f"{BASE}/{lib}.kicad_symdir"
    if os.path.isdir(d): return [os.path.join(d, f) for f in os.listdir(d) if f.endswith(".kicad_sym")]
    raise FileNotFoundError(lib)

_cache = {}
def load(lib):
    if lib not in _cache:
        syms = {}
        for p in libpath(lib):
            tree = parse(open(p, encoding="utf-8").read())
            for n in tree:
                if isinstance(n, list) and n and n[0] == "symbol":
                    syms[n[1].strip('"')] = n
        _cache[lib] = syms
    return _cache[lib]
