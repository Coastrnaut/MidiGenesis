"""Compare the second decisions with the first screener's key (RP-648, RP-649).

Run from the repository root:  python -I docs/lab/research-review-audit/rp-second-screening-agree.py
Prints one row per claim: include against exclude, then on topic against irrelevant, with Cohen's kappa.
Rows the second screener could not decide are left out of both, as is the one row whose title gave the answer away.
"""
FOLDER = "docs/lab/research-review-audit/rp-second-screening-"
NOT_BLIND = ["C15-054"]


def read(name):
    table = {}
    with open(FOLDER + name, encoding="utf-8") as f:
        for line in f:
            cells = line.rstrip("\n").split("\t")
            if line.startswith("#") or cells[0] == "id":
                continue
            table[cells[0]] = cells[1:]
    return table


def kappa(both, first_only, second_only, neither):
    n = both + first_only + second_only + neither
    first = both + first_only
    second = both + second_only
    observed = (both + neither) / n
    chance = (first * second + (n - first) * (n - second)) / (n * n)
    text = "undefined" if chance == 1 else "%.2f" % ((observed - chance) / (1 - chance))
    return "%d/%d/%d/%d\t%.1f%%\t%s" % (both, first_only, second_only, neither, 100 * observed, text)


sheet = read("sheet.tsv")
second = read("decisions.tsv")
key = read("key.tsv")
assert sheet.keys() == second.keys() == key.keys()

print("counts are: both yes / first only / second only / both no")
print("claim\tsample\tundecided\tinclude counts\tagree\tkappa\ton-topic counts\tagree\tkappa")
for claim in sorted({row[0] for row in sheet.values()}) + ["all"]:
    ids = [i for i in sheet if claim in (sheet[i][0], "all")]
    used = [i for i in ids if second[i][0] != "C" and i not in NOT_BLIND]
    include = [0, 0, 0, 0]
    topic = [0, 0, 0, 0]
    for i in used:
        stance, decision = key[i][0], key[i][1]
        for counts, one, two in ((include, decision == "include", second[i][0] == "I"),
                                 (topic, stance != "irrelevant", second[i][0] != "X")):
            counts[(0 if two else 1) if one else (2 if two else 3)] += 1
    undecided = sum(second[i][0] == "C" for i in ids)
    print(claim, len(ids), undecided, kappa(*include), kappa(*topic), sep="\t")
