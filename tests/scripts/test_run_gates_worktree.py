"""Gate worktree mode of scripts/run-gates.ps1 (owner 2026-12-04, process speed-up item 1).

Runs the real script against a private temporary git repository (the script is copied into it; no build tool runs:
only the `pass-probe` / `fail-probe` steps). Checks: a persistent detached gate worktree pinned at -Commit (default the
current main), evidence mirrored into the main checkout with the pinned commit as source_revision, refusal to move a
worktree that has tracked changes, -Resume against the run's pinned commit after main moved on, and -Resume reusing
the run's recorded step list (never the default list; a different -Steps is refused).
Also: the gate ctest steps rerun failures once (--repeat until-pass:2) and known-flaky.txt lists the tests that passed
only on the rerun (flaky-probe step), next to the step logs and mirrored with them.
"""
import hashlib
import json
import shutil
import subprocess
import tempfile
import time
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
SCRIPT = REPO / "scripts" / "run-gates.ps1"


def git(cwd: Path, *args: str) -> str:
    p = subprocess.run(["git", "-c", "user.name=fixture", "-c", "user.email=fixture@invalid", *args],
                       cwd=cwd, capture_output=True, text=True, check=True)
    return p.stdout.strip()


class RunGatesWorktreeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which("powershell"):
            raise unittest.SkipTest("powershell not available")

    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.main = self.tmp / "main"
        (self.main / "scripts").mkdir(parents=True)
        shutil.copy(SCRIPT, self.main / "scripts" / "run-gates.ps1")
        (self.main / ".gitignore").write_text(".claude/worktrees/\n", encoding="utf-8")
        (self.main / "file.txt").write_text("one\n", encoding="utf-8")
        git(self.main, "init", "-q", "-b", "main")
        git(self.main, "add", "-A")
        git(self.main, "commit", "-q", "-m", "c1")
        self.c1 = git(self.main, "rev-parse", "HEAD")
        self.commit_main("two\n", "c2")
        self.c2 = git(self.main, "rev-parse", "HEAD")
        self.gate = self.main / ".claude" / "worktrees" / "gate"

    def tearDown(self):
        subprocess.run(["git", "worktree", "remove", "--force", str(self.gate)], cwd=self.main, capture_output=True)
        shutil.rmtree(self.tmp, ignore_errors=True)

    def commit_main(self, text: str, msg: str):
        (self.main / "file.txt").write_text(text, encoding="utf-8")
        git(self.main, "commit", "-q", "-am", msg)

    def gates(self, *args: str) -> subprocess.CompletedProcess:
        return subprocess.run(["powershell", "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File",
                               str(self.main / "scripts" / "run-gates.ps1"), "-Feature", "MG-999", *args],
                              cwd=self.main, capture_output=True, text=True, timeout=300)

    def runs(self) -> list:
        d = self.main / ".autonomy" / "evidence" / "MG-999"
        return sorted(p.name for p in d.iterdir()) if d.is_dir() else []

    def manifest(self, run: str) -> dict:
        return json.loads((self.main / ".autonomy" / "evidence" / "MG-999" / run / "manifest.json")
                          .read_text(encoding="utf-8-sig"))

    def test_pinned_commit_evidence_in_main_and_default_main_head(self):
        r = self.gates("-GateWorktree", "-Commit", self.c1[:10], "-Steps", "pass-probe")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(git(self.gate, "rev-parse", "HEAD"), self.c1)
        self.assertEqual(git(self.gate, "rev-parse", "--abbrev-ref", "HEAD"), "HEAD")  # detached
        [run] = self.runs()
        m = self.manifest(run)
        self.assertEqual(m["source_revision"], self.c1)
        self.assertIs(m["worktree_dirty"], False)
        self.assertEqual(m["gate_worktree"], ".claude/worktrees/gate")
        step = m["steps"][0]
        log = self.main / step["log"]  # same relative path in the main checkout as in the gate worktree
        self.assertTrue(log.is_file(), step["log"])
        self.assertEqual(hashlib.sha256(log.read_bytes()).hexdigest(), step["log_sha256"])
        self.assertIn("ledger.py record MG-999 .autonomy/evidence/MG-999/", r.stdout)
        # main is untouched (still at c2 on branch main); the gate worktree is reused at main's HEAD by default
        self.assertEqual(git(self.main, "rev-parse", "HEAD"), self.c2)
        marker = self.gate / "build-tree-marker.txt"  # untracked build output survives the re-pin
        marker.write_text("incremental\n", encoding="utf-8")
        # run ids have one-second resolution: start the second run in a later second so it gets its own folder
        time.sleep(1.1)
        r = self.gates("-GateWorktree", "-Steps", "pass-probe")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(git(self.gate, "rev-parse", "HEAD"), self.c2)
        self.assertTrue(marker.is_file())
        self.assertEqual(sorted(self.manifest(x)["source_revision"] for x in self.runs()), sorted([self.c1, self.c2]))

    def test_refuses_to_move_a_worktree_with_tracked_changes(self):
        self.assertEqual(self.gates("-GateWorktree", "-Steps", "pass-probe").returncode, 0)
        (self.gate / "file.txt").write_text("local edit\n", encoding="utf-8")
        r = self.gates("-Commit", self.c1, "-Steps", "pass-probe")
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("tracked changes", r.stdout + r.stderr)
        self.assertEqual(git(self.gate, "rev-parse", "HEAD"), self.c2)

    def test_resume_uses_the_runs_pinned_commit_after_main_moved(self):
        r = self.gates("-GateWorktree", "-Steps", "pass-probe,fail-probe")
        self.assertEqual(r.returncode, 7, r.stdout + r.stderr)
        self.assertIn("-Resume", r.stdout)
        [run] = self.runs()
        self.commit_main("three\n", "c3")  # main moves on while the failed gate is investigated
        r = self.gates("-GateWorktree", "-Resume", run)  # no -Steps: the run's own list, not the default list
        self.assertEqual(r.returncode, 7, r.stdout + r.stderr)
        self.assertIn("[skip] pass-probe", r.stdout)
        self.assertIn("[run ] cmd /c exit 7", r.stdout)
        self.assertNotIn("cmake", r.stdout)
        self.assertEqual(git(self.gate, "rev-parse", "HEAD"), self.c2)
        self.assertEqual(self.manifest(run)["source_revision"], self.c2)
        self.assertEqual(self.manifest(run)["requested_steps"], ["pass-probe", "fail-probe"])
        r = self.gates("-Commit", "main", "-Resume", run)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("Resume refused", r.stdout + r.stderr)

    def test_classic_resume_reuses_the_recorded_step_list(self):
        r = self.gates("-Steps", "pass-probe,fail-probe")
        self.assertEqual(r.returncode, 7, r.stdout + r.stderr)
        [run] = self.runs()
        r = self.gates("-Resume", run)
        self.assertEqual(r.returncode, 7, r.stdout + r.stderr)
        self.assertIn(f"[resume] run {run} steps: pass-probe,fail-probe", r.stdout)
        self.assertIn("[skip] pass-probe", r.stdout)
        self.assertNotIn("cmake", r.stdout)  # the default list (configure, builds, tests) never runs
        r = self.gates("-Resume", run, "-Steps", "pass-probe")
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("was started with steps 'pass-probe,fail-probe'", r.stdout + r.stderr)
        r = self.gates("-Resume", run, "-Steps", "pass-probe,fail-probe")  # the same list is accepted
        self.assertEqual(r.returncode, 7, r.stdout + r.stderr)
        # an older manifest without requested_steps resumes with the steps it recorded
        mp = self.main / ".autonomy" / "evidence" / "MG-999" / run / "manifest.json"
        m = json.loads(mp.read_text(encoding="utf-8-sig"))
        del m["requested_steps"]
        mp.write_text(json.dumps(m), encoding="utf-8")
        r = self.gates("-Resume", run)
        self.assertEqual(r.returncode, 7, r.stdout + r.stderr)
        self.assertIn("[skip] pass-probe", r.stdout)
        self.assertNotIn("cmake", r.stdout)

    def test_ctest_steps_rerun_failures_once(self):
        # Owner 2026-12-04: every gate ctest step reruns a failure once (--repeat until-pass:2).
        text = SCRIPT.read_text(encoding="utf-8")
        for preset in ("windows-msvc-debug", "windows-msvc-release", "windows-msvc-core-debug",
                       "windows-msvc-core-release"):
            self.assertIn(f"@('ctest', '--preset', '{preset}', '--repeat', 'until-pass:2')", text)

    def test_known_flaky_list_written_and_mirrored(self):
        r = self.gates("-GateWorktree", "-Steps", "pass-probe,flaky-probe")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)  # a pass on the rerun counts as passed
        self.assertIn("[flaky] probe.flaky", r.stdout)
        [run] = self.runs()
        for root in (self.main, self.gate):  # next to the step logs, mirrored into the main checkout
            flaky = root / ".autonomy" / "evidence" / "MG-999" / run / "known-flaky.txt"
            self.assertEqual(flaky.read_text(encoding="utf-8"), "probe.flaky\n")
        m = self.manifest(run)
        self.assertEqual(sorted(m), sorted(["feature", "run_id", "source_revision", "worktree_dirty", "kind",
                                            "environment", "requested_steps", "steps", "gate_worktree"]))
        r = self.gates("-Steps", "pass-probe")  # no test step: no list written
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertNotIn("[flaky]", r.stdout)

    def test_unknown_commit_is_refused(self):
        r = self.gates("-Commit", "no-such-rev", "-Steps", "pass-probe")
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("is not a commit", r.stdout + r.stderr)
        self.assertFalse(self.gate.exists())


if __name__ == "__main__":
    unittest.main(verbosity=2)
