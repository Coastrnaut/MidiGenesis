"""MG-580: the final reconciliation covers all 581 IDs when the ledger declares the Round 3 extension, reports pending
and blocked work honestly, never completes while a feature is open, and adds the evidence index, owner review,
per-round source revisions and the release readiness summary (written before the extension).

Every case runs on a synthetic temporary git repository with 581 plan entries; the live repository is never modified.
The MG-301 scope (ledger without the `round3` block) is covered, unchanged, by test_final_reconcile.py."""
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "final_reconcile.py"
sys.path.insert(0, str(ROOT / "scripts"))
from ledger import REAL_GATES  # noqa: E402

GIT_ID = ["-c", "user.name=fixture", "-c", "user.email=fixture@example.invalid", "-c", "core.autocrlf=false",
          "-c", "commit.gpgsign=false"]
LAST = 581
HOLDS = ("MG-010", "MG-135")


def git(root, *args):
    return subprocess.run(["git", *GIT_ID, *args], cwd=root, capture_output=True, text=True)


class _Run:
    """What the tests read from a finished tool run (returncode, stdout, stderr), like subprocess.CompletedProcess."""

    def __init__(self, returncode, stdout, stderr):
        self.returncode, self.stdout, self.stderr = returncode, stdout, stderr


def call_tool(*argv):
    """Run final_reconcile.main(argv) in this process (RP-172 F: no new interpreter per assertion). Output, exit code
    and an unexpected exception (exit 1 with the traceback on stderr) match a `python -I final_reconcile.py` run."""
    import contextlib
    import io
    import traceback
    import final_reconcile
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        try:
            rc = final_reconcile.main(list(argv))
        except SystemExit as e:
            rc = e.code if isinstance(e.code, int) else (0 if e.code is None else 1)
        except Exception:  # noqa: BLE001 - a crash is a failed run, as with a subprocess
            traceback.print_exc()
            rc = 1
    return _Run(rc, out.getvalue(), err.getvalue())


def reset_repo(root: Path, rev: str):
    """Put a fixture repository back to commit `rev` with no other files, commits or tags (RP-172 F: instead of a
    fresh copy per case). Tags are loose refs in these fixtures; a packed tag is deleted through git."""
    git(root, "reset", "-q", "--hard", rev)
    git(root, "clean", "-fdxq")
    tags = root / ".git" / "refs" / "tags"
    if tags.is_dir():
        for p in sorted(tags.rglob("*"), reverse=True):
            p.unlink() if p.is_file() else p.rmdir()
    if (root / ".git" / "packed-refs").is_file():
        left = git(root, "tag", "-l").stdout.split()
        if left:
            git(root, "tag", "-d", *left)

_LAYOUTS: dict = {}  # (fixture repository, layout name) -> commit of that layout, built once per worker process


def sha(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


def plan_text(lo, hi):
    rows = [f"| MG-{i:03d} | Phase | Feature {i} | pending |" for i in range(lo, hi + 1)]
    heads = []
    for i in range(lo, hi + 1):
        heads += [f"#### MG-{i:03d} — Feature {i}", "",
                  f"**Dependency:** {'none' if i == 1 else f'MG-{i - 1:03d}'}. **Spec slug:** mg-{i:03d}-feature-{i}. "
                  f"**Scope:** Scope {i}. **Acceptance:** Acceptance {i}.", ""]
    return "\n".join(["# Plan", "", *rows, "", "### Phase — Phase", "", *heads]) + "\n"


def write_json(p: Path, d):
    p.write_text(json.dumps(d, indent=1), encoding="utf-8", newline="\n")


def build_template(dst: Path):
    (dst / "docs" / "lab" / "engineering" / "rounds" / "archive").mkdir(parents=True)
    (dst / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round1.md").write_text(plan_text(1, 136), encoding="utf-8", newline="\n")
    (dst / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round2.md").write_text(plan_text(137, 301), encoding="utf-8", newline="\n")
    (dst / "docs/lab/engineering/autocreator.md").write_text(plan_text(302, LAST), encoding="utf-8", newline="\n")
    feats = []
    for i in range(1, LAST + 1):
        fid = f"MG-{i:03d}"
        spec = f"specs/{i:03d}-mg-{i:03d}-feature-{i}"
        if i >= 137:
            (dst / spec).mkdir(parents=True)
            (dst / spec / "spec.md").write_text(f"# {fid}\n", encoding="utf-8", newline="\n")
        rv = ({"state": "pending", "scope": REAL_GATES[fid], "evidence": [], "note": f"owner action for {fid}"}
              if fid in REAL_GATES else {"state": "not_applicable"})
        feats.append({"id": fid, "name": f"Feature {i}", "state": "pending", "source_revision": None, "checks": [],
                      "evidence": [], "blocker": None, "spec_path": spec, "real_validation": rv,
                      "predecessors": [] if i == 1 else [f"MG-{i - 1:03d}"]})
    feats[9].update(state="blocked", blocker="Withdrawn by owner decision.")
    feats[134].update(state="blocked", blocker="Release hold: clean machine install and owner authorization.")
    ledger = {"schema": "midigenesis.ledger", "version": 1, "current": "MG-302", "features": feats,
              "round3": {"baseline_count": 301, "new_count": 280, "plan": "autocreator.md"}}
    (dst / ".autonomy").mkdir()
    write_json(dst / ".autonomy" / "ledger.json", ledger)
    idx = dst / "docs" / "lab" / "engineering" / "reports" / "feature-evidence.md"
    idx.parent.mkdir(parents=True)
    idx.write_text("# Feature evidence\n\n" + "\n".join(f"| {f['id']} | {f['name']} | {f['state']} |" for f in feats)
                   + "\n", encoding="utf-8", newline="\n")
    subprocess.run(["git", "init", "-q", "-b", "main"], cwd=dst, check=True)
    git(dst, "add", "-A")
    git(dst, "commit", "-q", "-m", "init fixture")
    rev = git(dst, "rev-parse", "HEAD").stdout.strip()
    log = dst / ".autonomy" / "evidence" / "shared" / "run1" / "test-release.log"
    log.parent.mkdir(parents=True)
    log.write_bytes(b"100% tests passed, 0 tests failed\n")
    check = {"name": "test-release", "command": "ctest --preset windows-msvc-release", "exit_code": 0,
             "log": log.relative_to(dst).as_posix(), "log_sha256": sha(log), "kind": "native-windows",
             "run_id": "run1", "tests": None}
    for fid in ("MG-005", "MG-140", "MG-400"):
        next(x for x in feats if x["id"] == fid).update(state="pass", source_revision=rev, checks=[dict(check)])
    write_json(dst / ".autonomy" / "ledger.json", ledger)
    git(dst, "add", "-A")
    git(dst, "commit", "-q", "-m", "record fixture gates")


class FinalReconcileRound3Test(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.base = Path(tempfile.mkdtemp(prefix="mg_final_rec3_base_"))
        cls.template = cls.base / "repo"
        cls.template.mkdir()
        build_template(cls.template)
        cls.template_head = git(cls.template, "rev-parse", "HEAD").stdout.strip()

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.base, ignore_errors=True)

    def setUp(self):
        # one fixture repository per class, reset to the template commit before every case (RP-172 F)
        self.repo = self.template
        reset_repo(self.repo, self.template_head)
        self.ledger_path = self.repo / ".autonomy" / "ledger.json"
        self.d = json.loads(self.ledger_path.read_text(encoding="utf-8"))

    def layout(self, name, build):
        """Apply a derived fixture layout: `build()` edits the repository and self.d once per class and is committed;
        later cases reset to that commit instead of rebuilding it (RP-172 F). self.d is reloaded either way."""
        key = (str(self.repo), name)
        if key in _LAYOUTS:
            reset_repo(self.repo, _LAYOUTS[key])
        else:
            build()
            git(self.repo, "add", "-A")
            git(self.repo, "commit", "-q", "-m", name)
            _LAYOUTS[key] = git(self.repo, "rev-parse", "HEAD").stdout.strip()
        self.d = json.loads(self.ledger_path.read_text(encoding="utf-8"))

    # helpers ----------------------------------------------------------------------------------------------------
    def f(self, fid):
        return next(x for x in self.d["features"] if x["id"] == fid)

    def save(self):
        write_json(self.ledger_path, self.d)

    def run_tool(self, *args):
        return call_tool(*args, "--root", str(self.repo))

    def verify(self, *extra):
        self.save()
        r = self.run_tool("verify", *extra)
        return r, r.stdout + r.stderr

    def report(self):
        self.save()
        r = self.run_tool("write")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return json.loads((self.repo / "docs" / "lab" / "engineering" / "release" / "final-reconciliation.json").read_text(encoding="utf-8"))

    def pass_all(self):
        model = self.f("MG-005")
        for x in self.d["features"]:
            if x["id"] in HOLDS:
                continue
            x.update(state="pass", source_revision=model["source_revision"], checks=[dict(model["checks"][0])])
            if x["id"] in REAL_GATES:
                x["real_validation"] = {"state": "not_applicable", "scope": REAL_GATES[x["id"]], "evidence": [],
                                        "note": "fixture: not needed"}

    def assertRejected(self, rule, fid, *needles):
        r, out = self.verify()
        self.assertEqual(r.returncode, 1, out)
        self.assertIn("final reconciliation: fail", out)
        line = next((ln for ln in out.splitlines() if f"[{rule}]" in ln and fid in ln), None)
        self.assertIsNotNone(line, f"expected [{rule}] finding for {fid}:\n{out}")
        for n in needles:
            self.assertIn(n, line)

    def edit(self, rel, old, new):
        p = self.repo / rel
        s = p.read_text(encoding="utf-8")
        self.assertIn(old, s)
        p.write_text(s.replace(old, new, 1), encoding="utf-8", newline="\n")

    # US1 ------------------------------------------------------------------------------------------------------------
    def test_scope_is_581_and_incomplete(self):
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("plan IDs: 581 (MG-001..MG-581); ledger entries: 581", out)
        self.assertIn("scope: MG-001..MG-581 (ledger round3: 301 + 280)", out)
        self.assertIn("final reconciliation: incomplete", out)
        self.assertNotIn("out of scope: Round 3", out)
        rep = self.report()
        self.assertEqual(rep["plan_count"], 581)
        self.assertEqual(rep["ledger_count"], 581)
        acts = "\n".join(rep["next_actions"])
        self.assertIn("MG-581", acts)
        self.assertIn("MG-302", acts)
        self.assertEqual(rep["scope"]["last"], "MG-581")

    def test_every_pending_round3_feature_listed(self):
        rep = self.report()
        listed = {x["id"] for x in rep["not_passed"]}
        pending = {x["id"] for x in self.d["features"] if x["state"] != "pass"}
        self.assertEqual(listed, pending)

    def test_all_passed_is_complete(self):
        self.pass_all()
        r, out = self.verify("--require-complete")
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("final reconciliation: complete", out)

    def test_require_complete_fails_while_round3_pending(self):
        self.pass_all()
        self.f("MG-577").update(state="pending", checks=[], source_revision=None)
        r, out = self.verify("--require-complete")
        self.assertEqual(r.returncode, 1, out)
        self.assertIn("final reconciliation: incomplete", out)

    def test_round3_missing_ledger_id(self):
        self.d["features"] = [x for x in self.d["features"] if x["id"] != "MG-450"]
        self.assertRejected("R2", "MG-450", "0 time(s) in the ledger")

    def test_round3_duplicate_ledger_id(self):
        self.d["features"].append(dict(self.f("MG-451")))
        self.assertRejected("R2", "MG-451", "2 time(s)")

    def test_round3_out_of_order(self):
        fs = self.d["features"]
        i, j = 400, 401
        fs[i], fs[j] = fs[j], fs[i]
        self.assertRejected("R2", "MG-401", "out of plan order")

    def test_round3_name_mismatch(self):
        self.f("MG-460")["name"] = "Something else"
        self.assertRejected("R2", "MG-460", "differs from plan name")

    def test_inconsistent_round3_count(self):
        self.d["round3"]["new_count"] = 279
        self.assertRejected("R2", "MG-581", "unexpected ID in the ledger")

    def test_round3_heading_duplicated(self):
        self.edit("docs/lab/engineering/autocreator.md", "#### MG-470 — Feature 470", "#### MG-470 — Feature 470\n\n#### MG-470 — Feature 470")
        self.assertRejected("R1", "MG-470", "2 time(s)")

    def test_round3_heading_in_archive(self):
        self.edit("docs/lab/engineering/autocreator.md", "#### MG-500 — Feature 500", "#### MG-5OO — Feature 500")
        p = self.repo / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round2.md"
        p.write_text(p.read_text(encoding="utf-8") + "\n#### MG-500 — Feature 500\n", encoding="utf-8", newline="\n")
        self.assertRejected("R1", "MG-500", "expected docs/lab/engineering/autocreator.md")

    def test_round3_table_row_missing(self):
        self.edit("docs/lab/engineering/autocreator.md", "| MG-510 | Phase |", "| MG-5l0 | Phase |")
        self.assertRejected("R1", "MG-510", "plan feature tables")

    def test_round3_pass_without_checks(self):
        self.f("MG-400")["checks"] = []
        self.assertRejected("R4", "MG-400", "no checks")

    def test_round3_pass_changed_log(self):
        self.f("MG-400")["checks"][0]["log_sha256"] = "0" * 64
        self.assertRejected("R4", "MG-400", "digest mismatch")

    def test_round3_pass_unknown_revision(self):
        self.f("MG-400")["source_revision"] = "deadbeef" * 5
        self.assertRejected("R4", "MG-400", "not in the history")

    def test_round3_passed_without_spec_dir(self):
        shutil.rmtree(self.repo / "specs" / "400-mg-400-feature-400")
        self.assertRejected("R3", "MG-400", "0 spec directories")

    def test_round3_pending_without_spec_dir_is_next_action(self):
        shutil.rmtree(self.repo / "specs" / "560-mg-560-feature-560")
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        rep = self.report()
        self.assertIn("MG-560", next(a for a in rep["next_actions"] if "MG-560" in a))
        self.assertIn("no spec directory", next(a for a in rep["next_actions"] if "MG-560" in a))

    def test_round3_real_pass_with_mock_evidence(self):
        ev = self.repo / ".autonomy" / "evidence" / "MG-375" / "run" / "result.json"
        ev.parent.mkdir(parents=True)
        ev.write_text(json.dumps({"provider": "mock", "model": "x"}), encoding="utf-8")
        self.f("MG-375")["real_validation"] = {"state": "pass", "scope": REAL_GATES["MG-375"], "note": "x",
                                               "evidence": [{"kind": "real-model",
                                                             "path": ev.relative_to(self.repo).as_posix(),
                                                             "sha256": sha(ev)}]}
        self.assertRejected("R7", "MG-375", "mock evidence labelled real")

    def test_round3_owner_subgates_are_owner_actions(self):
        rep = self.report()
        acts = "\n".join(rep["next_actions"])
        for fid in ("MG-351", "MG-375", "MG-541", "MG-579"):
            self.assertIn(f"Owner: {fid} real-validation sub-gate", acts)
        self.assertEqual(rep["evidence"]["real_passes"], 0)

    # US2 ------------------------------------------------------------------------------------------------------------
    def test_without_round3_block_scope_is_301(self):
        del self.d["round3"]
        r, out = self.verify()
        self.assertIn("plan IDs: 301 (MG-001..MG-301); ledger entries: 301", out)
        self.assertIn("later records MG-302..MG-581 (280): out of scope: Round 3", out)
        rep = self.report()
        self.assertNotIn("scope", rep)
        md = (self.repo / "docs" / "lab" / "engineering" / "release" / "final-reconciliation.md").read_text(encoding="utf-8")
        self.assertTrue(md.startswith("# Final reconciliation (MG-301)\n"))

    # US3 ------------------------------------------------------------------------------------------------------------
    def test_round_summaries_and_revisions(self):
        rep = self.report()
        rounds = {x["round"]: x for x in rep["rounds"]}
        self.assertEqual(rounds[3]["ids"], "MG-302..MG-581")
        self.assertEqual(rounds[3]["passed"], 1)
        self.assertEqual(rounds[3]["source_revisions"], 1)
        self.assertEqual(rounds[1]["states"].get("blocked"), 2)

    def test_evidence_index_missing_id(self):
        self.edit("docs/lab/engineering/reports/feature-evidence.md", "| MG-555 |", "| MG-5x5 |")
        self.assertRejected("R11", "MG-555", "evidence index")

    def test_evidence_index_missing_file(self):
        (self.repo / "docs" / "lab" / "engineering" / "reports" / "feature-evidence.md").unlink()
        self.assertRejected("R11", "docs/lab/engineering/reports/feature-evidence.md", "missing")

    def test_index_freshness_not_checked_without_generators(self):
        rep = self.report()
        self.assertIsNone(rep["evidence_index"]["fresh"])
        self.assertIsNone(rep["owner_review"]["fresh"])

    def test_stale_index_and_owner_review_are_next_actions(self):
        for name in ("feature_evidence.py", "ledger.py"):
            (self.repo / "scripts").mkdir(exist_ok=True)
            shutil.copyfile(ROOT / "scripts" / name, self.repo / "scripts" / name)
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)  # stale generated indexes are next actions, not integrity errors
        rep = self.report()
        self.assertFalse(rep["evidence_index"]["fresh"])
        self.assertFalse(rep["owner_review"]["fresh"])
        acts = "\n".join(rep["next_actions"])
        self.assertIn("feature_evidence.py", acts)
        self.assertIn("owner-review --write", acts)

    def test_readiness_unavailable_reported(self):
        rep = self.report()
        self.assertFalse(rep["readiness"]["available"])
        self.assertIn("missing input", rep["readiness"]["reason"])
        self.assertTrue(any("release readiness" in a for a in rep["next_actions"]))

    def _readiness_inputs(self):
        perf = self.repo / "docs" / "lab" / "engineering" / "rounds" / "round3" / "performance"
        perf.mkdir(parents=True)
        write_json(perf / "gate-manifest.json", {"schema": "mg.performance.gate.manifest.v1", "blockers": []})
        lic = self.repo / "docs" / "lab" / "engineering" / "licenses-review"
        lic.mkdir(parents=True)
        (lic / "packaging-review.md").write_text("# Review\n\n## Open owner decisions\n\n- **OD-3** open.\n\n"
                                                 "## Decided owner decisions\n\n- **OD-4** hold.\n",
                                                 encoding="utf-8", newline="\n")

    def test_readiness_summary_and_hold(self):
        self._readiness_inputs()
        rep = self.report()
        rd = rep["readiness"]
        self.assertTrue(rd["available"], rd)
        self.assertEqual(rd["decision"], "HOLD")
        self.assertIn(rd["verdict"], ("go", "pending", "no-go"))
        self.assertIn("faults", rd["areas"])
        md = (self.repo / "docs" / "lab" / "engineering" / "release" / "final-reconciliation.md").read_text(encoding="utf-8")
        self.assertIn("## Release readiness (MG-571)", md)

    def test_readiness_integrity_errors_fail(self):
        self._readiness_inputs()
        # a fake pass inside a readiness area: R4 here and an integrity error in the readiness gate (R12)
        self.f("MG-541").update(state="pass", source_revision=self.f("MG-005")["source_revision"], checks=[])
        self.assertRejected("R12", "MG-571", "release readiness")

    def test_write_check_round_trip_and_title(self):
        self.report()
        md = (self.repo / "docs" / "lab" / "engineering" / "release" / "final-reconciliation.md").read_text(encoding="utf-8")
        self.assertTrue(md.startswith("# Final reconciliation (MG-580, MG-001..MG-581)\n"), md[:80])
        self.assertIn("**Result: incomplete**", md)
        git(self.repo, "add", "-A")
        git(self.repo, "commit", "-q", "-m", "write report")
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.f("MG-401").update(state="pass", source_revision=self.f("MG-005")["source_revision"],
                                checks=[dict(self.f("MG-005")["checks"][0])])
        self.save()
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 1)
        self.assertIn("STALE", r.stdout)

    def test_release_candidate_pass_still_rejected(self):
        self.f("MG-135").update(state="pass", blocker=None, source_revision=self.f("MG-005")["source_revision"],
                                checks=[dict(self.f("MG-005")["checks"][0])])
        self.assertRejected("R8", "MG-135", "release")

    def test_ledger_never_modified(self):
        self.save()
        before = sha(self.ledger_path)
        self.run_tool("verify")
        self.run_tool("write")
        self.assertEqual(sha(self.ledger_path), before)


class FinalReconcileRound4LayoutTest(FinalReconcileRound3Test):
    """MG-582: Round 3 plan archived, Round 4 plan active. Runs the inherited Round 3 cases on that layout too."""

    def setUp(self):
        super().setUp()
        self.layout("archive round 3 plan, activate round 4", self.build_round4_plan)

    def build_round4_plan(self):
        arch = self.repo / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round3.md"
        (self.repo / "docs/lab/engineering/autocreator.md").replace(arch)
        (self.repo / "docs/lab/engineering/autocreator.md").write_text(plan_text(582, 610), encoding="utf-8", newline="\n")

    def edit(self, rel, old, new):
        # inherited Round 3 cases edit the Round 3 plan, which now lives in the archive
        super().edit("docs/lab/engineering/rounds/archive/autocreator-round3.md" if rel == "docs/lab/engineering/autocreator.md" else rel, old, new)

    def test_round3_heading_in_archive(self):
        self.edit("docs/lab/engineering/autocreator.md", "#### MG-500 — Feature 500", "#### MG-5OO — Feature 500")
        p = self.repo / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round2.md"
        p.write_text(p.read_text(encoding="utf-8") + "\n#### MG-500 — Feature 500\n", encoding="utf-8", newline="\n")
        self.assertRejected("R1", "MG-500", "expected docs/lab/engineering/rounds/archive/autocreator-round3.md")

    def extend(self):
        for i in range(582, 611):
            fid = f"MG-{i:03d}"
            self.d["features"].append({"id": fid, "name": f"Feature {i}", "state": "pending", "source_revision": None,
                                       "checks": [], "evidence": [], "blocker": None,
                                       "spec_path": f"specs/{i:03d}-mg-{i:03d}-feature-{i}",
                                       "real_validation": {"state": "not_applicable"},
                                       "predecessors": [f"MG-{i - 1:03d}"]})
        self.d["round4"] = {"baseline_count": 581, "new_count": 29, "plan": "autocreator.md"}
        idx = self.repo / "docs" / "lab" / "engineering" / "reports" / "feature-evidence.md"
        idx.write_text(idx.read_text(encoding="utf-8") + "".join(f"| MG-{i:03d} | Feature {i} | pending |\n"
                                                                  for i in range(582, 611)), encoding="utf-8")

    def test_round4_planned_not_errors_before_extend(self):
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("planned (not in the ledger yet): MG-582..MG-610 (29)", out)
        self.assertIn("scope: MG-001..MG-581 (ledger round3: 301 + 280)", out)
        self.assertNotIn("ERROR [R1]", out)
        rep = self.report()
        self.assertEqual(rep["plan_count"], 581)
        self.assertEqual(rep["rounds"][2]["plan"], "docs/lab/engineering/rounds/archive/autocreator-round3.md")
        self.assertEqual(rep["planned"]["count"], 29)

    def test_round3_id_must_live_in_archive(self):
        arch = self.repo / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round3.md"
        arch.write_text(arch.read_text(encoding="utf-8").replace("#### MG-450 — Feature 450\n", ""), encoding="utf-8")
        act = self.repo / "docs/lab/engineering/autocreator.md"
        act.write_text(act.read_text(encoding="utf-8") + "\n#### MG-450 — Feature 450\n", encoding="utf-8")
        r, out = self.verify()
        self.assertEqual(r.returncode, 1, out)
        self.assertIn("MG-450: defined in docs/lab/engineering/autocreator.md, expected docs/lab/engineering/rounds/archive/autocreator-round3.md", out)

    def test_duplicated_planned_id_is_an_error(self):
        act = self.repo / "docs/lab/engineering/autocreator.md"
        act.write_text(act.read_text(encoding="utf-8") + "\n#### MG-600 — Feature 600\n", encoding="utf-8")
        r, out = self.verify()
        self.assertEqual(r.returncode, 1, out)
        self.assertIn("ERROR [R1] MG-600", out)

    def test_extended_scope_610_with_four_rounds(self):
        self.extend()
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("scope: MG-001..MG-610 (ledger round4: 581 + 29)", out)
        self.assertIn("round 4 MG-582..MG-610: passed 0; pending=29", out)
        self.assertIn("round 3 MG-302..MG-581:", out)
        self.assertNotIn("planned (not in the ledger yet)", out)
        rep = self.report()
        self.assertEqual(rep["scope"]["last"], "MG-610")
        self.assertEqual([x["plan"] for x in rep["rounds"]][2:], ["docs/lab/engineering/rounds/archive/autocreator-round3.md", "docs/lab/engineering/autocreator.md"])
        self.assertIn("round4", rep["spec_dirs"])
        md = (self.repo / "docs" / "lab" / "engineering" / "release" / "final-reconciliation.md").read_text(encoding="utf-8")
        self.assertIn("# Final reconciliation (MG-580, MG-001..MG-610)", md)

    def test_extended_missing_round4_record_fails(self):
        self.extend()
        del self.d["features"][600]
        r, out = self.verify()
        self.assertEqual(r.returncode, 1, out)
        self.assertIn("ERROR [R2] MG-601", out)


if __name__ == "__main__":
    unittest.main(verbosity=2)
