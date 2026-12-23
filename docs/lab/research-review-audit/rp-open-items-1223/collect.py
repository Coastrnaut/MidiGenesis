"""Collect the engineering ids of each open research item and their state on main.

Usage: python -X utf8 collect.py REPO ENG_LEDGER_JSON OUT_TSV
Reads only the research ledger, the named tables and the item's own evidence pages. Closed folders are skipped by name.
"""
import collections, json, os, re, sys

CLOSED = ("holdout", "steer", "codex-wave", "codex-exchange", "docs/lab/owner")
AUDIT = "docs/lab/research-review-audit/"


def ids_in(text):
    """MG ids in a text; short forms 'MG-3985 to 3988' and 'MG-9000-9002' and 'MG-1306, 1310' are widened."""
    found = []
    for first, rest in re.findall(r"MG-(\d+)((?:(?:\s*(?:to|,|and|/|\.\.)\s*|-)(?:MG-)?\d{3,4}\b(?!\s*(?:bars|notes|files)))*)", text):
        last = int(first)
        found.append(last)
        for joiner, number in re.findall(r"(to|,|and|/|\.\.|-)\s*(?:MG-)?(\d{3,4})\b", rest):
            number = int(number)
            if joiner in ("to", "-", "..") and last < number < last + 30:
                found.extend(range(last + 1, number + 1))
            else:
                found.append(number)
            last = number
    return ["MG-%03d" % n for n in dict.fromkeys(found)]


def group(states):
    """The group by state only. 'unknown' is an id that main's ledger does not hold."""
    if not states:
        return "no id"
    return "all passed" if all(s == "pass" for s in states) else "waiting"


def planted():
    know = {"MG-001": "pass", "MG-002": "pending"}
    look = lambda text: group([know.get(i, "unknown") for i in ids_in(text)])
    assert look("MG-001") == "all passed"
    assert look("MG-001 and MG-002") == "waiting"
    assert look("MG-001, MG-9000") == "waiting"
    assert look("nothing named") == "no id"
    assert ids_in("MG-3985 to 3988") == ["MG-3985", "MG-3986", "MG-3987", "MG-3988"]


def read(path):
    if any(word in path.lower() for word in CLOSED) or not os.path.isfile(path):
        return ""
    return open(path, encoding="utf8").read()


def main():
    planted()
    repo, ledger, out = sys.argv[1:4]
    os.chdir(repo)
    engineering = {f["id"]: f for f in json.load(open(ledger, encoding="utf8"))["features"]}
    items = [f for f in json.load(open("docs/lab/paper/ledger.json", encoding="utf8"))["features"]
             if f["status"] == "pending" and str(f.get("outcome")).startswith(("covered", "needs-engineering"))]
    rows = collections.defaultdict(str)
    for name in sorted(os.listdir(AUDIT)):
        if re.fullmatch(r"rp-loop-[a-y]\.tsv|covered-items-1222\.tsv", name):
            for line in read(AUDIT + name).splitlines()[1:]:
                rows[line.split("\t")[0]] += line + "\n"
    named_by = collections.defaultdict(list)
    for feature in engineering.values():
        for item in set(re.findall(r"RP-\d+", json.dumps(feature))):
            named_by[item].append(feature["id"])
    with open(out, "w", encoding="utf8", newline="\n") as f:
        f.write("id\tkind\tgroup by state\tids in outcome\tids in tables\tids whose text names the item\tother ids on its pages\n")
        for item in items:
            places = [ids_in(item["outcome"]), ids_in(rows[item["id"]]), named_by[item["id"]]]
            lines = [l for path in item.get("evidence") or [] for l in read(path).splitlines() if item["id"] in l]
            places.append(ids_in("\n".join(lines)))
            seen, cells = set(), []
            for place in places:
                fresh = [i for i in place if i not in seen]
                seen.update(fresh)
                cells.append(" ".join(i + ":" + engineering.get(i, {"state": "unknown"})["state"] for i in fresh))
            states = [part.split(":")[1] for cell in cells for part in cell.split()]
            f.write("\t".join([item["id"], item["outcome"].split(":")[0], group(states)] + cells) + "\n")


main()
