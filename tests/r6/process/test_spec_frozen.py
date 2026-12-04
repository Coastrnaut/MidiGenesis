"""MG-652 governance.r6_spec_frozen_at_gate: a gated spec stays byte-identical; amendments go into referenced files."""
import json
import subprocess
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import planted as P  # noqa: E402


class Frozen(unittest.TestCase):
    def setUp(self):
        self.r, self.sp, self.rev = P.gated_repo("MG-700")

    def tearDown(self):
        self.r.close()

    def notes(self, notes):
        led = json.loads((self.r.path / ".autonomy/ledger.json").read_text(encoding="utf-8"))
        led["features"][0]["notes"] = notes
        self.r.ledger(led["features"])

    def frozen(self, *extra):
        return self.r.run("premerge_check.py", "frozen", "--repo", str(self.r.path), "--from", "1", *extra)

    def test_untouched_gated_spec_passes(self):
        self.assertEqual(self.frozen().returncode, 0)

    def test_edit_of_gated_spec_fails(self):
        self.r.write(f"{self.sp}/spec.md", "# MG-700\n\n- **FR-001**: changed after the gate.\n")
        self.r.commit("edit")
        res = self.frozen()
        self.assertEqual(res.returncode, 1)
        self.assertIn(f"FROZEN-DRIFT MG-700 {self.sp}/spec.md", res.stdout)

    def test_edit_of_tasks_or_new_file_fails(self):
        self.r.write(f"{self.sp}/tasks.md", "- [x] T001 done\n- [x] T002 later\n")
        self.r.write(f"{self.sp}/notes.md", "x\n")
        self.r.commit("edit")
        res = self.frozen()
        self.assertEqual(res.returncode, 1)
        self.assertIn(f"FROZEN-DRIFT MG-700 {self.sp}/tasks.md", res.stdout)
        self.assertIn(f"FROZEN-DRIFT MG-700 {self.sp}/notes.md", res.stdout)

    def test_referenced_amendment_passes(self):
        self.r.write(f"{self.sp}/amendments/001.md", "# Amendment 001\n\nowner addendum\n")
        self.notes(["amendment specs/700-mg-700-planted/amendments/001.md: owner addendum 2026-12-04"])
        self.r.commit("amend")
        res = self.frozen()
        self.assertEqual(res.returncode, 0, res.stdout)

    def test_unreferenced_amendment_fails(self):
        self.r.write(f"{self.sp}/amendments/001.md", "# Amendment 001\n")
        self.r.commit("amend")
        res = self.frozen()
        self.assertEqual(res.returncode, 1)
        self.assertIn(f"AMENDMENT-UNREFERENCED MG-700 {self.sp}/amendments/001.md", res.stdout)

    def test_badly_named_amendment_is_drift(self):
        self.r.write(f"{self.sp}/amendments/1.md", "x\n")
        self.notes(["amendments/1.md"])
        self.r.commit("amend")
        res = self.frozen()
        self.assertEqual(res.returncode, 1)
        self.assertIn("FROZEN-DRIFT MG-700", res.stdout)

    def test_pass_without_revision(self):
        led = json.loads((self.r.path / ".autonomy/ledger.json").read_text(encoding="utf-8"))
        led["features"][0]["source_revision"] = None
        self.r.ledger(led["features"])
        self.r.commit("ledger")
        res = self.frozen()
        self.assertEqual(res.returncode, 1)
        self.assertIn("NO-REVISION MG-700", res.stdout)

    def test_default_range_is_round6(self):
        r, sp, rev = P.gated_repo("MG-600")  # a Round 5 feature: historical drift is informational by default
        try:
            r.write(f"{sp}/spec.md", "changed\n")
            r.commit("edit")
            self.assertEqual(r.run("premerge_check.py", "frozen", "--repo", str(r.path)).returncode, 0)
            res = r.run("premerge_check.py", "frozen", "--repo", str(r.path), "--all")
            self.assertEqual(res.returncode, 1)
            self.assertIn("FROZEN-DRIFT MG-600", res.stdout)
        finally:
            r.close()

    def test_lint_reports_frozen_drift(self):
        # ledger.py lint uses the same function; exercised on the repository in test_ledger_lint
        sys.path.insert(0, str(P.SCRIPTS))
        import premerge_check as PC
        self.r.write(f"{self.sp}/spec.md", "changed\n")
        self.r.commit("edit")
        led = json.loads((self.r.path / ".autonomy/ledger.json").read_text(encoding="utf-8"))
        codes = [f[0] for f in PC.frozen_findings(self.r.path, "HEAD", led, 644)]
        self.assertEqual(codes, ["FROZEN-DRIFT"])


class Repository(unittest.TestCase):
    def test_repository_round6_specs_frozen(self):
        res = subprocess.run([sys.executable, "-I", str(P.SCRIPTS / "premerge_check.py"), "frozen", "--ledger",
                              str(P.ROOT / ".autonomy" / "ledger.json")], cwd=P.ROOT, capture_output=True, text=True)
        self.assertEqual(res.returncode, 0, res.stdout + res.stderr)


if __name__ == "__main__":
    unittest.main()
