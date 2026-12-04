"""Wording notes (owner 2026-12-04, process speed-up item 4): a spec.md/plan.md edit after the gated revision passes the
stale-evidence rule only when the FR-/SC- id set is unchanged and `ledger.py wording` pinned the current blob hashes.

Runs ledger.py's functions in-process against a private temporary git repository (ROOT and LEDGER are pointed there),
so the real repository and ledger are never touched.
"""
import json
import shutil
import subprocess
import sys
import tempfile
import types
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "scripts"))
import ledger as L  # noqa: E402

SPEC = """# Feature spec

- **FR-001**: The system MUST validate the score.
- **FR-002**: The system MUST report each problem.
- **SC-001**: Every fixture passes.
"""
PLAN = "# Plan\n\nImplements FR-001 and FR-002.\n"
SP = "specs/999-mg-999-wording-fixture"


def git(cwd: Path, *args: str) -> str:
    p = subprocess.run(["git", "-c", "user.name=fixture", "-c", "user.email=fixture@invalid", "-c", "core.autocrlf=false",
                        *args], cwd=cwd, capture_output=True, text=True, check=True)
    return p.stdout.strip()


class WordingNoteTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.repo = self.tmp / "repo"
        sp = self.repo / SP
        (sp / "checklists").mkdir(parents=True)
        (sp / "spec.md").write_text(SPEC, encoding="utf-8", newline="\n")
        (sp / "plan.md").write_text(PLAN, encoding="utf-8", newline="\n")
        (sp / "tasks.md").write_text("- [x] T001 done\n", encoding="utf-8", newline="\n")
        (sp / "checklists" / "requirements.md").write_text("- [x] CHK001 ok\n", encoding="utf-8", newline="\n")
        git(self.repo, "init", "-q")
        git(self.repo, "config", "core.autocrlf", "false")
        git(self.repo, "add", "-A")
        git(self.repo, "commit", "-q", "-m", "gated")
        self.rev = git(self.repo, "rev-parse", "HEAD")
        self.ledger = self.tmp / "ledger.json"
        self.feature = {"id": "MG-999", "state": "pass", "source_revision": self.rev, "spec_path": SP,
                        "checks": [], "evidence": []}
        self.ledger.write_text(json.dumps({"features": [self.feature]}), encoding="utf-8")
        self._saved = (L.ROOT, L.LEDGER)
        L.ROOT, L.LEDGER = self.repo, self.ledger

    def tearDown(self):
        L.ROOT, L.LEDGER = self._saved
        shutil.rmtree(self.tmp, ignore_errors=True)

    # helpers
    def edit(self, doc: str, text: str, commit: bool = True):
        (self.repo / SP / doc).write_text(text, encoding="utf-8", newline="\n")
        if commit:
            git(self.repo, "commit", "-q", "-am", f"edit {doc}")

    def stale_errors(self) -> list:
        f = json.loads(self.ledger.read_text(encoding="utf-8"))["features"][0]
        return [e for e in L.round2_rules(f, True) if "stale evidence" in e]

    def wording(self, note: str = "typo fixes only") -> int:
        return L.cmd_wording(types.SimpleNamespace(id="MG-999", note=note))

    # cases
    def test_unchanged_spec_is_not_stale(self):
        self.assertEqual(self.stale_errors(), [])

    def test_wording_edit_without_note_is_stale(self):
        self.edit("spec.md", SPEC.replace("report each problem", "report every problem"))
        errs = self.stale_errors()
        self.assertEqual(len(errs), 1)
        self.assertIn("ledger.py wording", errs[0])

    def test_wording_edit_with_note_is_accepted(self):
        self.edit("spec.md", SPEC.replace("report each problem", "report every problem"))
        self.edit("plan.md", PLAN + "\nClarified wording.\n")
        self.assertEqual(self.wording(), 0)
        f = json.loads(self.ledger.read_text(encoding="utf-8"))["features"][0]
        self.assertEqual(f["wording_note"]["note"], "typo fixes only")
        self.assertEqual(f["wording_note"]["source_revision"], self.rev)
        self.assertEqual(set(f["wording_note"]["blobs"]), {"spec.md", "plan.md"})
        self.assertEqual(self.stale_errors(), [])

    def test_note_before_commit_matches_committed_blob(self):
        self.edit("spec.md", SPEC.replace("validate the score", "validate the whole score"), commit=False)
        self.assertEqual(self.wording(), 0)
        git(self.repo, "commit", "-q", "-am", "wording with its note")
        self.assertEqual(self.stale_errors(), [])

    def test_id_set_change_is_refused(self):
        self.edit("spec.md", SPEC + "- **FR-003**: The system MUST log each run.\n")
        self.assertEqual(self.wording(), 1)
        self.assertNotIn("wording_note", json.loads(self.ledger.read_text(encoding="utf-8"))["features"][0])
        errs = self.stale_errors()
        self.assertEqual(len(errs), 1)

    def test_removed_id_is_refused_even_with_a_stored_note(self):
        self.edit("spec.md", SPEC.replace("report each problem", "report every problem"))
        self.assertEqual(self.wording(), 0)
        d = json.loads(self.ledger.read_text(encoding="utf-8"))
        self.edit("spec.md", SPEC.replace("- **SC-001**: Every fixture passes.\n", ""))
        # forge a note that matches the new hashes: the id-set rule must still refuse
        d["features"][0]["wording_note"]["blobs"]["spec.md"] = L.doc_blob(f"{SP}/spec.md")
        self.ledger.write_text(json.dumps(d), encoding="utf-8")
        errs = self.stale_errors()
        self.assertEqual(len(errs), 1)
        self.assertIn("removed SC-001", errs[0])

    def test_edit_after_note_is_refused(self):
        self.edit("spec.md", SPEC.replace("report each problem", "report every problem"))
        self.assertEqual(self.wording(), 0)
        self.edit("spec.md", SPEC.replace("report each problem", "report all problems"))
        errs = self.stale_errors()
        self.assertEqual(len(errs), 1)
        self.assertIn("edited after the wording note", errs[0])
        self.assertEqual(self.wording("second wording pass"), 0)  # a new note accepts it again
        self.assertEqual(self.stale_errors(), [])

    def test_plan_edit_after_note_is_refused(self):
        self.edit("plan.md", PLAN + "\nClarified.\n")
        self.assertEqual(self.wording(), 0)
        self.edit("plan.md", PLAN + "\nClarified again.\n")
        self.assertIn("plan.md was edited after the wording note", self.stale_errors()[0])

    def test_note_for_another_revision_is_refused(self):
        self.edit("spec.md", SPEC.replace("report each problem", "report every problem"))
        self.assertEqual(self.wording(), 0)
        d = json.loads(self.ledger.read_text(encoding="utf-8"))
        d["features"][0]["wording_note"]["source_revision"] = "0" * 40
        self.ledger.write_text(json.dumps(d), encoding="utf-8")
        self.assertIn("not " + self.rev[:10], self.stale_errors()[0])

    def test_wording_requires_a_gated_revision(self):
        d = json.loads(self.ledger.read_text(encoding="utf-8"))
        d["features"][0]["source_revision"] = None
        self.ledger.write_text(json.dumps(d), encoding="utf-8")
        self.assertEqual(self.wording(), 1)


if __name__ == "__main__":
    unittest.main(verbosity=2)
