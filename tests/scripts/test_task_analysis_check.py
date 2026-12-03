"""MG-303: negative tests for scripts/task_analysis_check.py (written before the checker and the document).

Each test mutates a copy of docs/lab/engineering/rounds/round3/ux/task-analysis.md and expects a named ERROR; the committed document
must pass against the committed MG-302 inventory. No Qt, no network.
"""
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "task_analysis_check.py"
DOC = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux" / "task-analysis.md"


class TaskAnalysisCheckTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.text = DOC.read_text(encoding="utf-8")
        cls.tmp = Path(tempfile.mkdtemp(prefix="mg_task_"))

    def run_doc(self, text):
        p = self.tmp / f"{self._testMethodName}.md"
        p.write_text(text, encoding="utf-8")
        return subprocess.run([sys.executable, "-I", str(TOOL), "--doc", str(p)], cwd=ROOT,
                              capture_output=True, text=True, timeout=60)

    def assertFails(self, text, needle):
        self.assertNotEqual(text, self.text, "mutation did not change the document")
        r = self.run_doc(text)
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn(needle, r.stdout)

    def sub_row(self, row_id, cell, value, count=1):
        """Replace cell `cell` (0-based) of the first `count` table rows whose first cell is row_id."""
        lines, done = self.text.split("\n"), 0
        for i, ln in enumerate(lines):
            if done < count and ln.startswith(f"| {row_id} |"):
                cells = ln.strip().strip("|").split("|")
                cells[cell] = f" {value} "
                lines[i] = "|" + "|".join(cells) + "|"
                done += 1
        return "\n".join(lines)

    def test_committed_document_passes(self):
        r = subprocess.run([sys.executable, "-I", str(TOOL)], cwd=ROOT, capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("OK: 6 journeys", r.stdout)

    def test_unknown_reference(self):
        self.assertFails(self.text.replace("`action:actionCompose`", "`action:actionInvented`", 1), "action:actionInvented")

    def test_step_without_reference(self):
        self.assertFails(self.sub_row("N1", 2, "the compose command"), "no inventory reference")

    def test_step_ids_not_consecutive(self):
        self.assertFails(self.text.replace("| N2 |", "| N9 |", 1), "consecutive")

    def test_diagram_missing_node(self):
        t = re.sub(r"^\s*N1[\[\(\{].*$\n", "", self.text, count=1, flags=re.M)
        self.assertFails(t, "missing from diagram")

    def test_extra_diagram_node(self):
        t = self.text.replace("```mermaid\nflowchart TD\n", "```mermaid\nflowchart TD\n    N99[extra]\n", 1)
        self.assertFails(t, "N99")

    def test_summary_mismatch(self):
        self.assertFails(self.sub_row("J1", 1, "99"), "summary")

    def test_invalid_who(self):
        self.assertFails(self.sub_row("F1", 3, "everyone"), "who")

    def test_invalid_method(self):
        self.assertFails(self.sub_row("E1", 3, "telepathy"), "method")

    def test_addressed_by_out_of_range(self):
        self.assertFails(self.sub_row("F1", 5, "MG-100"), "addressed by")

    def test_journey_missing(self):
        self.assertFails(self.text.replace("## J6 Export", "## X6 Export", 1), "J6")

    def test_verdict_inconsistent(self):
        lines = self.text.split("\n")
        start = next(i for i, ln in enumerate(lines) if ln.startswith("## Round 3 targets"))
        for i in range(start, len(lines)):
            if lines[i].startswith("| ") and lines[i].rstrip().endswith("| met |"):
                lines[i] = lines[i].rstrip()[: -len("| met |")] + "| not met |"
                break
            if lines[i].startswith("| ") and lines[i].rstrip().endswith("| not met |"):
                lines[i] = lines[i].rstrip()[: -len("| not met |")] + "| met |"
                break
        self.assertFails("\n".join(lines), "verdict")

    def test_novices_must_be_affected_somewhere(self):
        t = re.sub(r"\| (novice|both) \|", "| experienced |", self.text)
        self.assertFails(t, "novice")


if __name__ == "__main__":
    unittest.main()
