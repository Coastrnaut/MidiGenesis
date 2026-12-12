"""Re-derive one reported number per claim family from the stored run files alone (RP-419).

Uses only the standard library and the files committed in the results repository (7f0a854c2b). It does not call any
MidiGenesis program and does not read a result from result.json, except to print it beside the derived value.

    python -I record_rederive.py [C:/GIT/MidiGenesis-out]
"""
import json, math, statistics, sys
from collections import defaultdict
from pathlib import Path

OUT = Path(sys.argv[1] if len(sys.argv) > 1 else "C:/GIT/MidiGenesis-out")


def load(entry, name):
    return json.loads((OUT / f"rc1/offline/{entry}-r2/E-{entry[1:]}/{name}").read_text(encoding="utf-8"))


def reported(entry, *keys):
    x = load(entry, "result.json")["primary"]
    for k in keys:
        x = x[k]
    return x


def show(entry, family, what, got, want):
    if isinstance(got, float) or isinstance(want, float):
        same = math.isclose(got, want, rel_tol=1e-6, abs_tol=1e-9)
    else:
        same = got == want
    print(entry, family, what, f"derived {got}", f"stored {want}", "EQUAL" if same else "DIFFERS", sep="\t")


def unit_means(entry):
    """Mean over seeds of the stored paired differences, one value per song."""
    groups = defaultdict(list)
    for row in load(entry, "raw.json")["rows"]:
        groups[row["unit"]].append(next(iter(row["values"].values())))
    return [statistics.fmean(v) for v in groups.values()]


def wilcoxon_greater(values):
    """Exact one-sided signed-rank p with zeros ranked first, then dropped (Pratt); returns p, W+, W-, non-zero n."""
    v = sorted((round(abs(x), 12), x) for x in values)
    ranks, i = [], 0
    while i < len(v):
        j = i
        while j < len(v) and v[j][0] == v[i][0]:
            j += 1
        ranks += [((i + 1 + j) / 2, x) for _, x in v[i:j]]
        i = j
    ranks = [(r, x) for r, x in ranks if abs(x) > 1e-12]
    plus, dist = sum(r for r, x in ranks if x > 0), {0.0: 1}
    for r, _ in ranks:
        new = defaultdict(int)
        for s, c in dist.items():
            new[s] += c
            new[s + r] += c
        dist = new
    p = sum(c for s, c in dist.items() if s >= plus - 1e-9) / 2 ** len(ranks)
    return p, plus, sum(r for r, x in ranks if x < 0), len(ranks)


def hodges_lehmann(v):
    return statistics.median((v[i] + v[j]) / 2 for i in range(len(v)) for j in range(i, len(v)))


def t_upper(t, df, steps=200000):
    """Upper tail of Student's t, by Simpson integration from 0 to t."""
    c = math.exp(math.lgamma((df + 1) / 2) - math.lgamma(df / 2)) / math.sqrt(df * math.pi)
    f = lambda x: c * (1 + x * x / df) ** (-(df + 1) / 2)
    h = t / steps
    return 0.5 - h / 3 * (f(0) + f(t) + sum((4 if k % 2 else 2) * f(k * h) for k in range(1, steps)))


def auc(ref, ctrl):
    return sum((a > b) + 0.5 * (a == b) for a in ref for b in ctrl) / (len(ref) * len(ctrl))


# paired contrasts
for e, fam in (("E02", "C02-R1"), ("E10", "C13-R3"), ("E17", "C17-R3"), ("E47", "C04-R3")):
    v = unit_means(e)
    p, plus, minus, n = wilcoxon_greater(v)
    show(e, fam, f"Hodges-Lehmann shift ({n} of {len(v)} songs non-zero)", hodges_lehmann(v), reported(e, "estimate"))
    show(e, fam, f"raw p (W+ {plus}, W- {minus})", p, reported(e, "p_raw"))

v = unit_means("E50")
t = statistics.fmean(v) / (statistics.stdev(v) / math.sqrt(len(v)))
show("E50", "C05-R3", f"mean code difference ({sum(x != 0 for x in v)} of {len(v)} codes changed)", statistics.fmean(v),
     reported("E50", "estimate"))
show("E50", "C05-R3", "raw p (cluster mean t)", t_upper(t, len(v) - 1), reported("E50", "p_raw"))

v = unit_means("E29")
print("E29\tC06-R1\tsongs with any difference", sum(x != 0 for x in v), "of", len(v), "(no estimate)")

# monotone controls
by = defaultdict(list)
for u in load("E03", "per-song.json")["units"]:
    by[u["param"]].append(u)
medians = {k: statistics.median(u["rho"] for u in x if not u["undefined"]) for k, x in by.items()}
for k, m in medians.items():
    show("E03", "C16-R1", f"median rho {k}", m, reported("E03", "by_param", k, "median_rho"))
show("E03", "C16-R1", "smallest median", min(medians.values()), reported("E03", "estimate"))
show("E03", "C16-R1", "swing dead zones", sum(len(u["dead_zones"]) for u in by["swing"]),
     reported("E03", "by_param", "swing", "dead_zones"))

# recurrence detector
d, sec = load("E04", "cases.json"), load("E04", "result.json")["secondary"]
seen = [c["motif"] for c in d["cases"] if c["motif"]]
show("E04", "C15-R2", f"plantings found, of {len(seen)} accepted ({len(d['cases'])} tried)", sum(m["flag"] for m in seen),
     reported("E04", "cases"))
neg = {s: [n["motif"] for n in d["negatives"] if n["source"] == s and not n["related"]] for s in "ab"}
for s, name in (("a", "unrelated songs"), ("b", "engine-made songs")):
    want = sec["false_positive"]["motif"][s]["primary_view"]
    show("E04", "C15-R2", f"false positives on {name}, of {len(neg[s])}", sum(m["flag"] for m in neg[s]), want["k"])
show("E04", "C15-R2", "AUC", auc([m["score"] for m in seen], [m["score"] for m in neg["a"] + neg["b"]]),
     sec["auc"]["motif"]["primary_view"]["estimate"])

# zero-event checks
bad = [i for i in load("E05", "items.json") if i["label"] == "invalid"]
k = sum(i["lint"] == "passed" for i in bad)
show("E05", "C05-R2", f"invalid items accepted, of {len(bad)} (refused by an internal error: "
     f"{sum(i['lint'] == 'internal' for i in bad)})", k, reported("E05", "k"))
show("E05", "C05-R2", "raw p = 0.95^n", 0.95 ** len(bad), reported("E05", "p_raw"))
adj = [c for c in load("E06", "cases-result.json") if c["locks"] == "on" and c["condition"] == "adjacent"]
show("E06", "C07-R3", f"refusals, of {len(adj)}", sum(not c["committed"] for c in adj), reported("E06", "k"))
show("E06", "C07-R3", "raw p = 0.9^n", 0.9 ** len(adj), reported("E06", "p_raw"))
h = load("E08", "histories.json")["histories"]
killed = [x for x in h if x["stop"]["killed"]]
show("E08", "C09-R1", f"histories with a loss, of {len(h)}", sum(bool(x["recovery"]["lost"]) for x in h), reported("E08", "loss_count"))
show("E08", "C09-R1", "raw p = 0.99^n", 0.99 ** len(h), reported("E08", "p_raw"))
print(f"E08\tC09-R1\tprocess really killed in {len(killed)}; losses there "
      f"{sum(bool(x['recovery']['lost']) for x in killed)}; p on those only {0.99 ** len(killed):.4f}")

# composite against trivial generators: scores come from the recorded analyze calls
base, score = OUT / "rc1/offline/E59-r2/E-59", defaultdict(list)
for line in (base / "recorded/index.jsonl").read_text(encoding="utf-8").splitlines():
    c = json.loads(line)
    if c["argv"][2] == "analyze":
        r = json.loads((base / c["path"]).read_text(encoding="utf-8"))
        kind = c["argv"][-1].split("-")[0]
        score[kind].append(r["result"]["composite"]["score"])
for g in ("chord", "arpeggio", "random"):
    show("E59", "C13-R1", f"composite AUC against {g} ({len(score['main'])} vs {len(score[g])})",
         round(auc(score["main"], score[g]), 6), reported("E59", "by_generator", g, "auc"))

# counts outside the claim families
rows = [[x.split("\t") for x in (OUT / f"rc1/offline/E01-r2/E-01/hashes-{c}.tsv").read_text().splitlines()
         if x[0] != "#"][1:] for c in ("release", "core-release", "fp-fast-probe")]
rel, core, fast = ({tuple(r[:3]): r[3] for r in x} for x in rows)
show("E01", "check", "identical files, release and core-release", sum(core[k] == s for k, s in rel.items()),
     reported("E01", "identical"))
print("E01\tcheck\tidentical files, release and fast-math probe", sum(fast[k] == s for k, s in rel.items()), "of", len(rel))
show("E07", "check", "notes kept exactly", sum(u["exact"] for u in load("E07", "units.json")), reported("E07", "exact"))
pairs = load("E42", "pairs.json")["pairs"]
show("E42", "check", "agreeing pairs (share)", round(sum(all(f["verdict"] == "same" for k, f in p["fields"].items()
     if k in ("tempo", "metre", "key", "length_bars", "section_count")) for p in pairs) / len(pairs), 6),
     reported("E42", "estimate"))
show("E41", "check", "held metric-relation pairs", sum(p["state"] == "held" for p in load("E41", "pairs.json")),
     reported("E41", "held"))
show("E49", "check", "cases in the grammar and byte arms", sum(c["cases"] for c in load("E49", "calls.json") if c["arm"] in ("grammar", "bytes")),
     reported("E49", "n_units"))

# RP-031 adherence, from the stored score files: mean over 5 seeds of met / scored attributes; a cell without songs is 0
base = OUT / "rc1/round-level"
xc13, tables = base / "xc13", base / "xc13-tables-20261212T151907"


def adherence(arm, brief):
    plan = "1"
    if arm == "D":  # the plan ranked first by the stored ranking
        ranking = xc13 / f"rank-d-20261212T143451/stdout/{brief}.txt"
        if not ranking.exists():
            return None
        first = min(json.loads(ranking.read_text(encoding="utf-8"))["result"]["ranking"]["order"], key=lambda r: r["rank"])
        plan = str(int(first["id"].split("-")[1]))
    shares = []
    for f in sorted((xc13 / "score-e63-20261212T144025" / arm / "stdout").glob(f"{brief}_s{plan}-e?.txt")):
        met = [a["met"] for a in json.loads(f.read_text(encoding="utf-8"))["result"]["attributes"] if a["met"] is not None]
        shares.append(sum(met) / len(met))
    return statistics.fmean(shares) if len(shares) == 5 else None


cells = {arm: [adherence(arm, f"P{i:03d}") for i in range(1, 31)] for arm in "ABCD"}
for arm in "ABCD":
    print(f"RP-031\tadherence\tarm {arm}: {sum(x is not None for x in cells[arm])} of 30 cells with songs, median with "
          f"failed cells at 0 {statistics.median(x or 0 for x in cells[arm]):.3f}")
for arm in "ABD":
    stored = json.loads((tables / f"stats/paired-C-{arm}-itt.json").read_text(encoding="utf-8"))["result"]
    d = [(c or 0) - (x or 0) for c, x in zip(cells["C"], cells[arm])]
    p, plus, minus, n = wilcoxon_greater([x for x in d if abs(x) > 1e-12])
    show("RP-031", f"C vs {arm}", f"Hodges-Lehmann shift ({n} of 30 briefs non-zero, W+ {plus})", hodges_lehmann(d), stored["hl"]["estimate"])
    show("RP-031", f"C vs {arm}", "raw p, one-sided", p, stored["p_greater"])

# paid lines: sum the stored request logs
total = 0
for stage in ("stage1", "stage2"):
    usd = sum(json.loads(x).get("charged_usd", 0) for f in (OUT / "rp031" / stage).glob("*/wire.jsonl")
              for x in f.read_text(encoding="utf-8").splitlines() if x.strip())
    total += usd
    print(f"RP-031\tcost\t{stage} wire logs sum to {usd:.6f} USD")
print(f"RP-031\tcost\ttotal {total:.6f} USD (closing record: 71.075888)")
