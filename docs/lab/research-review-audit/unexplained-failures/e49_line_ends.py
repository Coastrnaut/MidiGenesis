"""E49, byte arm: do the 28 start files have the same bytes on Windows and Linux? Counts carriage returns in the stored files of build 3190b5597. Argument: the run folder."""
import json, os, subprocess, sys
b = sys.argv[1] + "/recorded/"; group = {}
for l in open(b + "index.jsonl", encoding="utf8"):
    if '"bytes"' not in l: continue
    d = json.loads(l); path = d["argv"][-1]; r = json.load(open(b + os.path.basename(d["path"]), encoding="utf8"))["result"]
    raw = subprocess.run(["git", "cat-file", "blob", "3190b5597:" + path], capture_output=True, check=True).stdout
    attr = subprocess.run(["git", "check-attr", "--source=3190b5597", "text", "eol", "--", path], capture_output=True, text=True).stdout
    kind = ("fixed bytes" if "text: unset" in attr else "no rule: Windows checkout writes CR LF, Linux writes LF") + f"; stored CR {raw.count(bytes([13]))}"
    g = group.setdefault(kind, [0, 0, 0, 0]); g[0] += 1
    for i, k in enumerate(("compiled", "parsed", "refused"), 1): g[i] += r[k]
    if "no rule" in kind: print(path, "lines", raw.count(b"\n"), "stored CR", raw.count(b"\r"), "| parsed", r["parsed"], "refused", r["refused"], "compiled", r["compiled"])
for k, g in group.items(): print(k, dict(zip(("files", "compiled", "parsed", "refused"), g)))
print("Windows sum minus Linux sum (printed): compiled", 1069 - 1067, "parsed", 2507 - 2489, "refused", 1438 - 1422)
