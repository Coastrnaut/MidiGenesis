"""Follow every finding of RP-246..249 and RP-251..258 to where it is now. Run: python -X utf8 -I join.py <repo root>"""
import collections, csv, json, os, random, re, sys

root = sys.argv[1]
here = os.path.dirname(os.path.abspath(__file__))
ITEMS = ["RP-%d" % n for n in (246, 247, 248, 249, 251, 252, 253, 254, 255, 256, 257, 258)]
# Words of doubt or of a task, fixed before the first run.
WORDS = ("should|must|need|todo|open|unclear|unknown|not checked|unchecked|unverified|unresolved|missing|wrong|contradict|"
         "mismatch|stale|not yet|pending|verify|recheck|question|doubt|never|fail|incomplete|cannot|differ|defect|bug|fix")
word = re.compile(r"\b(" + WORDS + r")", re.I)


def table(path):
    with open(os.path.join(root, path), encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE))


full = "docs/lab/idea-inventory/rp-split/full/"
ledger = json.load(open(os.path.join(root, "docs/lab/paper/ledger.json"), encoding="utf-8"))
features = {x["id"]: x for x in ledger["features"]}
at_split = {x["id"]: x for x in json.load(open(os.path.join(root, full + "ledger.new.json"), encoding="utf-8"))["features"]}
ids = {}
with open(os.path.join(root, full + "id-map.tsv"), encoding="utf-8") as f:
    for line in f:
        a = line.rstrip("\n").split("\t")
        for i, j in ((0, 1), (1, 0)):
            if a[j].startswith("RP-") and not a[i].startswith("RP-"):
                ids[a[i]] = a[j]
rowmap = {}
for m in table(full + "rp-split-map.tsv"):
    rowmap.setdefault((m["table"], m["row_key"]), []).append(m)

out, print_rows = [], []
for item in ITEMS:
    rows = table("docs/lab/paper/findings/%s.tsv" % item)
    count = collections.Counter()
    for r in rows:
        hits = rowmap.get((item, r["row_key"]), [])
        if not hits:
            hits = [m for t in (item, item + "-addenda") for m in rowmap.get((t, r["row_key"]), [])]
        m = hits[0] if hits else None
        where = ids.get(m["item_id"], m["item_id"]) if m else ""
        kept = m["kept_as"] if m else "NOT IN MAP"
        status = features[where]["status"] if where in features else ""
        doubt = "yes" if word.search(r["summary"]) else "no"
        count[kept if kept in ("dropped", "NOT IN MAP", "info-reclassified") else (status or "ITEM GONE")] += 1
        count["rows"] += 1
        out.append([item, r["row_key"], r["subtype"], kept, where, status, doubt, r["summary"]])
    print(item, dict(count))

with open(os.path.join(here, "rows.tsv"), "w", encoding="utf-8", newline="\n") as f:
    f.write("item\trow_key\tsubtype\tkept_as\tnow_in\tstatus\tdoubt_word\n")
    for o in out:
        f.write("\t".join(o[:7]) + "\n")

lost = 0
for i, x in at_split.items():
    now = features.get(i)
    before = {(f[0], f[1]) for f in x.get("findings", [])}
    after = {(f[0], f[1]) for f in (now or {}).get("findings", [])}
    if before - after:
        lost += len(before - after)
        print("findings gone since the split:", i, len(before - after), now and now["status"])
print("findings gone since the split, all items:", lost)

random.seed(1223)
if len(sys.argv) > 2:
    scratch = sys.argv[2]
    with open(os.path.join(scratch, "dropped.txt"), "w", encoding="utf-8") as f:
        for item in ITEMS:
            d = [o for o in out if o[0] == item and o[3] in ("dropped", "info-reclassified", "NOT IN MAP")]
            yes = [o for o in d if o[6] == "yes"]
            no = [o for o in d if o[6] == "no"]
            pick = random.sample(no, min(30, len(no)))
            print(item, "dropped", len(d), "with a word", len(yes), "rest", len(no), "sampled", len(pick))
            for o in yes + pick:
                f.write("%s|%s|%s|%s\n" % (o[0], o[3], o[1][-60:], o[7]))
