"""MG-826 (R6-090) `evidence.py release assemble|check` on a planted pipeline root (never of record).

  test_release.py complete|verify|reuse --midigenesis EXE --studio-core EXE [--evidence EXE]

MG-955: with --evidence each case runs twice, once with `evidence.py release` and once with `mg_evidence release`
(each on its own planted root); the OK line is printed only when both passes held.

The planted root holds E81 and E82 (census, run on the slot binaries recorded as the planted evidence build, results
committed as of record by the MG-823 helper) and E86 (paid cost class, so not_run). The planted freeze is add-only and
refuses contrast entries without a powered design, so the p = 1 rule itself is MG-820's (claims holm, tested there); the
release copies it, checked in-process with a family table holding a not_run member (lead decision D8). A planted manuscript (one marked table region) feeds the
drift check; the planted paper folder has no citation inputs, so the citation step is recorded as not_run."""
import ast
import hashlib
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "pipeline" / "reproduce"))
sys.path.insert(0, str(HERE.parent / "pipeline" / "orchestrator"))
import pipeline_plant as PP  # noqa: E402
import test_reproduce as TR  # noqa: E402
import oracle_evidence  # noqa: E402  (tests/r6/runner, on the path through pipeline_plant)

evidence = oracle_evidence.load()  # MG-964: release_rows left evidence.py; the pre-MG-964 file is the oracle

RELEASE, RESULTS = TR.RELEASE, TR.RESULTS


class Checks(TR.Checks):
    def done(self):
        for f in self.fails:
            print(f"FAIL {f}")
        if self.fails:
            print(f"r6_release_{self.name}: {len(self.fails)} failure(s)")
            return 1
        print(f"r6_release_{self.name}: OK ({self.n} checks)")
        return 0


def planted(p, ck):
    run = TR.committed_root(p, ck)
    ms = p.root / "docs/lab/paper/manuscript.md"
    ms.parent.mkdir(parents=True, exist_ok=True)
    frag = (p.root / RELEASE / "tables" / "results-summary.md").read_text(encoding="utf-8")
    ms.write_text("# Planted manuscript\n\n## Results\n\n" + frag, encoding="utf-8")
    p.pl.commit()
    return run


def tree(folder: Path) -> dict:
    return {f.relative_to(folder).as_posix(): hashlib.sha256(f.read_bytes()).hexdigest()
            for f in sorted(folder.rglob("*")) if f.is_file()}


def release(p, *args):
    """`release` through the tool of this pass (PP.TOOL): evidence.py or mg_evidence."""
    if PP.TOOL["name"] != "evidence":
        return p.run("release", *args)
    cmd = [PP.TOOL["exe"], "release", *args, "--root", str(p.root), "--python", sys.executable, "--runner",
           str(PP.RUNNER)]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=900, cwd=str(p.tmp))
    try:
        r.doc = json.loads(r.stdout) if r.stdout.strip() else None
    except ValueError:
        r.doc = None
    return r


def assemble(p, *extra):
    return release(p, "assemble", *extra)


def check(p, *extra):
    run = p.tmp / "clean" / "run"  # the planted run lives outside the root: name its bundle
    return release(p, "check", "--bundle", str(run / "bundle.zip"), *extra)


def manifest(p):
    return json.loads((p.root / RELEASE / "release-manifest.json").read_text(encoding="utf-8"))


def edit_json(path: Path, change):
    doc = json.loads(path.read_text(encoding="utf-8"))
    change(doc)
    path.write_text(json.dumps(doc, indent=2, sort_keys=True) + "\n", encoding="utf-8")


def case_complete(p, ck):
    run = planted(p, ck)
    paper = tree(p.root / "docs/lab/paper")
    r = assemble(p, "--run", str(run))
    doc = r.doc or {}
    ck.expect(r.returncode == 0 and doc.get("outcome") in ("assembled", "assembled_with_findings"),
              f"assemble: exit {r.returncode} {doc} {r.stderr[-400:]}")
    m = manifest(p)
    ids = [e["id"] for e in m["entries"]]
    reg = [e["id"] for e in p.registry()["entries"]]
    ck.expect(ids == reg, f"SC-001 every registered entry once, registry order: {ids} vs {reg}")
    keys = {"id", "weight", "family", "p_raw", "adjusted_p", "round_adjusted_p", "outcome", "result", "reason"}
    ck.expect(all(set(e) == keys for e in m["entries"]), f"FR-002 row fields: {[sorted(e) for e in m['entries']]}")
    rows = {e["id"]: e for e in m["entries"]}
    ck.expect(rows["E81"]["outcome"] in ("support", "null", "contrary", "not_estimable") and
              rows["E81"]["result"] == "re-run", f"E81 row {rows['E81']}")
    ck.expect(rows["E86"]["result"] == "not_run" and "paid" in rows["E86"]["reason"] and rows["E86"]["outcome"] is None,
              f"a cost-class entry is listed with its not_run reason: {rows['E86']}")
    ft = {"families": [{"family": "C01-R1", "m": 2, "members": [{"id": "E81", "adjusted_p": 0.02},
                                                                {"id": "E86", "adjusted_p": 1.0}],
                        "p1_named": [{"id": "E86"}]}],
          "round_level": {"m": 2, "members": [{"id": "E81", "adjusted_p": 0.04}, {"id": "E86", "adjusted_p": 1.0}]}}
    summary = json.loads((run / "summary.json").read_text(encoding="utf-8"))
    cp = {r["id"]: r for r in evidence.release_rows(p.root, p.registry(), summary, ft)}
    ck.expect(cp["E86"]["adjusted_p"] == 1.0 and cp["E86"]["round_adjusted_p"] == 1.0 and
              cp["E81"]["adjusted_p"] == 0.02 and cp["E81"]["round_adjusted_p"] == 0.04,
              f"FR-003/D5 family and round-level adjusted p copied, the not_run member at p = 1: {cp}")
    ck.expect(m["holm"]["families"] == [] and m["holm"]["round_level"]["m"] == 0,
              f"census-only root: no family, round level m 0: {m['holm']}")
    for k in ("evidence", "run", "bundle", "selfcheck", "reproduce", "e26", "drift", "citations", "outputs"):
        ck.expect(k in m, f"FR-002 manifest field {k}")
    ck.expect(m["bundle"]["content_root"] and m["bundle"]["environment_root"] and m["bundle"]["verify"] == "verified",
              f"bundle roots: {m['bundle']}")
    ck.expect(m["of_record"] is False, "FR-011 an assembly from --run is not of record")
    ck.expect(m["reproduce"]["outcome"] == "not_run" and m["e26"]["outcome"] == "not_run",
              f"reproduce and E26 recorded: {m['reproduce']} {m['e26']}")
    ck.expect(m["drift"]["outcome"] == "clean", f"drift on the planted manuscript: {m['drift']}")
    ck.expect(m["citations"]["outcome"] == "not_run", f"citations without inputs recorded as not_run: {m['citations']}")
    names = [s["name"] for s in m["steps"]]
    ck.expect(names == ["verify", "claims holm", "claims table", "tables", "lineage", "cli-reference", "drift-check",
                        "citations"], f"FR-001 step order: {names}")
    rd = (p.root / RELEASE / "README.md").read_text(encoding="utf-8")
    ck.expect("(claim-table.md)" in rd and "evidence.py reproduce --build-dir" in rd and "(cli.md)" in rd
              and m["bundle"]["content_root"] in rd and "Of record: no" in rd, "FR-006 README links and names")
    ck.expect(any(k.startswith("lineage/") for k in m["outputs"]) and "claim-table.md" in m["outputs"],
              f"outputs hashed: {sorted(m['outputs'])[:8]}")
    ck.expect(tree(p.root / "docs/lab/paper") == paper, "SC-004 docs/lab/paper/ unchanged")
    c = check(p)
    ck.expect(c.returncode == 0 and (c.doc or {}).get("outcome") == "verified",
              f"intact release verifies: {(c.doc or {}).get('defects')} {c.stderr[-300:]}")
    edit_json(p.root / RELEASE / "release-manifest.json", lambda d: d["entries"].pop(0))
    c = check(p)
    ck.expect((c.doc or {}).get("outcome") == "defects" and any(
        d["code"] == "incomplete" and "E81" in d["detail"] for d in (c.doc or {}).get("defects", [])),
        f"US1/AC3 a missing entry is named: {(c.doc or {}).get('defects')}")
    nb = assemble(p, "--run", str(p.tmp / "no-bundle"))
    ck.expect(nb.returncode == 3, f"missing run folder: exit {nb.returncode}")
    (p.tmp / "empty-run").mkdir()
    (p.tmp / "empty-run" / "summary.json").write_text(json.dumps({"outcome": "run_failed", "entries": []}),
                                                      encoding="utf-8")
    nb = assemble(p, "--run", str(p.tmp / "empty-run"), "--out", str(p.tmp / "rel-x"))
    ck.expect(nb.returncode == 0 and (nb.doc or {}).get("outcome") == "run_failed" and
              not (p.tmp / "rel-x" / "release-manifest.json").exists(), f"run without a bundle: {nb.doc}")
    two = assemble(p, "--run", str(run), "--dev-bin", str(p.tmp))
    ck.expect(two.returncode == 2, f"two run sources: exit {two.returncode}")
    ck.expect(check(p, "--release", str(p.tmp / "nothing")).returncode == 3, "no manifest: exit 3")
    names = set()
    for n in ast.walk(ast.parse(TR.PP.EVIDENCE.read_text(encoding="utf-8"))):
        if isinstance(n, ast.Import):
            names |= {x.name.split(".")[0] for x in n.names}
        elif isinstance(n, ast.ImportFrom):
            names.add((n.module or "").split(".")[0])
    ck.expect(not names & {"socket", "urllib", "http", "requests", "asyncio", "ssl"},
              f"FR-010 no network module imported: {sorted(names)}")


def case_verify(p, ck):
    run = planted(p, ck)
    r = assemble(p, "--run", str(run))
    ck.expect(r.returncode == 0, f"assemble: {r.stderr[-300:]}")
    rel = p.root / RELEASE
    saved = {n: (rel / n).read_bytes() for n in ("release-manifest.json", "claim-table.json", "family-table.json")}
    z = run / "bundle.zip"
    zb = z.read_bytes()

    def codes(res):
        return [d["code"] for d in (res.doc or {}).get("defects", [])]

    c = check(p)
    ck.expect((c.doc or {}).get("outcome") == "verified", f"US2/AC1 intact: {codes(c)}")
    z.write_bytes(zb[:100] + bytes([zb[100] ^ 1]) + zb[101:])
    c = check(p)
    ck.expect(c.returncode == 0 and "hash_mismatch" in codes(c), f"US2/AC2 changed bundle byte: {codes(c)}")
    z.write_bytes(zb)
    edit_json(rel / "release-manifest.json", lambda d: d["bundle"].update(content_root="0" * 64))
    c = check(p)
    ck.expect(any(d["code"] == "hash_mismatch" and "content_root" in d["detail"] for d in (c.doc or {})
                  .get("defects", [])), f"manifest root differs: {codes(c)}")
    (rel / "release-manifest.json").write_bytes(saved["release-manifest.json"])
    edit_json(rel / "release-manifest.json", lambda d: d["selfcheck"].update(outcome="selfcheck_failed"))
    c = check(p)
    ck.expect("selfcheck_failed" in codes(c), f"failed self-check: {codes(c)}")
    (rel / "release-manifest.json").write_bytes(saved["release-manifest.json"])
    edit_json(rel / "claim-table.json", lambda d: [x.update(after="newly backed") for x in d["reasons"]
                                                   if x["id"] == "C01-R1"])
    c = check(p)
    ck.expect(any(d["code"] == "claim_status_mismatch" and "C01-R1" in d["detail"] for d in (c.doc or {})
                  .get("defects", [])), f"US2/AC3 a reason newly backed outside the rules: {(c.doc or {}).get('defects')}")
    (rel / "claim-table.json").write_bytes(saved["claim-table.json"])
    edit_json(rel / "family-table.json", lambda d: d["families"].append(  # a family no recomputation gives
        {"family": "C01-R1", "m": 1, "p1_named": [], "members": [{"id": "E81", "adjusted_p": 0.01, "p_raw": 0.01,
                                                                  "outcome": "support", "run": True,
                                                                  "rule_holds": False}]}))
    c = check(p)
    ck.expect("holm_mismatch" in codes(c), f"a stale adjusted p: {codes(c)}")
    (rel / "family-table.json").write_bytes(saved["family-table.json"])
    edit_json(rel / "release-manifest.json", lambda d: d["drift"].update(outcome="drift", drifted=3))
    c = check(p)
    ck.expect((c.doc or {}).get("outcome") == "verified" and (c.doc or {})["findings"]["drift"]["outcome"] == "drift",
              f"US2/AC4 drift is a finding, never a defect: {codes(c)}")
    edit_json(rel / "release-manifest.json", lambda d: d["reproduce"].update(outcome="differs"))
    c = check(p)
    ck.expect("reproduce_differs" in codes(c), f"reproduce differs: {codes(c)}")
    (rel / "release-manifest.json").write_bytes(saved["release-manifest.json"])
    (rel / "tables" / "results-summary.md").write_text("changed\n", encoding="utf-8")
    c = check(p)
    ck.expect(any(d["code"] == "hash_mismatch" and "results-summary.md" in d["detail"] for d in (c.doc or {})
                  .get("defects", [])), f"a changed output is named: {codes(c)}")


def case_reuse(p, ck):
    planted(p, ck)
    res = p.root / RESULTS
    keys = {"evidence_source_commit": "0" * 40, "driving_commit": "1" * 40, "scripts_r6_sha256": "2" * 64,
            "runner_version": "0.0.0-planted"}
    # E81: binary sha256 differs only -> reused; E82 gets one key field changed per round -> re-run naming it
    edit_json(res / "E-81" / "manifest.json", lambda d: [c.update(binary_sha256_informational="f" * 64)
                                                         for cfg in (d.get("configurations") or {}).values()
                                                         for c in (cfg.get("clis") or {}).values()])
    p.pl.commit()
    saved = (res / "E-82" / "manifest.json").read_bytes()
    for n, (field, value) in enumerate(keys.items()):
        (res / "E-82" / "manifest.json").write_bytes(saved)
        edit_json(res / "E-82" / "manifest.json", lambda d: d.update({field: value}))
        p.pl.commit()
        out = p.tmp / f"rel-{n}"
        r = assemble(p, "--bin-root", str(p.pl.bin_root), "--out", str(out))
        ck.expect(r.returncode == 0, f"{field}: assemble exit {r.returncode} {r.stderr[-300:]}")
        m = json.loads((out / "release-manifest.json").read_text(encoding="utf-8"))
        rows = {e["id"]: e for e in m["entries"]}
        ck.expect(rows["E81"]["result"] == "reused", f"SC-003 binary sha256 alone never forces a re-run: {rows['E81']}")
        ck.expect(rows["E82"]["result"] == "re-run" and field in rows["E82"]["reason"],
                  f"US3/AC2 {field} differs -> re-run naming it: {rows['E82']}")
        ck.expect(m["of_record"] is True, "FR-011 an assembly on the recorded evidence build is of record")
        ran = Path(m["run"]["folder"]) if not m["run"]["folder"].startswith("<") else None
        ck.expect(ran is not None and all((p.root / RESULTS / "E-82" / f).read_bytes() ==
                                          (p.root / ran / "E-82" / f).read_bytes() for f in ("result.json", "manifest.json")),
                  "D1 the re-run result of record replaces the committed one before the claims")
        ck.expect(str(p.root) not in json.dumps(m) and p.root.as_posix() not in json.dumps(m),
                  "FR-008 no machine path in the manifest")
    (res / "E-82" / "manifest.json").write_bytes(saved)
    edit_json(res / "E-81" / "manifest.json", lambda d: d.update(evidence_source_commit="3" * 40,
                                                                 binary_sha256_informational="f" * 64))
    p.pl.commit()
    out = p.tmp / "rel-bin"
    r = assemble(p, "--bin-root", str(p.pl.bin_root), "--out", str(out))
    rows = {e["id"]: e for e in json.loads((out / "release-manifest.json").read_text(encoding="utf-8"))["entries"]}
    ck.expect(rows["E81"]["result"] == "re-run", f"US3/AC3 a binary match without a source-commit match is re-run: "
                                                 f"{rows['E81']}")


CASES = {"complete": case_complete, "verify": case_verify, "reuse": case_reuse}


def main():
    name = sys.argv[1] if len(sys.argv) > 1 else ""
    if name not in CASES:
        print(f"usage: test_release.py {'|'.join(CASES)} --midigenesis EXE --studio-core EXE")
        return 2
    ck = Checks(name)
    bins = PP.bins_from_args(sys.argv[2:])
    tools = PP.tools_from_args(sys.argv[2:])
    if not bins["midigenesis"] or not bins["midigenesis_studio_core"]:
        ck.expect(False, "the slot binaries are required (--midigenesis, --studio-core)")
        return ck.done()
    for tool in tools:
        PP.TOOL["name"] = tool
        with PP.Pipeline(["E81", "E82", "E86"], bins=bins, evidence=True) as p:
            if p.root.resolve() == PP.REPO.resolve():  # never the repository checkout
                ck.expect(False, f"{tool}: the planted root is the repository checkout")
                continue
            before = len(ck.fails)
            try:
                CASES[name](p, ck)
            except Exception as e:  # a crash is a failure, never an OK
                import traceback
                ck.expect(False, f"crash: {type(e).__name__}: {e} {traceback.format_exc()[-600:]}")
            ck.fails[before:] = [f"{tool}: {f}" for f in ck.fails[before:]]
    return ck.done()


if __name__ == "__main__":
    sys.exit(main())
