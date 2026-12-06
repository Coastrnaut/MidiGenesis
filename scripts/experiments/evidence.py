"""Evidence bridge to the paper (MG-679, R6-058): the results registry.

Lists every preregistered experiment entry (docs/lab/round6/experiments-r6.md) with its evidence weight, claim family,
status and, once it has run, the values of its result files (docs/lab/engineering/rounds/round6/results/E-NN/
result.json and manifest.json, written by run_experiment.py). Null, contrary and not-estimable results are listed like
supporting ones: nothing is selected. Values are copied from the files, never recomputed; only raw p is listed (Holm
runs once, in R6-090). The paper table (registry.md) is rendered from the registry only. Only the research lead edits
the paper; this script writes only registry.json and registry.md.

    python -I scripts/experiments/evidence.py write       # write registry.json and registry.md
    python -I scripts/experiments/evidence.py check       # committed files equal a fresh build, no problems
    python -I scripts/experiments/evidence.py self-test   # synthetic results with every outcome and planted failures
    python -I scripts/experiments/evidence.py test        # self-test, then check (governance.r6_results_registry)
"""
import hashlib
import json
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import freeze  # noqa: E402

RESULTS = "docs/lab/engineering/rounds/round6/results"
SCHEMA = "mg.r6.results_registry/1"
STATUS = {None: "not_run", "not_run": "not_run", "not_estimable": "not_estimable",
          "support": "run", "null": "run", "contrary": "run"}


def sha256_file(path: Path):
    return hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None


def read_json(path: Path):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return None


def title_of(entry) -> str:
    for line in entry.text.split("\n")[1:]:
        if line.startswith("**") and line.endswith("**"):
            return line.strip("*")
    return ""


def build(root: Path) -> dict:
    """The registry: one row per entry in entry order, and the problems found in the result files."""
    entries, _ = freeze.load(root)
    results = root / RESULTS
    rows, problems = [], []
    for eid, e in entries.items():
        folder = results / f"E-{e.number}"
        res = read_json(folder / "result.json") if folder.is_dir() else None
        man = read_json(folder / "manifest.json") if folder.is_dir() else None
        if folder.is_dir():
            if res is None:
                problems.append(f"{eid}: result folder without a readable result.json")
            elif man is None:
                problems.append(f"{eid}: result.json without its manifest.json")
        res = res or {}
        outcome = res.get("outcome")
        if res:
            if res.get("entry") != eid or res.get("entry_sha256") != e.sha256:
                problems.append(f"{eid}: result.json names entry {res.get('entry')} with hash {res.get('entry_sha256')}, "
                                f"not the frozen entry")
            if res.get("weight") != e.weight or res.get("family") != e.family:
                problems.append(f"{eid}: result.json weight/family {res.get('weight')}/{res.get('family')} differ from "
                                f"the entry ({e.weight}/{e.family})")
            if outcome not in STATUS:
                problems.append(f"{eid}: unknown outcome {outcome!r}")
            if man is not None and man.get("outcome") != outcome:
                problems.append(f"{eid}: manifest outcome {man.get('outcome')} differs from result outcome {outcome}")
        primary = res.get("primary") or {}
        rows.append({
            "id": eid, "title": title_of(e), "weight": e.weight, "family": e.family,
            "claims": freeze._list(e.fields.get("Claims and reasons")), "moves": e.moves,
            "status": STATUS.get(outcome, "not_run"), "outcome": outcome,
            "estimate": primary.get("estimate"), "interval": primary.get("interval"),
            "p_raw": primary.get("p_raw"), "mde": primary.get("mde"), "reason": res.get("reason"),
            "of_record": res.get("of_record"),
            "result_sha256": sha256_file(folder / "result.json"), "manifest_sha256": sha256_file(folder / "manifest.json"),
        })
    known = {f"E-{e.number}" for e in entries.values()}
    if results.is_dir():
        for p in sorted(results.iterdir()):
            if p.is_dir() and p.name.startswith("E-") and p.name not in known:
                problems.append(f"{p.name}: result folder for an entry that is not in the experiments file")
    return {"schema": SCHEMA, "experiments": freeze.EXPERIMENTS, "entries": rows, "problems": problems}


def cell(v) -> str:
    if v is None:
        return "-"
    if isinstance(v, list):
        return ", ".join(cell(x) for x in v) if v else "-"
    return str(v).replace("|", "\\|")


def render_md(reg: dict) -> str:
    """The paper table: every entry, in entry order, values as recorded."""
    cols = ["id", "title", "weight", "family", "claims", "status", "outcome", "estimate", "interval", "p_raw", "mde", "reason"]
    lines = ["# Round 6 results registry", "",
             f"Rendered by `python -I scripts/experiments/evidence.py write` from the result files only "
             f"({len(reg['entries'])} entries of {reg['experiments']}; raw p only, Holm runs in R6-090). Do not edit.",
             "", "| " + " | ".join(cols) + " |", "|" + "---|" * len(cols)]
    lines += ["| " + " | ".join(cell(r[c]) for c in cols) + " |" for r in reg["entries"]]
    if reg["problems"]:
        lines += ["", "## Problems", ""] + [f"- {p}" for p in reg["problems"]]
    return "\n".join(lines) + "\n"


def dump(reg: dict) -> str:
    return json.dumps(reg, indent=2, sort_keys=True, ensure_ascii=False) + "\n"


def write(root: Path) -> int:
    reg = build(root)
    out = root / RESULTS
    out.mkdir(parents=True, exist_ok=True)
    (out / "registry.json").write_bytes(dump(reg).encode("utf-8"))
    (out / "registry.md").write_bytes(render_md(reg).encode("utf-8"))
    for p in reg["problems"]:
        print(f"problem: {p}")
    return 1 if reg["problems"] else 0


def check(root: Path) -> list:
    """Failures: problems in the files, entries missing from or changed in the committed registry, stale files."""
    fresh = build(root)
    out = root / RESULTS
    fails = list(fresh["problems"])
    entries, _ = freeze.load(root)
    if len(fresh["entries"]) != len(entries):
        fails.append(f"registry lists {len(fresh['entries'])} entries, the experiments file has {len(entries)}")
    committed = read_json(out / "registry.json")
    if committed is None:
        return fails + [f"{RESULTS}/registry.json is missing; run evidence.py write"]
    have = {r.get("id"): r for r in committed.get("entries", [])}
    for r in fresh["entries"]:
        c = have.get(r["id"])
        if c is None:
            fails.append(f"{r['id']}: missing from the committed registry (status {r['status']}, outcome {r['outcome']})")
        elif c.get("outcome") != r["outcome"]:
            fails.append(f"{r['id']}: committed outcome {c.get('outcome')} differs from the result file ({r['outcome']})")
    if not fails:
        if (out / "registry.json").read_bytes() != dump(fresh).encode("utf-8"):
            fails.append(f"{RESULTS}/registry.json differs from a fresh build; run evidence.py write")
        md = out / "registry.md"
        if not md.is_file() or md.read_bytes() != render_md(fresh).encode("utf-8"):
            fails.append(f"{RESULTS}/registry.md differs from a fresh build; run evidence.py write")
    return fails


# ---- self-test on a synthetic root ----

def _entry(n: int, weight: str, family: str) -> str:
    return "\n".join([f"## E{n:02d}", "", f"**Synthetic entry {n}**", "",
                      f"- **Claims and reasons**: C20-R{n}", f"- **Evidence weight**: {weight}",
                      f"- **Claim family (Holm)**: {family}", f"- **Claim reasons it may move**: C20-R{n}"])


def _result(root: Path, entry, outcome: str, **extra):
    folder = root / RESULTS / f"E-{entry.number}"
    folder.mkdir(parents=True, exist_ok=True)
    res = {"entry": entry.id, "entry_sha256": entry.sha256, "weight": entry.weight, "family": entry.family,
           "outcome": outcome, **extra}
    (folder / "result.json").write_text(json.dumps(res), encoding="utf-8")
    (folder / "manifest.json").write_text(json.dumps({"outcome": outcome}), encoding="utf-8")
    return folder


def self_test() -> list:
    fails = []

    def expect(cond, what):
        if not cond:
            fails.append(what)

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        exp = root / freeze.EXPERIMENTS
        exp.parent.mkdir(parents=True)
        specs = [(1, "contrast", "F1"), (2, "contrast", "F1"), (3, "contrast", "F2"), (4, "census", "none"),
                 (5, "check", "none"), (6, "by_construction", "none")]
        exp.write_text("# Experiments\n\n" + "\n\n".join(_entry(*s) for s in specs) + "\n", encoding="utf-8")
        entries, _ = freeze.load(root)
        e = list(entries.values())
        primary = {"estimate": 0.25, "interval": [0.1, 0.4], "p_raw": 0.012, "mde": 0.2}
        _result(root, e[0], "support", primary=primary)
        _result(root, e[1], "null", primary=dict(primary, estimate=0.01, p_raw=0.61))
        _result(root, e[2], "contrary", primary=dict(primary, estimate=-0.3, p_raw=0.004))
        _result(root, e[3], "not_estimable", reason="no paired units", coverage=[{"arm": "a", "n": 0}])
        _result(root, e[4], "not_run", reason="freeze_mismatch")
        # e[5]: no result folder
        reg = build(root)
        rows = {r["id"]: r for r in reg["entries"]}
        expect(reg["problems"] == [], f"clean synthetic set has problems: {reg['problems']}")
        expect([r["id"] for r in reg["entries"]] == [x.id for x in e], "every entry once, in entry order")
        expect([rows[x.id]["status"] for x in e] == ["run", "run", "run", "not_estimable", "not_run", "not_run"],
               "status per outcome")
        expect([rows[x.id]["outcome"] for x in e] == ["support", "null", "contrary", "not_estimable", "not_run", None],
               "outcome per result file")
        expect(rows["E01"]["estimate"] == 0.25 and rows["E01"]["interval"] == [0.1, 0.4] and rows["E01"]["p_raw"] == 0.012
               and rows["E01"]["mde"] == 0.2, "primary values copied")
        expect(rows["E03"]["estimate"] == -0.3, "contrary listed with its estimate")
        expect(rows["E04"]["estimate"] is None and rows["E04"]["reason"] == "no paired units", "not estimable: reason, no effect")
        expect(rows["E01"]["result_sha256"] == sha256_file(root / RESULTS / "E-01" / "result.json"), "result hash")
        expect(rows["E06"]["result_sha256"] is None and rows["E06"]["weight"] == "by_construction", "no folder: not run")
        expect(rows["E01"]["family"] == "F1" and rows["E04"]["family"] is None, "families")
        md = render_md(reg)
        expect(all(f"| {x.id} |" in md for x in e) and "contrary" in md and "null" in md, "table lists every entry")
        expect(write(root) == 0 and check(root) == [], "written registry checks clean")
        reg_path = root / RESULTS / "registry.json"
        good = reg_path.read_bytes()

        def planted(mutate, needle, what):
            doc = json.loads(good)
            mutate(doc)
            reg_path.write_text(json.dumps(doc), encoding="utf-8")
            out = check(root)
            expect(any(needle in f for f in out), f"{what}: check output {out}")
            reg_path.write_bytes(good)

        planted(lambda d: d["entries"].pop(0), "E01: missing from the committed registry", "removed row")
        planted(lambda d: d["entries"][1].update(outcome="support"), "E02: committed outcome support differs", "changed outcome")
        # A result changes after the registry was written: stale.
        _result(root, e[1], "support", primary=primary)
        expect(any("E02: committed outcome null differs" in f for f in check(root)), "result changed after write")
        _result(root, e[1], "null", primary=dict(primary, estimate=0.01, p_raw=0.61))
        expect(check(root) == [], "restored set checks clean")
        # Problems in the result files.
        folder = _result(root, e[0], "support", primary=primary)
        res = json.loads((folder / "result.json").read_text(encoding="utf-8"))
        (folder / "result.json").write_text(json.dumps(dict(res, entry_sha256="0" * 64)), encoding="utf-8")
        expect(any("E01: result.json names entry" in p for p in build(root)["problems"]), "wrong entry hash")
        (folder / "result.json").write_text(json.dumps(dict(res, weight="census")), encoding="utf-8")
        expect(any("E01: result.json weight/family" in p for p in build(root)["problems"]), "wrong weight")
        (folder / "result.json").write_text(json.dumps(res), encoding="utf-8")
        (folder / "manifest.json").write_text(json.dumps({"outcome": "null"}), encoding="utf-8")
        expect(any("E01: manifest outcome null differs" in p for p in build(root)["problems"]), "manifest outcome")
        (folder / "manifest.json").unlink()
        expect(any("E01: result.json without its manifest.json" in p for p in build(root)["problems"]), "missing manifest")
        _result(root, e[0], "support", primary=primary)
        (root / RESULTS / "E-99").mkdir()
        expect(any("E-99: result folder for an entry" in p for p in check(root)), "unknown entry folder")
    return fails


def main(argv) -> int:
    root = Path(__file__).resolve().parents[2]
    cmd = argv[1] if len(argv) > 1 else ""
    if cmd == "write":
        return write(root)
    if cmd in ("check", "self-test", "test"):
        fails = []
        if cmd in ("self-test", "test"):
            fails += [f"self-test: {f}" for f in self_test()]
        if cmd in ("check", "test"):
            fails += check(root)
        for f in fails:
            print(f"FAIL {f}")
        if fails:
            return 1
        print({"check": "evidence check: OK", "self-test": "evidence self-test: OK",
               "test": "r6_results_registry: OK"}[cmd])
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
