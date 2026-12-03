"""MG-310: the glossary checker detects every seeded defect class (temp copies; written before the glossary)."""
import io
import re
import shutil
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import ux_glossary_check as chk  # noqa: E402


class GlossaryTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg310_"))
        shutil.copytree(ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux", self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux")
        self.ux = self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux"
        self.g = self.ux / "glossary.md"

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def run_check(self):
        buf = io.StringIO()
        with redirect_stdout(buf):
            rc = chk.main(["--root", str(self.tmp)])
        return rc, buf.getvalue()

    def edit(self, path, old, new):
        text = path.read_text(encoding="utf-8")
        self.assertIn(old, text, f"fixture text not found: {old!r}")
        path.write_text(text.replace(old, new, 1), encoding="utf-8")

    def sub(self, path, pattern, repl):
        text = path.read_text(encoding="utf-8")
        new, n = re.subn(pattern, repl, text, count=1, flags=re.M)
        self.assertEqual(n, 1, f"pattern not found: {pattern}")
        path.write_text(new, encoding="utf-8")

    def assertFails(self, needle):
        rc, out = self.run_check()
        self.assertEqual(rc, 1, out)
        self.assertIn(needle, out)

    def test_baseline_passes(self):
        rc, out = self.run_check()
        self.assertEqual(rc, 0, out)
        self.assertIn("17/17 terms", out)

    def test_missing_term(self):
        self.sub(self.g, r"^### Branch\n[\s\S]*?(?=^### )", "")
        self.assertFails("ERROR term Branch: not defined")

    def test_missing_field(self):
        self.sub(self.g, r"(^### Role\n(?:.*\n)*?)- Not:[^\n]*\n", r"\1")
        self.assertFails("ERROR term Role: missing field 'Not'")

    def test_definition_too_long(self):
        self.sub(self.g, r"(^### Song\n(?:.*\n)*?- Definition: )", r"\1" + "very " * 45)
        self.assertFails("ERROR length Song")

    def test_avoided_word_in_definition(self):
        self.sub(self.g, r"(^### Draft\n(?:.*\n)*?- Definition: )", r"\1Each suggestion is ")
        self.assertFails("ERROR jargon Draft: definition uses avoided word 'suggestion'")

    def test_unknown_related(self):
        self.sub(self.g, r"(^### Session\n(?:.*\n)*?- Related: )", r"\1Mixer, ")
        self.assertFails("ERROR related Session: 'Mixer'")

    def test_avoided_word_in_quoted_label(self):
        p = self.ux / "information-architecture.md"
        p.write_text(p.read_text(encoding="utf-8") + '\nThe button reads "Accept suggestion".\n', encoding="utf-8")
        self.assertFails("ERROR label information-architecture.md")

    def test_avoided_word_in_discovery_path(self):
        p = self.ux / "capability-map.md"
        self.sub(p, r"(^\| `dockJobs` \|[^|]*\|[^|]*\|[^|]*\|[^|]*\| )", r"\1Jobs list; ")
        self.assertFails("ERROR label capability-map.md")

    def test_avoided_word_in_label_table(self):
        self.edit(self.ux / "information-architecture.md", "| Saved, Saving, Not saved, Save failed (MG-313 labels) |",
                  "| Saved, Syncing, Not saved, Save failed (MG-313 labels) |")
        self.assertFails("ERROR label information-architecture.md")

    def test_today_line_and_code_span_exempt(self):
        p = self.ux / "information-architecture.md"
        p.write_text(p.read_text(encoding="utf-8") + '\nToday: the dock is called "Jobs".\nIdentifier `"Jobs"` stays.\n',
                     encoding="utf-8")
        rc, out = self.run_check()
        self.assertEqual(rc, 0, out)

    def test_mapping_without_glossary_label(self):
        self.sub(self.g, r"(^## Today's labels\n(?:.*\n)*?\|---\|---\|---\|\n)", r"\1| Gizmo | Widget | no reason |\n")
        self.assertFails("ERROR mapping glossary.md")

    def test_relationship_missing_term(self):
        self.sub(self.g, r"^## Relationships\n[\s\S]*?(?=^## )", "## Relationships\n\nA song has versions.\n\n")
        self.assertFails("not mentioned in '## Relationships'")

    def test_workflow_avoided_word(self):
        self.sub(self.g, r"(^#### Workflow 1[^\n]*\n)", r"\1The agent writes a patch.\n")
        self.assertFails("ERROR workflow Workflow 1")

    def test_workflow_unknown_bold(self):
        self.sub(self.g, r"(^#### Workflow 2[^\n]*\n)", r"\1Open the **mixer**.\n")
        self.assertFails("bold 'mixer' is not a glossary term")

    def test_too_few_workflows(self):
        self.sub(self.g, r"^#### Workflow 6[\s\S]*", "")
        self.assertFails("at least 6 required")

    def test_unreadable(self):
        self.g.unlink()
        rc, out = self.run_check()
        self.assertEqual(rc, 2, out)


if __name__ == "__main__":
    unittest.main(verbosity=1)
