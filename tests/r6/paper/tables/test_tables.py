"""MG-821 (R6-082) Results v2 tables: `evidence.py tables` on planted roots (fixtures/scenario.json, never of record).

  test_tables.py render|deterministic|all_outcomes   ->  governance.r6_tables_<case>

The re-parser below reads every fragment back (markers, content sha256, cells split on unescaped pipes) and compares
each cell with an independent rendering of the planted result value (Decimal half-even, written here, not imported).
"""
import ast
import decimal
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "claims"))
import claims_common as C  # noqa: E402

SCEN = json.loads((HERE / "fixtures" / "scenario.json").read_text(encoding="utf-8"))
GOLDEN = HERE / "golden" / "results-summary.md"
SPECS = "docs/lab/engineering/rounds/round6/evidence-release/table-specs"
LABEL = "re-analysis of units X8 already examined"
OPEN = re.compile(r"^<!-- r6:table (\S+) sha256=([0-9a-f]{64}) lineage=(\S+) -->$")
NUM = re.compile(r"^- (E-\d\d)/(\w+): <!-- r6:num \1/\2 -->(.*)$")
ENTRIES = {e["n"]: e for e in SCEN["entries"]}


def plant(tmp: Path, name="root", mutate=None) -> Path:
    specs = [(e["n"], e["weight"], e["family"], [e["family"]] if e["family"] != "none" else [],
              C.RULE if e["family"] != "none" else None) for e in SCEN["entries"]]
    results = {e["n"]: (e["outcome"], None, {k: e[k] for k in ("primary", "reason") if k in e} or {"primary": {}})
               for e in SCEN["entries"] if "outcome" in e}
    root = C.plant(C.fresh(tmp, name), specs, results)
    folder = root / SPECS
    folder.mkdir(parents=True, exist_ok=True)
    for sid, s in SCEN["specs"].items():
        doc = {"schema": "midigenesis.r6.table_spec.v1", "id": sid, "title": s["title"], "entries": s["entries"],
               "columns": [dict(heading=c[0], field=c[1], **({"places": c[2]} if len(c) > 2 else {}))
                           for c in s["columns"]], "numbers": s["numbers"]}
        if mutate:
            mutate(sid, doc)
        (folder / f"{sid}.json").write_text(json.dumps(doc, indent=2), encoding="utf-8")
    paper = root / "docs/lab/paper"
    paper.mkdir(parents=True, exist_ok=True)
    (paper / "paper.md").write_text("# Paper\n\nPlanted manuscript, never written by tables.\n", encoding="utf-8")
    return root


def run(*args):
    r = subprocess.run([sys.executable, "-I", str(C.EVIDENCE), *map(str, args)], capture_output=True, text=True,
                       timeout=120)
    try:
        r.doc = json.loads(r.stdout) if r.stdout.strip() else None
    except ValueError:
        r.doc = None
    return r


def render(root: Path, out: Path, ft_dir: Path):
    h = run("claims", "holm", "--root", root, "--out", ft_dir)
    if h.returncode:
        raise AssertionError(f"claims holm failed: {h.stderr}")
    return run("tables", "--root", root, "--out", out, "--family-table", ft_dir / "family-table.json")


def ref_value(v, field, places):
    """Independent reference of the declared rounding."""
    if v is None:
        return "-"
    if field == "interval":
        return "[" + ", ".join(ref_value(x, "estimate", places) for x in v) + "]"
    if places is None:
        return " ".join(str(v).split()).replace("|", "\\|")
    if field in ("p_raw", "adjusted_p") and v < 0.001:
        return "< 0.001"
    return str(decimal.Decimal(str(v)).quantize(decimal.Decimal("1e-%d" % places), rounding=decimal.ROUND_HALF_EVEN))


def parse_fragment(text: str):
    """(id, lineage, rows as lists of cells, defects) of one fragment file."""
    lines = text.split("\n")
    m = OPEN.match(lines[0]) if lines else None
    if not m:
        return None, None, [], ["no opening marker"]
    tid, digest, lineage = m.groups()
    defects = []
    try:
        end = lines.index(f"<!-- /r6:table {tid} -->")
    except ValueError:
        return tid, lineage, [], ["no closing marker"]
    content = "\n".join(lines[1:end]) + "\n"
    if hashlib.sha256(content.encode("utf-8")).hexdigest() != digest:
        defects.append(f"{tid}: marker sha256 is not the content sha256")
    table = [ln for ln in lines[1:end] if ln.startswith("|")]
    rows = [[c.strip() for c in re.split(r"(?<!\\)\|", ln)[1:-1]] for ln in table[2:]]
    return tid, lineage, [table[0]] + rows if table else [], defects


def expected_rows(spec_id: str, family: dict) -> list:
    """The rows the spec must render, from the scenario and the family table (adjusted p)."""
    s = SCEN["specs"][spec_id]
    ids = [f"E{n:02d}" for n in sorted(ENTRIES)] if s["entries"] == "all" else s["entries"]
    out = []
    for eid in ids:
        e = ENTRIES[int(eid[1:])]
        pr = e.get("primary") or {}
        sampling = e["weight"] in ("contrast", "reanalysis")
        val = {"id": eid, "title": f"Planted entry {e['n']}", "weight": e["weight"],
               "family": None if e["family"] == "none" else e["family"], "outcome": e.get("outcome", "not_run"),
               "n": pr.get("n_units"), "estimate": pr.get("estimate"),
               "interval": pr.get("interval") if sampling else None, "mde": pr.get("mde"), "p_raw": pr.get("p_raw"),
               "adjusted_p": family.get(eid), "reason": e.get("reason", None if "outcome" in e else "not_run"),
               "label": LABEL if e["weight"] == "reanalysis" else None}
        out.append([ref_value(val[c[1]], c[1], c[2] if len(c) > 2 else None) for c in s["columns"]])
    return out


def adjusted(ft_dir: Path) -> dict:
    ft = json.loads((ft_dir / "family-table.json").read_text(encoding="utf-8"))
    return {m["id"]: m["adjusted_p"] for f in ft["families"] for m in f["members"]}


def check_fragments(out: Path, family: dict) -> list:
    """Every defect of the rendered tables against the planted results (the check the paper relies on)."""
    defects = []
    for sid in SCEN["specs"]:
        p = out / f"{sid}.md"
        if not p.is_file():
            defects.append(f"{sid}: fragment missing")
            continue
        tid, lineage, rows, bad = parse_fragment(p.read_text(encoding="utf-8"))
        defects += bad
        if tid != sid or lineage != f"r6:table/{sid}":
            defects.append(f"{sid}: marker id {tid} lineage {lineage}")
        want = expected_rows(sid, family)
        got = rows[1:]
        if len(got) != len(want):
            defects.append(f"{sid}: {len(got)} rows, want {len(want)}")
        for g, w in zip(got, want):
            if g != w:
                defects.append(f"{sid}: row {g} != {w}")
    return defects


def expected_numbers(family: dict) -> list:
    found = {}
    for sid, s in SCEN["specs"].items():
        heads = [c[1] for c in s["columns"]]
        for eid, row in zip(([f"E{n:02d}" for n in sorted(ENTRIES)] if s["entries"] == "all" else s["entries"]),
                            expected_rows(sid, family)):
            if ENTRIES[int(eid[1:])].get("outcome") not in ("support", "null", "contrary"):
                continue
            for f in s["numbers"]:
                found[(f"E-{eid[1:]}", f)] = row[heads.index(f)]
    return [f"- {d}/{f}: <!-- r6:num {d}/{f} -->{v}" for (d, f), v in sorted(found.items())]


class Checks:
    def __init__(self, name):
        self.name, self.fails, self.n = name, [], 0

    def expect(self, cond, what):
        self.n += 1
        if not cond:
            self.fails.append(what)

    def done(self):
        for f in self.fails:
            print(f"FAIL {f}")
        if self.fails:
            print(f"r6_tables_{self.name}: {len(self.fails)} failure(s)")
            return 1
        print(f"r6_tables_{self.name}: OK ({self.n} checks)")
        return 0


def tree(folder: Path) -> dict:
    return {p.relative_to(folder).as_posix(): p.read_bytes() for p in sorted(folder.rglob("*")) if p.is_file()} \
        if folder.is_dir() else {}


def case_render(ck: Checks, tmp: Path):
    root = plant(tmp)
    paper_before = tree(root / "docs/lab/paper")
    results_before = C.result_hashes(root)
    out, ft = tmp / "out", tmp / "ft"
    r = render(root, out, ft)
    ck.expect(r.returncode == 0 and r.doc == {"numbers": len(expected_numbers(adjusted(ft))),
                                               "outcome": "tables_written", "tables": 2}, f"tables: {r.stdout}{r.stderr}")
    fam = adjusted(ft)
    ref = C.ref_holm([0.004, 0.4])
    ck.expect(abs(fam["E01"] - ref[0]) < 1e-12 and abs(fam["E02"] - ref[1]) < 1e-12, f"family table {fam}")
    for d in check_fragments(out, fam):
        ck.expect(False, d)
    summary = parse_fragment((out / "results-summary.md").read_text(encoding="utf-8"))[2]
    head = summary[0]
    rows = {row[0]: row for row in summary[1:]}
    col = {h: i for i, h in enumerate(c.strip() for c in head.strip("|").split("|"))}
    lit = [("E01", "Estimate", "0.123"), ("E01", "Interval", "[0.012, 0.234]"), ("E02", "Estimate", "0.002"),
           ("E01", "Holm p", "0.008"), ("E02", "Holm p", "0.400"), ("E03", "p", "< 0.001"), ("E03", "Holm p", "< 0.001"),
           ("E04", "Holm p", "-"), ("E04", "Interval", "-"), ("E04", "Estimate", "17.000"), ("E01", "n", "40"),
           ("E05", "Reason", "no paired units \\| see log"), ("E07", "Label", LABEL), ("E06", "Outcome", "not_run")]
    for eid, h, want in lit:
        got = rows.get(eid, [None] * len(col))[col[h]]
        ck.expect(got == want, f"{eid} {h}: {got!r}, want {want!r}")
    nums = [ln for ln in (out / "numbers.md").read_text(encoding="utf-8").split("\n") if ln.startswith("- ")]
    ck.expect(nums == expected_numbers(fam), f"numbers.md {nums}")
    ck.expect(all(NUM.match(ln) for ln in nums), "numbers.md line format")
    ck.expect(len(nums) == len({ln.split(":")[0] for ln in nums}), "a number appears twice")
    ck.expect(sorted(p.name for p in out.iterdir()) == ["numbers.md", "results-summary.md", "topic.md"],
              f"outputs {sorted(p.name for p in out.iterdir())}")
    ck.expect(tree(root / "docs/lab/paper") == paper_before, "docs/lab/paper/ changed")
    ck.expect(C.result_hashes(root) == results_before, "result files changed")
    bad = run("tables", "--root", root, "--out", root / "docs/lab/paper/tables", "--family-table", ft / "family-table.json")
    ck.expect(bad.returncode == 2 and tree(root / "docs/lab/paper") == paper_before, f"out under docs/lab/paper: {bad.returncode}")

    def refused(label, code, root_, ft_file):
        o = tmp / f"out-{label}"
        x = run("tables", "--root", root_, "--out", o, "--family-table", ft_file)
        ck.expect(x.returncode == code and not o.exists(), f"{label}: exit {x.returncode} (want {code}), "
                                                           f"wrote {o.exists()}: {x.stderr}")

    refused("no-family-table", 3, root, ft / "missing.json")
    for label, mut in (("unknown-entry", lambda sid, d: d.update(entries=["E99"]) if sid == "topic" else None),
                       ("unknown-field", lambda sid, d: d["columns"].append({"heading": "X", "field": "colour"})),
                       ("schema", lambda sid, d: d.update(schema="midigenesis.r6.table_spec.v0")),
                       ("no-places", lambda sid, d: d["columns"][2].pop("places", None) if sid == "topic" else None)):
        refused(label, 5, plant(tmp, f"root-{label}", mut), ft / "family-table.json")
    drift = plant(tmp, "root-registry")
    man = drift / C.RESULTS / "E-01" / "manifest.json"
    man.write_text(json.dumps({"outcome": "null"}), encoding="utf-8")
    refused("registry-problem", 5, drift, ft / "family-table.json")
    stale = plant(tmp, "root-stale")
    res = stale / C.RESULTS / "E-02" / "result.json"
    doc = json.loads(res.read_text(encoding="utf-8"))
    doc["primary"]["p_raw"] = 0.3
    res.write_text(json.dumps(doc), encoding="utf-8")
    refused("stale-family-table", 5, stale, ft / "family-table.json")
    nospecs = plant(tmp, "root-nospecs")
    shutil.rmtree(nospecs / SPECS)
    refused("no-spec-folder", 3, nospecs, ft / "family-table.json")
    tree_ = ast.parse(C.EVIDENCE.read_text(encoding="utf-8"))
    mods = {a.name.split(".")[0] for n in ast.walk(tree_) if isinstance(n, ast.Import) for a in n.names}
    mods |= {n.module.split(".")[0] for n in ast.walk(tree_) if isinstance(n, ast.ImportFrom) and n.module}
    net = mods & {"socket", "ssl", "urllib", "http", "requests", "ftplib", "smtplib", "asyncio"}
    ck.expect(not net, f"evidence.py imports network modules {sorted(net)}")
    real_ft = tmp / "real-ft"
    real = render(C.REPO, tmp / "real-out", real_ft)
    ck.expect(real.returncode == 0 and (real.doc or {}).get("tables") == 4,
              f"the committed table specs on the repository: {real.stderr or real.stdout}")


def case_deterministic(ck: Checks, tmp: Path):
    root = plant(tmp)
    ft = tmp / "ft"
    a = render(root, tmp / "out-a", ft)
    b = run("tables", "--root", root, "--out", tmp / "out-a", "--family-table", ft / "family-table.json")
    first = tree(tmp / "out-a")
    c = run("tables", "--root", root, "--out", tmp / "out-b", "--family-table", ft / "family-table.json")
    ck.expect(a.returncode == b.returncode == c.returncode == 0, f"exits {a.returncode} {b.returncode} {c.returncode}")
    ck.expect(a.stdout == b.stdout == c.stdout, "stdout differs between renders")
    ck.expect(first and first == tree(tmp / "out-b"), "two renders differ")
    copy = plant(tmp, "root-copy")
    d = render(copy, tmp / "out-c", tmp / "ft-c")
    ck.expect(d.returncode == 0 and tree(tmp / "out-c") == first, "a render on another root differs (path leaked)")
    for name, data in first.items():
        text = data.decode("utf-8")
        ck.expect("\r" not in text, f"{name}: CR in output")
        ck.expect(str(tmp) not in text and str(root) not in text and tmp.as_posix() not in text, f"{name}: path in output")
        ck.expect(not re.search(r"\d{4}-\d\d-\d\dT\d\d:", text), f"{name}: timestamp in output")
        if name != "numbers.md":
            ck.expect(not parse_fragment(text)[3], f"{name}: marker sha256")


def case_all_outcomes(ck: Checks, tmp: Path):
    root = plant(tmp)
    out, ft = tmp / "out", tmp / "ft"
    r = render(root, out, ft)
    ck.expect(r.returncode == 0, f"tables: {r.stderr}")
    fam = adjusted(ft)
    text = (out / "results-summary.md").read_text(encoding="utf-8")
    rows = parse_fragment(text)[2]
    width = len(SCEN["specs"]["results-summary"]["columns"])
    ck.expect([row[0] for row in rows[1:]] == [f"E{n:02d}" for n in sorted(ENTRIES)], "one row per registered entry")
    ck.expect(all(len(row) == width for row in rows[1:]), "rows differ in column count")
    outcomes = {row[0]: row[4] for row in rows[1:]}
    ck.expect(set(outcomes.values()) == {"support", "null", "contrary", "not_estimable", "not_run"},
              f"outcomes {outcomes}")
    reasons = {row[0]: row[11] for row in rows[1:]}
    ck.expect(reasons["E05"] == "no paired units \\| see log" and reasons["E06"] == "not_run"
              and reasons["E08"] == "freeze_mismatch", f"reasons {reasons}")
    labels = {row[0]: row[12] for row in rows[1:]}
    ck.expect(labels == {k: (LABEL if k == "E07" else "-") for k in labels}, f"labels {labels}")
    intervals = {row[0]: row[7] for row in rows[1:]}
    ck.expect(all(intervals[k] == "-" for k in ("E04", "E05", "E06")) and intervals["E07"] == "[0.375, 0.625]",
              f"intervals {intervals}")
    ck.expect(not check_fragments(out, fam), "clean render reported a defect")
    # the failures the check must catch: a missing row and a changed number
    lines = text.split("\n")
    dropped = "\n".join(ln for ln in lines if not ln.startswith("| E03 |"))
    (out / "results-summary.md").write_text(dropped, encoding="utf-8")
    ck.expect(any("rows" in d for d in check_fragments(out, fam)), "a missing row was not detected")
    changed = text.replace("| 0.123 |", "| 0.124 |", 1)
    ck.expect(changed != text, "planted number change did not apply")
    (out / "results-summary.md").write_text(changed, encoding="utf-8")
    ck.expect(check_fragments(out, fam), "a changed number was not detected")
    (out / "results-summary.md").write_text(text, encoding="utf-8")
    ck.expect(GOLDEN.is_file() and GOLDEN.read_bytes().replace(b"\r\n", b"\n") == text.encode("utf-8"),
              "results-summary differs from golden/results-summary.md")
    mock = root / C.RESULTS / "E-99"
    mock.mkdir()
    (mock / "result.json").write_text(json.dumps({"entry": "E99", "outcome": "support", "mock": True}), encoding="utf-8")
    (mock / "manifest.json").write_text(json.dumps({"outcome": "support"}), encoding="utf-8")
    x = run("tables", "--root", root, "--out", tmp / "out-mock", "--family-table", ft / "family-table.json")
    ck.expect(x.returncode == 5 and not (tmp / "out-mock").exists(), f"a mock pipeline result became a row: {x.returncode}")


CASES = {"render": case_render, "deterministic": case_deterministic, "all_outcomes": case_all_outcomes}


def main(argv):
    if len(argv) != 1 or argv[0] not in CASES:
        print(f"usage: test_tables.py {'|'.join(CASES)}")
        return 2
    ck = Checks(argv[0])
    with tempfile.TemporaryDirectory(prefix="r6-tables-") as tmp:
        try:
            CASES[argv[0]](ck, Path(tmp))
        except Exception as e:  # a crash is a failure, never an OK
            ck.expect(False, f"crash: {type(e).__name__}: {e}")
    return ck.done()


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
