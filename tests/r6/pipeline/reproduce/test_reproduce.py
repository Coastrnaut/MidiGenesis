"""MG-823 (R6-243) `evidence.py reproduce` on a planted pipeline root (never of record).

  test_reproduce.py rebuilds|planted_difference|timing_tolerated|wrong_build --midigenesis EXE --studio-core EXE
                    [--evidence EXE]

MG-954: with --evidence the case runs twice, once with `evidence.py reproduce` and once with `mg_evidence reproduce`
(each on its own planted root), and the OK line is printed only when both passes held.

The planted root holds entries E81 and E82 (MG-786 fixtures), the slot binaries under bin/release recorded as the
planted evidence build, the results of one clean run committed as results of record, a planted inventory and table spec,
and the claim table and tables rendered from those results; everything is committed in the planted root's own git.
"""
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "orchestrator"))
import pipeline_plant as PP  # noqa: E402

RESULTS = "docs/lab/engineering/rounds/round6/results"
RELEASE = "docs/lab/engineering/rounds/round6/evidence-release"
INVENTORY = "# Inventory\n\n### C01 - Planted claim\n\n| Reason | (a) | (b) | (c) | (d) | (e) Type | (f) |\n" \
            "|---|---|---|---|---|---|---|\n| R1 | says | does | gap | open | both | - |\n"
SPEC = {"schema": "midigenesis.r6.table_spec.v1", "id": "results-summary", "title": "Planted summary", "entries": "all",
        "columns": [{"heading": "Entry", "field": "id"}, {"heading": "Outcome", "field": "outcome"},
                    {"heading": "n", "field": "n"}, {"heading": "Estimate", "field": "estimate", "places": 3}],
        "numbers": ["estimate"]}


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
            print(f"r6_reproduce_{self.name}: {len(self.fails)} failure(s)")
            return 1
        print(f"r6_reproduce_{self.name}: OK ({self.n} checks)")
        return 0


def committed_root(p, ck, with_claims=True):
    """Run once, commit the results and the renders as of record in the planted root."""
    run = p.tmp / "clean" / "run"
    r = p.run("run-all", "--bin-root", str(p.pl.bin_root), "--out", str(run))
    ck.expect(r.returncode == 0 and (r.doc or {}).get("outcome") == "complete", f"clean run: {r.stdout[-300:]}{r.stderr[-300:]}")
    for d in sorted(run.glob("E-*")):
        dst = p.root / RESULTS / d.name
        dst.mkdir(parents=True, exist_ok=True)
        for name in ("result.json", "manifest.json", "result.md"):
            shutil.copyfile(d / name, dst / name)
    specs = p.root / RELEASE / "table-specs"
    specs.mkdir(parents=True, exist_ok=True)
    (specs / "results-summary.json").write_text(json.dumps(SPEC, indent=2), encoding="utf-8")
    if with_claims:
        inv = p.root / "docs/lab/round6/inventory.md"
        inv.write_text(INVENTORY, encoding="utf-8")
    for args in ((("claims", "holm"), ("claims", "table")) if with_claims else (("claims", "holm"),)) + (("tables",),):
        x = p.run(*args)
        ck.expect(x.returncode == 0, f"{' '.join(args)}: {x.stderr[-300:]}")
    p.pl.commit()
    return run


def tree_hashes(root: Path) -> dict:
    return {f.relative_to(root).as_posix(): hashlib.sha256(f.read_bytes()).hexdigest()
            for f in sorted(root.rglob("*")) if f.is_file() and ".git" not in f.parts and "out" not in f.parts
            and "__pycache__" not in f.parts}


def drop_bytecode(root: Path):
    """The oracle side (the pre-MG-964 evidence.py under python -I) leaves __pycache__ in the planted scripts. The
    registered re-run of mg_evidence refuses ignored files under scripts/ (MG-769 amendment 001, FZ-02 safeguard 2),
    so that oracle residue is removed before every mg_evidence pass. It is never a committed file."""
    for d in sorted(root.joinpath("scripts").rglob("__pycache__"), reverse=True):
        shutil.rmtree(d, ignore_errors=True)


def run_reproduce(p, *args):
    """`reproduce` through the tool of this pass (PP.TOOL): evidence.py or mg_evidence."""
    if PP.TOOL["name"] != "evidence":
        return p.run("reproduce", *args)
    drop_bytecode(p.root)
    cmd = [PP.TOOL["exe"], "reproduce", *args, "--root", str(p.root), "--python", sys.executable, "--runner",
           str(PP.RUNNER)]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=900, cwd=str(p.tmp))
    try:
        r.doc = json.loads(r.stdout) if r.stdout.strip() else None
    except ValueError:
        r.doc = None
    return r


def reproduce(p, out_name, build=None):
    return run_reproduce(p, "--build-dir", str(build or p.pl.bin_root), "--out", str(p.tmp / out_name))


def edit_json(path: Path, change):
    doc = json.loads(path.read_text(encoding="utf-8"))
    change(doc)
    path.write_text(json.dumps(doc, indent=2), encoding="utf-8")


def case_rebuilds(p, ck):
    committed_root(p, ck)
    before = tree_hashes(p.root)
    r = reproduce(p, "repro")
    doc = r.doc or {}
    ck.expect(r.returncode == 0 and doc.get("outcome") == "reproduced",
              f"exit {r.returncode} {doc.get('outcome')} {doc.get('first_difference')} {r.stderr[-400:]}")
    ck.expect((doc.get("compared") or {}).get("entries") == 2, f"compared {doc.get('compared')}")
    ck.expect((doc.get("compared") or {}).get("files") == 4 + 3, f"files {doc.get('compared')}")
    ck.expect(doc.get("build_check", {}).get("ok") is True, "build check")
    ck.expect("wall_ms" in doc.get("classes", {}).get("timing_keys", []) and doc["classes"].get("timing_entries") == ["E46"],
              "class lists not printed")
    ck.expect(doc.get("not_committed") == [], f"not_committed {doc.get('not_committed')}")
    ck.expect(tree_hashes(p.root) == before, "a committed file changed")
    rep = p.tmp / "repro" / "reproduce-report.json"
    ck.expect(rep.is_file() and json.loads(rep.read_text(encoding="utf-8")) == doc, "reproduce-report.json differs")
    summary = json.loads((p.tmp / "repro" / "pipeline" / "summary.json").read_text(encoding="utf-8"))
    ck.expect([e["status"] for e in summary["entries"]] == ["ran", "ran"], f"re-run statuses {summary['entries']}")
    # a root whose claim table was never committed still reproduces and names it
    (p.root / RELEASE / "claim-table.md").unlink()
    p.pl.commit()
    r2 = reproduce(p, "repro-2")
    ck.expect(r2.returncode == 0 and (r2.doc or {}).get("not_committed") == ["claim-table.md"],
              f"not committed: {r2.returncode} {(r2.doc or {}).get('not_committed')}")


def case_planted_difference(p, ck):
    committed_root(p, ck)
    res = p.root / RESULTS / "E-81" / "result.json"
    edit_json(res, lambda d: d["primary"].update(estimate=d["primary"]["estimate"] + 2.0))
    p.pl.commit()
    r = reproduce(p, "repro")
    first = (r.doc or {}).get("first_difference") or {}
    ck.expect(r.returncode == 5 and (r.doc or {}).get("outcome") == "differs", f"exit {r.returncode} {(r.doc or {}).get('outcome')}")
    ck.expect(first.get("where") == "E-81/result.json" and first.get("path") == "primary.estimate"
              and first.get("committed") == 3.0 and first.get("rebuilt") == 1.0, f"first difference {first}")
    edit_json(res, lambda d: d["primary"].update(estimate=d["primary"]["estimate"] - 2.0))
    table = p.root / RELEASE / "tables" / "results-summary.md"
    table.write_text(table.read_text(encoding="utf-8").replace("| 1.000 |", "| 1.001 |", 1), encoding="utf-8")
    p.pl.commit()
    r = reproduce(p, "repro-2")
    first = (r.doc or {}).get("first_difference") or {}
    ck.expect(r.returncode == 5 and first.get("where") == "tables/results-summary.md"
              and str(first.get("path", "")).startswith("line "), f"table difference {first} {r.stderr[-300:]}")
    shutil.rmtree(p.root / RESULTS / "E-82")
    p.pl.commit()
    r = reproduce(p, "repro-3")
    ck.expect(r.returncode == 5 and any(d["where"].startswith("E-82/") for d in (r.doc or {}).get("differences", [])),
              f"a result never committed was not reported: {(r.doc or {}).get('differences')}")


def case_timing_tolerated(p, ck):
    committed_root(p, ck)
    man = p.root / RESULTS / "E-81" / "manifest.json"
    edit_json(man, lambda d: d.update(started_utc="2020-01-01T00:00:00Z", wall_ms=12345))
    edit_json(p.root / RESULTS / "E-82" / "manifest.json", lambda d: d.update(host="planted-host", cwd="C:/planted/path"))
    p.pl.commit()
    r = reproduce(p, "repro")
    doc = r.doc or {}
    ck.expect(r.returncode == 0 and doc.get("outcome") == "reproduced", f"exit {r.returncode} {doc.get('first_difference')}")
    timing = {(t["where"], t["path"]): t for t in doc.get("timing", [])}
    t = timing.get(("E-81/manifest.json", "started_utc")) or {}
    ck.expect(t.get("committed") == "2020-01-01T00:00:00Z" and t.get("rebuilt"), f"started_utc not listed {timing}")
    ck.expect(("E-81/manifest.json", "wall_ms") in timing, "wall_ms not listed")
    ck.expect(doc.get("volatile_ignored", 0) >= 2, f"volatile count {doc.get('volatile_ignored')}")
    edit_json(man, lambda d: d.update(exclusions=1))
    p.pl.commit()
    r = reproduce(p, "repro-2")
    ck.expect(r.returncode == 5 and ((r.doc or {}).get("first_difference") or {}).get("path") == "exclusions",
              f"a non-timing manifest change passed: {(r.doc or {}).get('first_difference')}")


def case_wrong_build(p, ck):
    committed_root(p, ck, with_claims=False)
    rec = p.root / "docs/lab/engineering/rounds/round6/evidence-build.json"
    saved = rec.read_bytes()
    edit_json(rec, lambda d: d.update(source_commit="0" * 40))
    p.pl.commit()
    r = reproduce(p, "repro")
    doc = r.doc or {}
    ck.expect(r.returncode == 5 and doc.get("outcome") == "wrong_build", f"exit {r.returncode} {doc.get('outcome')}")
    ck.expect("source_commit" in (doc.get("build_check") or {}).get("reason", ""), f"reason {doc.get('build_check')}")
    ck.expect(not (p.tmp / "repro" / "pipeline").exists(), "entries ran on the wrong build")
    rec.unlink()
    p.pl.commit()
    r = reproduce(p, "repro-2")
    ck.expect(r.returncode == 3, f"no record: exit {r.returncode}")
    rec.write_bytes(saved)
    p.pl.commit()
    r = run_reproduce(p)
    ck.expect(r.returncode == 2, f"no --build-dir: exit {r.returncode}")
    r = reproduce(p, "repro-3", build=p.tmp / "no-such-build")
    ck.expect(r.returncode == 3, f"missing build folder: exit {r.returncode}")


CASES = {"rebuilds": case_rebuilds, "planted_difference": case_planted_difference,
         "timing_tolerated": case_timing_tolerated, "wrong_build": case_wrong_build}


def main():
    name = sys.argv[1] if len(sys.argv) > 1 else ""
    if name not in CASES:
        print(f"usage: test_reproduce.py {'|'.join(CASES)} --midigenesis EXE --studio-core EXE")
        return 2
    ck = Checks(name)
    bins = PP.bins_from_args(sys.argv[2:])
    tools = PP.tools_from_args(sys.argv[2:])
    if not bins["midigenesis"] or not bins["midigenesis_studio_core"]:
        ck.expect(False, "the slot binaries are required (--midigenesis, --studio-core)")
        return ck.done()
    for tool in tools:
        PP.TOOL["name"] = tool
        with PP.Pipeline(["E81", "E82"], bins=bins, evidence=True) as p:
            if p.root.resolve() == PP.REPO.resolve():  # never the repository checkout
                ck.expect(False, f"{tool}: the planted root is the repository checkout")
                continue
            before = len(ck.fails)
            try:
                CASES[name](p, ck)
            except Exception as e:  # a crash is a failure, never an OK
                ck.expect(False, f"crash: {type(e).__name__}: {e}")
            ck.fails[before:] = [f"{tool}: {f}" for f in ck.fails[before:]]
    return ck.done()


if __name__ == "__main__":
    sys.exit(main())
