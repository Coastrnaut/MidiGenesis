"""E65: which field fails in each cell, and what the program itself said about the sections. Reads recorded calls only."""
import json, sys
from collections import Counter
base = sys.argv[1] + "/"            # .../rc1/offline/E65-r2/E-65
cells = json.load(open(base + "steps.json", encoding="utf8"))["cells"]
load = lambda n: json.load(open(f"{base}recorded/call-{n:04d}.json", encoding="utf8"))["result"]
fields, single, passing, review, counts, wrong_count, by_review = Counter(), Counter(), Counter(), Counter(), Counter(), Counter(), Counter()
total = 0
for c in cells:
    made, judged = load(c["create_call"]), load(c["adherence_call"])
    total += 1
    failed = tuple(judged["failed_fields"])
    ok = judged["outcome"] == "pass"
    passing[c["preset"]] += ok
    for f in failed: fields[f] += 1
    single[failed] += 1
    rv = made.get("review") or {}
    kind = "sections restored" if any("sections" == (r.get("field") if isinstance(r, dict) else r) for r in rv.get("restored", [])) else \
           "sections not restored" if any(r["field"] == "sections" for r in rv.get("not_restored", [])) else "sections not mentioned"
    review[kind] += 1
    by_review[(kind, "pass" if ok else "fail")] += 1
    for r in rv.get("not_restored", []): counts[(r["field"], r["reason"].split("(")[0].strip(), ", ".join(sorted(set(r["reason"].split("(")[-1].rstrip(")").split(", ")))))] += 1
    s = judged["plan_vs_brief"]["sections"]
    wrong_count["sections: " + ("same count" if s["actual"] == s["requested"] else "other count") + (", pass" if s["pass"] else ", fail")] += 1
print("cells", total, "pass", sum(passing.values()), "presets with a pass", {k: v for k, v in passing.items() if v})
print("fields that fail:", dict(fields)); print("sets of failing fields:", dict(single))
print("section count:", dict(wrong_count)); print("review step:", dict(review)); print("review step against outcome:", dict(by_review))
print("not restored, reasons:"); [print("  ", v, k) for k, v in counts.most_common(12)]
# Is a section name that a track uses missing from the brief's own list, exactly when the sections were not put back?
import re
word = lambda n: re.sub(r"\W+", "_", n.strip()).upper(); match = Counter()
for c in cells:
    made, judged = load(c["create_call"]), load(c["adherence_call"])
    text = open(f"{base}cells/{c['brief']}-{c['preset']}.mgl", encoding="utf8").read()
    tr = " ".join(l for l in text.splitlines() if l.startswith("TRACK"))
    uses = set(re.findall(r"\bIN (\w+) \{", tr)) | {n.strip() for m in re.findall(r"SECTIONS ([\w, ]+)", tr) for n in m.split(",")}
    asked = {word(d["requested_label"]) for d in judged["plan_vs_brief"]["sections"]["detail"] if d.get("requested_label")}
    match[("a track names a section that the brief does not have" if uses - asked else "every name is in the brief", "put back" if "sections" in made["review"]["restored"] else "not put back")] += 1
print("names used by tracks:", dict(match))
