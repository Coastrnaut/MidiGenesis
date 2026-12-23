"""E49: which calls differ between the Windows record and the Linux run? python -I e49_linux_calls.py WINDOWS/calls.json LINUX/calls.json"""
import json, sys
a, b = (json.load(open(p, encoding="utf-8")) for p in sys.argv[1:3])
a, b = (x["calls"] if isinstance(x, dict) else x for x in (a, b))
def flat(x, p=""):
    if isinstance(x, dict): return {k: v for n, y in x.items() for k, v in flat(y, p + "/" + n).items()}
    return {p: json.dumps(x)}
SKIP = ("seconds", "path", "sha", "elapsed", "duration", "run_id", "time", "ms")
print("calls", len(a), len(b), "keys", list(flat(a[-1])))
for i, (x, y) in enumerate(zip(a, b), 1):
    x, y = flat(x), flat(y)
    d = {k: (x.get(k), y.get(k)) for k in x if x.get(k) != y.get(k) and not any(s in k.lower() for s in SKIP)}
    if d: print("call", i, {k: tuple(str(v)[:150] for v in t) for k, t in d.items()})
