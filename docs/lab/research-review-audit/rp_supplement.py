"""RP-193: descriptive adherence of the supplement blocks R-1 to R-6. Standard library only; no test, nothing joined with RP-031.

  python -I rp_supplement.py XC13_FOLDER MIDIGENESIS_OUT RP031_TABLES_FOLDER

Definitions: rp-paid-items.md section 2.1. Every file read is first checked against its stored hash list.
Prints the tables of section 2.2 and one value per cell.
"""
import csv
import hashlib
import json
import sys
from decimal import ROUND_HALF_UP, Decimal
from fractions import Fraction
from pathlib import Path
from statistics import median, stdev

SCORES = "score-e63-20261212T144025"
CONFIDENCE = "key-confidence-20261212T145855/key-confidence.csv"
BRIEFS = [f"P{i:03d}" for i in range(1, 31)]
BLOCKS = {"R2-A-low": BRIEFS, "R2-A-high": BRIEFS, "R3-C3": BRIEFS, "R4-Clow": BRIEFS, "R4-Chigh": BRIEFS,
          "R5-D2": BRIEFS, "R6-C4": BRIEFS[:15]}
PLANS = {"R2-A-low": 6, "R2-A-high": 17, "R3-C3": 29, "R4-Clow": 19, "R4-Chigh": 30, "R5-D2": 20, "R6-C4": 14}  # xc13-tables.md


def hash_list(path):
    lines = [line.split(None, 1) for line in path.read_text(encoding="utf-8").splitlines() if line.strip()]
    return {name.strip().lstrip("*").replace("\\", "/").removeprefix("./"): digest.lower() for digest, name in lines}


def read_checked(folder, name, hashes):
    data = (folder / name).read_bytes()
    if hashes.get(name) != hashlib.sha256(data).hexdigest():
        sys.exit(f"STOP: {name} is not listed or has changed")
    return data.decode("utf-8")


def first_ranked(folder, hashes):
    """{brief: plan seed ranked first} from R-5's own stored ranking; a tie must have gone to the lowest seed."""
    chosen = {}
    for brief in BRIEFS:
        if f"{brief}/rank.json" not in hashes:
            continue
        text = read_checked(folder, f"{brief}/rank.json", hashes)
        result = json.loads(text).get("result")  # a brief without a valid plan holds only an error
        if not result or not result["ranking"]["order"]:
            continue
        seeds = {m["id"]: m["seed"] for m in result["pool"]["members"]}
        order = sorted((row["rank"], seeds[row["id"]], row["score"]) for row in result["ranking"]["order"])
        if order[0][0] != 0 or order[0][1] != min(seed for _, seed, score in order if score == order[0][2]):
            sys.exit(f"STOP: {brief}: no rank 0, or a tie that did not go to the lowest seed")
        chosen[brief] = order[0][1]
    return chosen


def song_value(text, brief):
    result = json.loads(text)["result"]
    met = [a["met"] for a in result["attributes"] if a["met"] is not None]
    if result["prompt_id"] != brief or result["rule"] != "e63" or not met or abs(result["share"] - sum(met) / len(met)) > 1e-12:
        sys.exit(f"STOP: {brief}: wrong brief, wrong rule or inconsistent share")
    return Fraction(sum(met), len(met))


def block_values(folder, hashes, block, chosen):
    """{brief: mean over five engine seeds, or None for a failed cell}"""
    values = {}
    for brief in BLOCKS[block]:
        plan = chosen.get(brief) if block == "R5-D2" else 1
        names = [f"{SCORES}/{block}/stdout/{brief}_s{plan}-e{seed}.txt" for seed in range(1, 6)]
        songs = [song_value(read_checked(folder, n, hashes), brief) for n in names if n in hashes]
        if 0 < len(songs) < 5:
            print(f"{block} {brief}: songs at {len(songs)} of 5 seeds, failed cell")
        values[brief] = sum(songs) / 5 if len(songs) == 5 else None
    if sum(v is not None for v in values.values()) != PLANS[block]:
        sys.exit(f"STOP: {block}: not {PLANS[block]} cells with a value")
    return values


def rp031_values(folder):
    """RP-031's cells from values.csv of the checked XC-13 run: {arm: {brief: value or None}}"""
    values = {}
    for r in csv.DictReader(read_checked(folder, "values.csv", hash_list(folder / "TABLES-FILES.sha256")).splitlines()):
        values.setdefault(r["arm"], {})[r["brief"]] = Fraction(r["e63_exact"]) if r["e63_exact"] else None
    return values


def show(x):
    exact = Decimal(x.numerator) / Decimal(x.denominator) if isinstance(x, Fraction) else Decimal(str(round(float(x), 12)))
    return str(exact.quantize(Decimal("0.001"), ROUND_HALF_UP))


def row(name, values):
    every, real = [v or Fraction(0) for v in values.values()], [v for v in values.values() if v is not None]
    part = f"{show(median(real))} | {show(min(real))} to {show(max(real))}" if real else "none | none"
    ones = sum(v == 1 for v in real)
    return f"| {name} | {len(every)} | {len(real)} | {show(median(every))} | {show(min(every))} to {show(max(every))} | {part} | {ones} |"


def spread(name, samples, briefs):
    """Per brief the range and SD over the samples (failed = 0), then the medians over briefs. A brief lacking a sample uses the rest."""
    ranges, sds = [], []
    for b in briefs:
        got = [s[b] or Fraction(0) for s in samples if b in s]
        ranges.append(max(got) - min(got))
        sds.append(stdev([float(v) for v in got]))
    plan_differs = sum(len({s[b] is None for s in samples if b in s}) > 1 for b in briefs)
    return (f"| {name} | {len(samples)} | {len(briefs)} | {show(median(ranges))} | {show(min(ranges))} to {show(max(ranges))} | "
            f"{show(median(sds))} | {sum(r == 0 for r in ranges)} | {plan_differs} |")


def main(xc13, out, tables):
    hashes = hash_list(xc13 / "XC13-FILES.sha256")
    chosen = first_ranked(out / "rc1-supp/R5-D2-rank", hash_list(xc13 / "D1-20261210.sha256"))
    new = {block: block_values(xc13, hashes, block, chosen) for block in BLOCKS}
    old = rp031_values(tables)
    r1 = [{b: None for b in BRIEFS if (b, s) != ("P022", 2)} for s in (2, 3, 4)]  # no arm B cell has a plan
    first15 = lambda values: {b: values[b] for b in BRIEFS[:15]}

    print("\n| Block | cells | with a value | median, all cells | range | median, cells with a value | range | cells at 1 |")
    print("|---|---|---|---|---|---|---|---|")
    print(row("R-1, arm B samples 2 to 4", {(b, s): None for s, sample in enumerate(r1) for b in sample}))
    print(row("R-2, arm A low effort", new["R2-A-low"]))
    print(row("R-2, arm A high effort", new["R2-A-high"]))
    print(row("R-3, arm C sample 3", new["R3-C3"]))
    print(row("R-4, arm C low effort", new["R4-Clow"]))
    print(row("R-4, arm C high effort", new["R4-Chigh"]))
    print(row("R-5, arm D second draw, plan ranked first", new["R5-D2"]))
    print(row("R-6, arm C sample 4, P001 to P015", new["R6-C4"]))
    print("\nRP-031's medium-effort samples")
    for arm in ("A", "A2", "A3", "A4", "C", "C2"):
        print(row(arm, old[arm]))
    print("\nP001 to P015 only")
    for name, values in (("C", old["C"]), ("C2", old["C2"]), ("R-3", new["R3-C3"]), ("R-6", new["R6-C4"])):
        print(row(name, first15(values)))

    print("\n| Arm | samples | briefs | range, median | range, smallest to largest | SD, median | briefs with range 0 | plan in some samples only |")
    print("|---|---|---|---|---|---|---|---|")
    c = [old["C"], old["C2"], new["R3-C3"]]
    print(spread("B: sample 1 and R-1", [old["B"], *r1], BRIEFS))
    print(spread("C: samples 1 and 2 and R-3", c, BRIEFS))
    print(spread("C, P001 to P015: the same and R-6", [*c, new["R6-C4"]], BRIEFS[:15]))
    print(spread("D: first draw and R-5", [old["D"], new["R5-D2"]], BRIEFS))

    flat = {}
    for r in csv.DictReader(read_checked(xc13, CONFIDENCE, hashes).splitlines()):
        flat.setdefault(r["group"], []).append(float(r["realised_key_confidence"]) == 0)
    print("\nsongs with key confidence 0:", {g: f"{sum(flat[g])} of {len(flat[g])}" for g in BLOCKS if g in flat} or "not in this file")

    print("\n| Brief | " + " | ".join(BLOCKS) + " |\n|---|" + "---|" * len(BLOCKS))
    for b in BRIEFS:
        cells = ["" if b not in v else "0" if v[b] is None else show(v[b]) for v in new.values()]
        print(f"| {b} | " + " | ".join(cells) + " |")


if __name__ == "__main__":
    main(*map(Path, sys.argv[1:4]))
