"""E65: does the restored key explain the failed keys, and do the plans that keep their own sections name them on a track?"""
import json, re, sys
from collections import Counter
base = sys.argv[1] + "/"
cells = json.load(open(base + "steps.json", encoding="utf8"))["cells"]
load = lambda n: json.load(open(f"{base}recorded/call-{n:04d}.json", encoding="utf8"))["result"]
PC = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
def pc(t): return (PC[t[0].upper()] + t[1:].count("#") - t[1:].count("b")) % 12
named, mode, relation, minor_text, review_key = Counter(), Counter(), Counter(), Counter(), Counter()
for c in cells:
    made, judged = load(c["create_call"]), load(c["adherence_call"])
    preset = c["preset"]
    text = open(f"{base}cells/{c['brief']}-{preset}.mgl", encoding="utf8").read()
    tracks = [l for l in text.splitlines() if l.startswith("TRACK")]
    names = {l.split()[1] for l in text.splitlines() if l.startswith("SECTION")}
    # a name other than INTRO/OUTRO: those two are usual in the briefs' own lists as well
    uses = set(re.findall(r"\bIN (\w+) \{", " ".join(tracks))) | {n.strip() for m in re.findall(r"SECTIONS ([\w, ]+)", " ".join(tracks)) for n in m.split(",")}
    restored = "sections" in str(made["review"]["restored"])
    named[("restored" if restored else "not restored", "tracks name sections: " + ("none" if not uses else "only INTRO/OUTRO" if uses <= {"INTRO", "OUTRO"} else "others too"))] += 1
    want = judged["plan_vs_brief"]["key"]["requested"]; got = (judged.get("realised_key") or {}).get("key")
    bad = "score_vs_plan.key" in judged["failed_fields"]
    wm = want.split()[1].lower() if want else "?"
    mode[(wm, "key fails" if bad else "key passes")] += 1
    romans = " ".join(re.findall(r"^HARMONY [^{]*\{(.*)\}", text, re.M))
    kind = "minor tonic chord" if re.search(r"(?<![\w#])i(?![\w])", romans) else "major tonic chord" if re.search(r"(?<![\w#])I(?![\w])", romans) else "no roman tonic"
    minor_text[(wm, kind, "key fails" if bad else "key passes")] += 1
    if bad and got:
        gt, gm = got.split()[:2]; wt = want.split()[0]
        relation[(wm, "found " + gm.lower(), (pc(gt) - pc(wt)) % 12)] += 1
print("sections named on tracks:"); [print("  ", v, k) for k, v in sorted(named.items())]
print("asked mode:"); [print("  ", v, k) for k, v in sorted(mode.items())]
print("mode asked, tonic chord written, key:"); [print("  ", v, k) for k, v in sorted(minor_text.items())]
print("asked mode, found mode, semitones from asked tonic:"); [print("  ", v, k) for k, v in relation.most_common(14)]
