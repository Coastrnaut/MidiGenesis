"""MG-290: the research-backlog checker accepts the committed backlog and rejects every tested defect."""
import copy
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "research_backlog.py"
BACKLOG = ROOT / "docs" / "lab" / "engineering" / "research" / "round2-backlog.json"


class ResearchBacklogTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = Path(tempfile.mkdtemp(prefix="mg_backlog_"))
        cls.base = json.loads(BACKLOG.read_text(encoding="utf-8"))

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def setUp(self):
        self.d = copy.deepcopy(self.base)
        self.path = self.tmp / f"{self._testMethodName}.json"

    def run_check(self):
        self.path.write_text(json.dumps(self.d, indent=1), encoding="utf-8")
        return subprocess.run([sys.executable, "-I", str(TOOL), "check", "--file", str(self.path)],
                              cwd=ROOT, capture_output=True, text=True, timeout=120)

    def assertFails(self, needle):
        r = self.run_check()
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn(needle, r.stdout)

    def item(self, status=None):
        for it in self.d["items"]:
            if status is None or it["status"] == status:
                return it
        self.fail(f"no item with status {status}")

    def test_committed_backlog_passes(self):
        r = self.run_check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("research backlog: OK", r.stdout)

    def test_missing_counterevidence(self):
        it = self.item()
        it["counterevidence"] = " "
        self.assertFails(f"ERROR {it['id']}.counterevidence")

    def test_missing_evidence_file(self):
        it = self.item()
        it["evidence"][0]["path"] = "docs/no/such/file.json"
        self.assertFails("missing file docs/no/such/file.json")

    def test_unresolvable_pointer(self):
        it = self.item()
        it["evidence"] = [{"path": "docs/lab/engineering/metrics-studies/validity-study.json", "locator": "/known_groups/999/verdict"}]
        self.assertFails("does not resolve")

    def test_unregistered_source(self):
        it = self.item()
        it["sources"] = ["S000"]  # MG-583: S999 is now registered
        self.assertFails("S000 is not in the research register")

    def test_unknown_status(self):
        it = self.item()
        it["status"] = "done"
        self.assertFails("unknown status 'done'")

    def test_fixed_without_iteration(self):
        it = self.item("fixed")
        del it["iteration"]
        self.assertFails("status fixed needs 'iteration'")

    def test_holdout_is_never_evidence(self):
        it = self.item()
        it["evidence"] = [{"path": "docs/lab/engineering/protocol/prompts/holdout.json", "locator": "/prompts"}]
        self.assertFails("sealed holdout is never evidence")

    def test_tampered_after_value(self):
        it = self.d["iterations"][-1]
        it["benchmark"]["after"]["form_lookup_failures"] = 99
        self.assertFails("benchmark.after: differs from the committed report")

    def test_tampered_data_statement(self):
        self.d["iterations"][-1]["data"] = "tuning and holdout"
        self.assertFails(".data: must be exactly")


if __name__ == "__main__":
    unittest.main(verbosity=2)
