# Byte counts for pilot-report.md: per-record bytes (own items plus own src entries) and projections.
import json, os
P = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
raw = open(os.path.join(P, "pilot.json"), "rb").read(); doc = json.loads(raw)
J = lambda x: len(json.dumps(x, separators=(",", ":"), ensure_ascii=False).encode("utf-8"))
src = doc["src"]; its = doc["items"]
def keys(o): return {l.split(":", 1)[0] for f in o["f"] for l in f[1].split(";")}
def grp(o): return "rej" if o["id"] == "P-REJ" else "meas" if o["id"].startswith("P-M") else "archive" if o["act"] == "archive" else "main"
print("file", len(raw), "src", J(src), "legend", J({"@a": src["@a"]}))
for g in ["main", "archive", "rej", "meas"]:
    sel = [o for o in its if grp(o) == g]
    print(g, "items", len(sel), "headers", sum(J(o) - J(o["f"]) for o in sel), "findings", sum(J(o["f"]) for o in sel), "nf", sum(len(o["f"]) for o in sel), "own-src", J({k: src[k] for o in sel for k in keys(o)}))
for rp in ["RP-250", "RP-252", "RP-257"]:
    sel = [o for o in its if o["parent"] == rp and grp(o) in ("main", "archive")]
    ib = sum(J(o) + 1 for o in sel); sb = J({k: src[k] for o in sel for k in keys(o)})
    print(rp, "items", len(sel), "item-bytes", ib, "own-src", sb, "per-row", round((ib + sb) / 200, 1))
