"""MG-142: the CI evidence recorder accepts only completed, successful runs of the gated commit (written first)."""
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "ci_evidence.py"
SHA = "a" * 40


def run_json(**over):
    d = {"databaseId": 123456, "headSha": SHA, "status": "completed", "conclusion": "success",
         "workflowName": "windows-ci", "url": "https://github.com/example/repo/actions/runs/123456",
         "jobs": [{"name": "build-test", "conclusion": "success",
                   "steps": [{"name": "Build Debug", "conclusion": "success"}, {"name": "Test Debug (headless)", "conclusion": "success"}]}]}
    d.update(over)
    return d


class CiEvidenceTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg_ci_"))

    def record(self, data, commit=SHA, raw=None):
        src = self.tmp / "run.json"
        src.write_text(raw if raw is not None else json.dumps(data), encoding="utf-8")
        return subprocess.run([sys.executable, "-I", str(TOOL), "record", "--run", "123456", "--commit", commit,
                               "--from-json", str(src), "--out", str(self.tmp)], capture_output=True, text=True)

    def test_success_writes_evidence(self):
        r = self.record(run_json())
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        ev = json.loads((self.tmp / "ci-run-123456.json").read_text(encoding="utf-8"))
        self.assertEqual(ev["schema"], "midigenesis.ci-run-evidence")
        self.assertEqual(ev["run_id"], 123456)
        self.assertEqual(ev["head_sha"], SHA)
        self.assertEqual(ev["conclusion"], "success")
        self.assertEqual(len(ev["steps"]), 2)
        self.assertEqual(len(ev["raw_sha256"]), 64)

    def test_refuses_in_progress(self):
        r = self.record(run_json(status="in_progress", conclusion=""))
        self.assertEqual(r.returncode, 1)
        self.assertIn("REFUSED in_progress", r.stdout)

    def test_refuses_failure_and_cancelled(self):
        for c in ("failure", "cancelled"):
            r = self.record(run_json(conclusion=c))
            self.assertEqual(r.returncode, 1, c)
            self.assertIn("REFUSED not_success", r.stdout)

    def test_refuses_commit_mismatch(self):
        r = self.record(run_json(), commit="b" * 40)
        self.assertEqual(r.returncode, 1)
        self.assertIn("REFUSED commit_mismatch", r.stdout)
        self.assertFalse((self.tmp / "ci-run-123456.json").exists())

    def test_malformed_input(self):
        r = self.record(None, raw="{not json")
        self.assertEqual(r.returncode, 2)


if __name__ == "__main__":
    unittest.main()
