"""E42: which paraphrases lost the metre, and what did they have in common?  Argument 1: the run folder; argument 2: folder with the brief files of build 3190b5597."""
import json, re, sys
from collections import Counter
text, tmpl = {}, {}
for n in range(1, 25):
    b = json.load(open(f"{sys.argv[2]}/main-{n:02d}.json", encoding="utf8"))
    for p in b["paraphrases"]: text[p["id"]] = p["text"].lower()
rows, lost = Counter(), []
for p in json.load(open(sys.argv[1] + "/pairs.json", encoding="utf8"))["pairs"]:
    m, t = p["fields"]["metre"], text[p["id"]]
    kind = ("digits" if re.search(r"\b\d{1,2}\s*/\s*(2|4|8|16)\b", t) else "word waltz" if "waltz" in t else "metre only in words") + (", 4/4 asked" if m["target"] == "4/4" else ", other metre asked")
    rows[(kind, m["verdict"], m["target_check"])] += 1
    if m["verdict"] != "same": lost.append((p["id"], p["templates"], m["original"], m["paraphrase"]))
for k, n in sorted(rows.items()): print(n, k)
for l in lost: print(l)
