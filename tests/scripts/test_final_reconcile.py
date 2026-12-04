"""MG-301: final reconciliation rejects missing/duplicated IDs, fake or stale evidence, mock evidence labelled real,
an unauthorized release and unclean commit history; it lists pending work honestly (written before the tool).

Every case runs on a synthetic temporary git repository with 301 plan entries, so the live repository is never
modified and the suite does not depend on the live ledger state."""
import hashlib
import json
import re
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
# forbidden terms only as fragments (the repository forbids writing them whole)
TRAILER = "Co-" + "Authored-" + "By: Someone <someone@example.invalid>"
WORDING = "pat" + "ent"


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


def build_template(dst: Path):
    (dst / "docs" / "lab" / "engineering" / "rounds" / "archive").mkdir(parents=True)
    (dst / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round1.md").write_text(plan_text(1, 136), encoding="utf-8", newline="\n")
    (dst / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round2.md").write_text(plan_text(137, 301), encoding="utf-8", newline="\n")
    # Round 3 (out of scope): root plan and pending ledger records MG-302..MG-310
    (dst / "docs/lab/engineering/autocreator.md").write_text(plan_text(302, 310), encoding="utf-8", newline="\n")
    feats = []
    for i in range(1, 302):
        fid = f"MG-{i:03d}"
        spec = f"specs/{i:03d}-mg-{i:03d}-feature-{i}"
        if i >= 137:
            (dst / spec).mkdir(parents=True)
            (dst / spec / "spec.md").write_text(f"# {fid}\n", encoding="utf-8", newline="\n")
        rv = ({"state": "pending", "scope": REAL_GATES[fid], "evidence": [], "note": None}
              if fid in REAL_GATES else {"state": "not_applicable"})
        feats.append({"id": fid, "name": f"Feature {i}", "state": "pending", "source_revision": None, "checks": [],
                      "evidence": [], "blocker": None, "spec_path": spec, "real_validation": rv,
                      "predecessors": [] if i == 1 else [f"MG-{i - 1:03d}"]})
    for i in range(302, 311):
        feats.append({"id": f"MG-{i:03d}", "name": f"Feature {i}", "state": "pending", "source_revision": None,
                      "checks": [], "evidence": [], "blocker": None, "spec_path": f"specs/{i:03d}-mg-{i:03d}-feature-{i}",
                      "real_validation": {"state": "not_applicable"}, "predecessors": [f"MG-{i - 1:03d}"]})
    feats[9].update(state="blocked", blocker="Withdrawn by owner decision.")
    feats[134].update(state="blocked", blocker="Release hold: clean machine install and owner authorization.")
    ledger = {"schema": "midigenesis.ledger", "version": 1, "current": "MG-137", "features": feats}
    (dst / ".autonomy").mkdir()
    (dst / ".autonomy" / "ledger.json").write_text(json.dumps(ledger, indent=1), encoding="utf-8", newline="\n")
    subprocess.run(["git", "init", "-q", "-b", "main"], cwd=dst, check=True)
    git(dst, "add", "-A")
    git(dst, "commit", "-q", "-m", "init fixture")
    rev = git(dst, "rev-parse", "HEAD").stdout.strip()
    # passes: one round-1, one round-2, one round-1 feature with a real sub-gate pass
    for fid in ("MG-005", "MG-140", "MG-063"):
        log = dst / ".autonomy" / "evidence" / fid / "run1" / "test-release.log"
        log.parent.mkdir(parents=True)
        log.write_bytes(b"100% tests passed, 0 tests failed\n")
        f = next(x for x in feats if x["id"] == fid)
        f.update(state="pass", source_revision=rev, checks=[{
            "name": "test-release", "command": "ctest --preset windows-msvc-release", "exit_code": 0,
            "log": log.relative_to(dst).as_posix(), "log_sha256": sha(log), "kind": "native-windows",
            "run_id": "run1", "tests": None}])
    real = dst / ".autonomy" / "evidence" / "MG-063" / "real-run" / "evidence.json"
    real.parent.mkdir(parents=True)
    real.write_text(json.dumps({"provider": "local", "model": "fixture-model"}), encoding="utf-8", newline="\n")
    feats[62]["real_validation"] = {"state": "pass", "scope": REAL_GATES["MG-063"], "note": "fixture real run",
                                    "evidence": [{"kind": "real-model", "path": real.relative_to(dst).as_posix(),
                                                  "sha256": sha(real)}]}
    (dst / ".autonomy" / "ledger.json").write_text(json.dumps(ledger, indent=1), encoding="utf-8", newline="\n")
    git(dst, "add", "-A")
    git(dst, "commit", "-q", "-m", "record fixture gates")


class FinalReconcileTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.base = Path(tempfile.mkdtemp(prefix="mg_final_rec_base_"))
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

    # helpers ----------------------------------------------------------------------------------------------------
    def f(self, fid):
        return next(x for x in self.d["features"] if x["id"] == fid)

    def save(self):
        self.ledger_path.write_text(json.dumps(self.d, indent=1), encoding="utf-8", newline="\n")

    def run_tool(self, *args):
        return call_tool(*args, "--root", str(self.repo))

    def verify(self, *extra):
        self.save()
        return self.run_tool("verify", *extra)

    def assertRejected(self, rule, fid, *needles):
        r = self.verify()
        out = r.stdout + r.stderr
        self.assertEqual(r.returncode, 1, out)
        self.assertIn("final reconciliation: fail", out)
        line = next((ln for ln in out.splitlines() if f"[{rule}]" in ln and fid in ln), None)
        self.assertIsNotNone(line, f"expected [{rule}] finding for {fid}:\n{out}")
        for n in needles:
            self.assertIn(n, line)

    def edit(self, rel, old, new, count=1):
        p = self.repo / rel
        s = p.read_text(encoding="utf-8")
        self.assertIn(old, s)
        p.write_text(s.replace(old, new, count), encoding="utf-8", newline="\n")

    # baseline ---------------------------------------------------------------------------------------------------
    def test_clean_fixture_is_incomplete_and_lists_pending(self):
        r = self.verify()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("final reconciliation: incomplete", r.stdout)
        self.assertIn("301", r.stdout)
        self.assertIn("MG-301", r.stdout)  # pending listed honestly

    # US1 inventory ----------------------------------------------------------------------------------------------
    def test_round3_records_are_out_of_scope(self):
        r = self.verify()
        self.assertEqual(r.returncode, 0, r.stdout)
        self.assertIn("later records MG-302..MG-310 (9): out of scope: Round 3", r.stdout)
        self.assertNotIn("MG-305 (pending)", r.stdout)  # not listed among the in-scope features
        self.run_tool("write")
        rep = json.loads((self.repo / "docs" / "lab" / "engineering" / "release" / "final-reconciliation.json").read_text(encoding="utf-8"))
        self.assertEqual(rep["out_of_scope"]["count"], 9)
        self.assertEqual(rep["ledger_count"], 301)
        self.assertNotIn("MG-305", "\n".join(rep["next_actions"]))

    def test_round3_state_never_fails(self):
        self.f("MG-303").update(state="pass")  # no evidence, but outside the reconciliation scope
        r = self.verify()
        self.assertEqual(r.returncode, 0, r.stdout)

    def test_round3_plan_does_not_replace_round2(self):
        self.edit("docs/lab/engineering/rounds/archive/autocreator-round2.md", "#### MG-260 — Feature 260\n", "")
        self.assertRejected("R1", "MG-260")

    def test_missing_plan_heading(self):
        self.edit("docs/lab/engineering/rounds/archive/autocreator-round2.md", "#### MG-200 — Feature 200\n", "")
        self.assertRejected("R1", "MG-200")

    def test_duplicated_table_row(self):
        self.edit("docs/lab/engineering/rounds/archive/autocreator-round2.md", "| MG-150 | Phase | Feature 150 | pending |\n",
                  "| MG-150 | Phase | Feature 150 | pending |\n| MG-150 | Phase | Feature 150 | pending |\n")
        self.assertRejected("R1", "MG-150")

    def test_missing_round1_heading(self):
        self.edit("docs/lab/engineering/rounds/archive/autocreator-round1.md", "#### MG-042 — Feature 42\n", "")
        self.assertRejected("R1", "MG-042")

    def test_ledger_missing_id(self):
        self.d["features"] = [x for x in self.d["features"] if x["id"] != "MG-222"]
        self.assertRejected("R2", "MG-222")

    def test_ledger_duplicate_id(self):
        self.d["features"].insert(230, dict(self.f("MG-230")))
        self.assertRejected("R2", "MG-230")

    def test_ledger_out_of_order(self):
        fs = self.d["features"]
        fs[159], fs[160] = fs[160], fs[159]
        self.assertRejected("R2", "MG-160")

    def test_ledger_name_mismatch(self):
        self.f("MG-210")["name"] = "Something else"
        self.assertRejected("R2", "MG-210", "name")

    def test_round2_spec_dir_missing_for_blocked(self):
        shutil.rmtree(self.repo / "specs" / "250-mg-250-feature-250")
        self.f("MG-250").update(state="blocked", blocker="fixture blocker")
        self.assertRejected("R3", "MG-250")

    def test_round2_spec_dir_duplicated(self):
        shutil.copytree(self.repo / "specs" / "251-mg-251-feature-251", self.repo / "specs" / "251-mg-251-other")
        self.assertRejected("R3", "MG-251")

    # US2 evidence -----------------------------------------------------------------------------------------------
    def test_pass_without_checks(self):
        self.f("MG-140")["checks"] = []
        self.assertRejected("R4", "MG-140", "no checks")

    def test_pass_without_native_check(self):
        self.f("MG-140")["checks"][0]["kind"] = "mock"
        self.assertRejected("R4", "MG-140", "native")

    def test_nonzero_exit(self):
        self.f("MG-140")["checks"][0]["exit_code"] = 1
        self.assertRejected("R4", "MG-140", "exit")

    def test_missing_log(self):
        (self.repo / self.f("MG-140")["checks"][0]["log"]).unlink()
        self.assertRejected("R4", "MG-140", "missing")

    def test_changed_log(self):
        (self.repo / self.f("MG-005")["checks"][0]["log"]).write_bytes(b"edited after the gate\n")
        self.assertRejected("R4", "MG-005", "digest")

    def test_unknown_revision_round2(self):
        self.f("MG-140")["source_revision"] = "0123456789abcdef0123456789abcdef01234567"
        self.assertRejected("R4", "MG-140", "revision")

    def test_round1_revision_outside_history_is_reported_not_failed(self):
        # round-1 records are frozen and predate the current history root; the digest baseline protects them
        self.f("MG-005")["source_revision"] = "0123456789abcdef0123456789abcdef01234567"
        r = self.verify()
        self.assertEqual(r.returncode, 0, r.stdout)
        self.assertIn("round-1 revisions outside history=1", r.stdout)

    def test_round1_bad_log_still_fails(self):
        self.f("MG-005")["source_revision"] = "0123456789abcdef0123456789abcdef01234567"
        self.f("MG-005")["checks"][0]["exit_code"] = 3
        self.assertRejected("R4", "MG-005", "exit")

    def test_pending_feature_without_spec_dir_is_next_action(self):
        shutil.rmtree(self.repo / "specs" / "299-mg-299-feature-299")
        r = self.verify()
        self.assertEqual(r.returncode, 0, r.stdout)
        self.assertRegex(r.stdout, r"MG-299 .*no spec directory")

    def test_passed_feature_without_spec_dir(self):
        shutil.rmtree(self.repo / "specs" / "140-mg-140-feature-140")
        self.assertRejected("R3", "MG-140")

    def test_pass_without_revision(self):
        self.f("MG-140")["source_revision"] = None
        self.assertRejected("R4", "MG-140", "revision")

    # US2 real validation ----------------------------------------------------------------------------------------
    def test_real_pass_with_mock_kind(self):
        self.f("MG-063")["real_validation"]["evidence"][0]["kind"] = "mock"
        self.assertRejected("R7", "MG-063", "mock evidence labelled real")

    def test_real_pass_with_build_kind_only(self):
        self.f("MG-063")["real_validation"]["evidence"][0]["kind"] = "native-windows"
        self.assertRejected("R7", "MG-063")

    def test_real_kind_with_mock_path(self):
        src = self.repo / self.f("MG-063")["real_validation"]["evidence"][0]["path"]
        dst = src.parent / "mock-provider-run.json"
        shutil.copy(src, dst)
        self.f("MG-063")["real_validation"]["evidence"][0]["path"] = dst.relative_to(self.repo).as_posix()
        self.assertRejected("R7", "MG-063", "mock evidence labelled real")

    def _rewrite_real(self, payload):
        ev = self.f("MG-063")["real_validation"]["evidence"][0]
        p = self.repo / ev["path"]
        p.write_text(json.dumps(payload), encoding="utf-8", newline="\n")
        ev["sha256"] = sha(p)

    def test_real_kind_with_mock_json_flag(self):
        self._rewrite_real({"provider": "local", "result": {"mock": True}})
        self.assertRejected("R7", "MG-063", "mock evidence labelled real")

    def test_real_kind_with_fake_provider(self):
        self._rewrite_real({"provider": "fake", "model": "x"})
        self.assertRejected("R7", "MG-063", "mock evidence labelled real")

    def test_mock_labelled_real_on_pending_subgate(self):
        # evidence claimed real (real kind) but marked simulated: flagged whatever the sub-gate state
        self._rewrite_real({"simulated": True})
        self.f("MG-063")["real_validation"]["state"] = "pending"
        self.assertRejected("R7", "MG-063", "mock evidence labelled real")

    def test_real_evidence_missing_file(self):
        (self.repo / self.f("MG-063")["real_validation"]["evidence"][0]["path"]).unlink()
        self.assertRejected("R5", "MG-063", "missing")

    def test_real_evidence_digest_mismatch(self):
        self.f("MG-063")["real_validation"]["evidence"][0]["sha256"] = "0" * 64
        self.assertRejected("R5", "MG-063", "digest")

    def test_real_pass_without_evidence(self):
        self.f("MG-063")["real_validation"]["evidence"] = []
        self.assertRejected("R5", "MG-063")

    def test_not_applicable_without_reason(self):
        self.f("MG-140")["real_validation"] = {"state": "not_applicable"}  # not a defined real gate: fine
        rv = self.f("MG-063")["real_validation"]
        rv.update(state="not_applicable", evidence=[], note=None)
        self.assertRejected("R6", "MG-063", "reason")

    def test_pending_subgate_is_owner_action_not_error(self):
        self.f("MG-063")["real_validation"].update(state="pending", evidence=[], note="awaiting owner run")
        r = self.verify()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"Owner: MG-063 .*pending.*awaiting owner run")

    def test_blocked_subgate_needs_note(self):
        self.f("MG-063")["real_validation"].update(state="blocked", evidence=[], note=None)
        self.assertRejected("R6", "MG-063", "owner action")

    # US3 release hold and next action ---------------------------------------------------------------------------
    def test_release_hold_and_blocked_listed(self):
        r = self.verify()
        self.assertIn("no tag, no release and no publication without the owner's separate authorization", r.stdout)
        self.assertIn("OD-4", r.stdout)
        self.assertIn("MG-010", r.stdout)
        self.assertIn("Withdrawn by owner decision.", r.stdout)
        self.assertIn("MG-135", r.stdout)

    def test_mg135_pass_rejected(self):
        self.f("MG-135").update(state="pass", blocker=None, checks=self.f("MG-140")["checks"],
                                source_revision=self.f("MG-140")["source_revision"])
        self.assertRejected("R8", "MG-135", "release")

    def test_blocked_without_blocker_text(self):
        self.f("MG-010")["blocker"] = None
        self.assertRejected("R8", "MG-010", "blocker")

    def test_tag_present_rejected(self):
        git(self.repo, "tag", "v9.9.9")
        self.assertRejected("R8", "v9.9.9", "tag")

    def test_require_complete_fails_while_pending(self):
        r = self.verify("--require-complete")
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("final reconciliation: incomplete", r.stdout)

    def test_require_complete_passes_when_everything_landed(self):
        donor = self.f("MG-140")
        for x in self.d["features"]:
            if x["state"] == "pending":
                x.update(state="pass", checks=donor["checks"], source_revision=donor["source_revision"])
                if x["real_validation"]["state"] == "pending":
                    x["real_validation"]["note"] = "owner decision recorded"
        r = self.verify("--require-complete")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("final reconciliation: complete", r.stdout)

    def test_next_actions_cover_pending_features(self):
        self.save()
        r = self.run_tool("write")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        rep = json.loads((self.repo / "docs" / "lab" / "engineering" / "release" / "final-reconciliation.json").read_text(encoding="utf-8"))
        text = "\n".join(rep["next_actions"])
        pending = [x["id"] for x in self.d["features"] if x["state"] == "pending" and int(x["id"][3:]) <= 301]
        self.assertEqual(len(pending), 296)
        for fid in pending:
            self.assertIn(fid, text)
        self.assertEqual(rep["result"], "incomplete")
        self.assertEqual(rep["plan_count"], 301)
        self.assertEqual(rep["ledger_count"], 301)

    def test_write_commit_check_and_stale(self):
        self.save()
        self.assertEqual(self.run_tool("write").returncode, 0)
        git(self.repo, "add", "-A")
        git(self.repo, "commit", "-q", "-m", "docs: final reconciliation report")
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("final reconciliation report: OK", r.stdout)
        self.f("MG-141")["state"] = "blocked"
        self.f("MG-141")["blocker"] = "new blocker"
        self.save()
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("STALE", r.stdout)

    def test_check_scans_commits_after_report(self):
        self.save()
        self.run_tool("write")
        git(self.repo, "add", "-A")
        git(self.repo, "commit", "-q", "-m", "docs: report")
        (self.repo / "x.txt").write_text("x\n", encoding="utf-8")
        git(self.repo, "add", "-A")
        git(self.repo, "commit", "-q", "-m", "chore: x\n\n" + TRAILER)
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("[R9]", r.stdout)

    def test_check_without_report(self):
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 1)
        self.assertIn("STALE", r.stdout)

    # US4 history ------------------------------------------------------------------------------------------------
    def _commit(self, msg):
        (self.repo / "y.txt").write_text(msg, encoding="utf-8")
        git(self.repo, "add", "-A")
        git(self.repo, "commit", "-q", "-m", msg)
        return git(self.repo, "rev-parse", "--short=10", "HEAD").stdout.strip()

    def test_attribution_trailer_rejected(self):
        short = self._commit("feat: thing\n\n" + TRAILER)
        self.assertRejected("R9", short[:7], "attribution")

    def test_forbidden_wording_rejected(self):
        short = self._commit(f"docs: mention {WORDING} here")
        self.assertRejected("R9", short[:7], "wording")

    def test_history_summary_counts(self):
        r = self.verify()
        self.assertRegex(r.stdout, r"commits: 2\b")

    def test_report_makes_no_quality_claim(self):
        self.save()
        self.run_tool("write")
        md = (self.repo / "docs" / "lab" / "engineering" / "release" / "final-reconciliation.md").read_text(encoding="utf-8")
        self.assertIn("no claim about musical quality", md)
        self.assertNotRegex(md.lower(), r"\b(good|great|excellent|high[- ]quality) music\b")
        self.assertIn("no tag, no release and no publication without the owner's separate authorization", md)

    # error paths ------------------------------------------------------------------------------------------------
    def test_unreadable_ledger(self):
        self.ledger_path.write_text("{not json", encoding="utf-8")
        r = self.run_tool("verify")
        self.assertEqual(r.returncode, 2)
        self.assertIn("ledger", (r.stdout + r.stderr).lower())

    def test_missing_plan(self):
        (self.repo / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round2.md").unlink()
        r = self.run_tool("verify")
        self.assertEqual(r.returncode, 2)
        self.assertIn("autocreator-round2.md", r.stdout + r.stderr)

    # FR-009 static policy ----------------------------------------------------------------------------------------
    def test_tool_is_offline_and_never_publishes(self):
        src = TOOL.read_text(encoding="utf-8")
        self.assertNotRegex(src, re.compile(r"^\s*(import|from)\s+(socket|urllib|http|ssl|ftplib|smtplib)\b", re.M))
        for word in ('"push"', '"tag"', '"release"', '"gh"', '"upload"'):
            self.assertNotIn(word, src)
        self.assertNotIn("claude-" + "api.txt", src)
        self.assertFalse(re.search(r"\bpat" + r"ent\b", src, re.I))


if __name__ == "__main__":
    unittest.main(verbosity=2)
