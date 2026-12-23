"""RP-763 (group R71): find today's destination of every inventory idea that is missing, partly done or had none.

Usage: python -I trace71.py ENGINEERING_LEDGER.json   (run from the repository root of research/paper)
Reads only the inventory tables, the two ledgers and the id maps. Writes trace71.tsv beside this file.
"""
import collections, json, os, re, sys

INV = "docs/lab/idea-inventory/"
def table(path):
    with open(path, encoding="utf-8") as f:
        return [line.rstrip("\n").split("\t") for line in f][1:]

ideas = table(INV + "merged/ideas.tsv")
eng = {f["id"]: f for f in json.load(open(sys.argv[1], encoding="utf-8"))["features"]}
res = {f["id"]: f for f in json.load(open("docs/lab/paper/ledger.json", encoding="utf-8"))["features"]}
state = {k: v["state"] for k, v in eng.items()} | {k: v["status"] for k, v in res.items()}

named = collections.defaultdict(set)              # idea -> engineering ids whose own text names it
for fid, f in eng.items():
    for idea in re.findall(r"R-IDEA-\d+", json.dumps(f)):
        named[idea].add(fid)
split = dict(table(INV + "rp-split/full/id-map.tsv"))   # split item -> research id
research = collections.defaultdict(set)           # idea -> research ids that hold it as a finding
for row in table(INV + "rp-split/full/rp-split-map.tsv"):
    idea = re.search(r"R-IDEA-\d+", row[0])
    if idea and row[3] in split:
        research[idea[0]].add(split[row[3]])
for source, idea, rp in table(INV + "merged/rp-mapping.tsv"):
    if source == "research" and not research[idea]:
        research[idea].add(rp)
current = collections.defaultdict(set)            # idea -> id of the closing tally of 2026-12-11
for unit, kind, cls, item, *_ in table(INV + "merged/closing-tally/research-current.tsv"):
    if re.fullmatch(r"(MG|RP)-\d+\w*", item):
        current[unit.split(":")[0]].add(item)

out, count = [], collections.Counter()
for idea, part, source, summary, kind, status, evidence, _, cross, decision, _ in ideas:
    if status not in ("missing", "partly done") and cross != "c":
        continue
    old = set(re.findall(r"\b(?:MG|RP)-\d+\b", cross)) | current[idea]
    best = named[idea] or research[idea] or old
    states = {state.get(i, "not in ledger") for i in best}
    if not best:
        label = "no id"
    elif states <= {"pass", "passed", "done", "superseded"}:
        label = "closed"
    else:
        label = "open item"
    how = "named" if named[idea] else "finding" if research[idea] else "crosswalk" if old else "-"
    count[(("had none" if cross == "c" else "had id"), status, label, how)] += 1
    out.append([idea, part, status, cross, how, label, " ".join(f"{i}={state.get(i, '?')}" for i in sorted(best)),
                source.split(";")[0], kind, summary])
here = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(here, "trace71.tsv"), "w", encoding="utf-8", newline="\n") as f:
    f.write("idea\tpart\tinventory_status\tcrosswalk_1211\tfound_by\tlabel\titems_today\n")
    f.writelines("\t".join(r[:7]) + "\n" for r in out)
with open(sys.argv[2] if len(sys.argv) > 2 else os.devnull, "w", encoding="utf-8", newline="\n") as f:
    f.writelines("\t".join(r) + "\n" for r in out)
for key, n in sorted(count.items()):
    print(n, *key, sep="\t")
