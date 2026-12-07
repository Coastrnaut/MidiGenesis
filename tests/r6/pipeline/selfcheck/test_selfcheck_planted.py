"""MG-790 governance.r6_selfcheck_planted: each of the 8 planted defects makes exactly its expected check fail with
outcome selfcheck_failed and exit 0, and the clean run passes (`selfcheck --phase all` against the planted evidence-build
record). Every defect gets a fresh copy of the clean run folder and is undone afterwards. The report goes to a scratch
file; `--write-report` refreshes tests/r6/pipeline/selfcheck/planted-report.json (commit it with the reason)."""
import json
import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import selfcheck_common as SC  # noqa: E402

PP = SC.PP
NAME = "r6_selfcheck_planted"
REPORT = Path(__file__).resolve().parent / "planted-report.json"


def edit_json(path: Path, change):
    doc = json.loads(path.read_text(encoding="utf-8"))
    change(doc)
    path.write_text(json.dumps(doc, indent=2), encoding="utf-8")


def main():
    bins = PP.bins_from_args()
    f, rows = [], []
    ledger = Path(bins["midigenesis"]).resolve().parent / PP.P.exe_name("mg_ledger")  # another program of the same build
    with SC.planted(bins) as p:
        clean, r = SC.clean_run(p)
        if r.returncode or (r.doc or {}).get("selfcheck") != "pass":
            return PP.report(NAME, [f"clean run: exit {r.returncode} {(r.doc or {}).get('selfcheck')} {r.stderr[-300:]}"])
        experiments = p.root / "docs/lab/round6/experiments-r6.md"
        fixtures = p.root / "tests/fixtures/r6/manifest.json"
        swapped = p.tmp / "swapped"
        shutil.copytree(SC.bin_root(p), swapped)
        if ledger.is_file():
            shutil.copyfile(ledger, swapped / "release" / PP.P.exe_name("midigenesis_studio_core"))
        else:
            f.append(f"{ledger.name} not beside the binaries: the swapped-binary defect cannot be planted")

        def root_edit(path, old, new):
            def plant(run):
                saved = path.read_bytes()
                path.write_bytes(saved.replace(old, new, 1))
                return lambda: path.write_bytes(saved)
            return plant

        def run_edit(change):
            def plant(run):
                change(run)
                return lambda: None
            return plant

        def attempts_exclusion(run):
            log = run / "E-81" / "attempts.jsonl"
            n = len([ln for ln in log.read_text(encoding="utf-8").splitlines() if ln.strip()])
            with open(log, "a", encoding="utf-8") as fh:
                fh.write(json.dumps({"seq": n + 1, "kind": "exclusion", "reason": "planted"}) + "\n")

        defects = [
            ("changed entry", "entry_hashes", root_edit(experiments, b"## E81", b"## E81 ", ), {}),
            ("changed fixture", "fixture_manifest", root_edit(fixtures, b'"set_sha256": "', b'"set_sha256": "0'), {}),
            ("swapped binary", "evidence_build", run_edit(lambda run: None), {"bins_root": str(swapped)}),
            ("result without MDE", "results_complete",
             run_edit(lambda run: edit_json(run / "E-81/result.json", lambda d: d["primary"].pop("mde"))), {}),
            ("missing outcome", "results_complete",
             run_edit(lambda run: edit_json(run / "E-82/result.json", lambda d: d.pop("outcome"))), {}),
            ("unlisted exclusion", "attempt_logs", run_edit(attempts_exclusion), {}),
            ("stray output file", "outputs_declared",
             run_edit(lambda run: (run / "notes.txt").write_text("stray\n", encoding="utf-8")), {}),
            ("outbound attempt", "outbound_probe", run_edit(lambda run: None), {"probe": True}),
        ]
        cases = [("clean run", None, run_edit(lambda run: None), {})] + defects
        for k, (defect, expected, plant, opts) in enumerate(cases):
            run = p.tmp / f"d{k}" / "run"
            shutil.copytree(clean, run)
            undo = plant(run)
            try:
                extra = ["--test-probe-cmd", SC.outbound_cmd(p)] if opts.get("probe") else []
                r = SC.selfcheck(p, run, "all", *extra, bins_root=opts.get("bins_root"))
            finally:
                undo()
            got = SC.failed(r.doc)
            outcome = (r.doc or {}).get("outcome")
            want = [] if expected is None else [expected]
            ok = r.returncode == 0 and got == want and outcome == ("pass" if expected is None else "selfcheck_failed")
            rows.append({"defect": defect, "expected_check": expected, "failed_checks": got, "outcome": outcome,
                         "exit_code": r.returncode, "ok": ok})
            if not ok:
                f.append(f"{defect}: exit {r.returncode} outcome {outcome} failed {got}, want {want} {r.stderr[-200:]}")
    report = {"schema": "midigenesis.r6.selfcheck_planted.v1", "rows": rows,
              "defects_ok": sum(1 for x in rows[1:] if x["ok"]), "defects": len(rows) - 1,
              "note": "development fixtures (planted root, planted evidence-build record, slot binaries); not of record"}
    text = json.dumps(report, indent=2, sort_keys=True) + "\n"
    target = REPORT if "--write-report" in sys.argv else Path(tempfile.gettempdir()) / "mg790-planted-report.json"
    target.write_bytes(text.encode("utf-8"))
    return PP.report(NAME, f, f"{report['defects_ok']}/{report['defects']} planted defects failed exactly their check; "
                              "clean run pass")


if __name__ == "__main__":
    sys.exit(main())
