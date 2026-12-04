"""MG-336: the edit-path check rejects inventory drift (written before the checker).

Runs scripts/edit_paths_check.py against minimal temporary trees: a clean tree passes; a missing entry file, a
missing entry symbol, an unknown service operation and a service change kind without an inventory row each fail
with one ERROR line naming the problem. Standard library only; offline.
"""
import subprocess
import sys
import tempfile
import shutil
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "edit_paths_check.py"

SERVICE = '''std::string_view changeKindName(ChangeKind k) {
    switch (k) {
        case ChangeKind::ManualEdit: return "manual_edit";
        case ChangeKind::Undo: return "undo";
    }
    return "manual_edit";
}
'''

INVENTORY = """# Edit paths

| Kind | Edit path | Entry file | Entry symbol | Service operation | Actor |
|---|---|---|---|---|---|
| manual_edit | Studio note edit | src/workspace/document_bridge.cpp | DocumentBridge::edit | commit | user |
| undo | Studio undo | src/workspace/document_bridge.cpp | DocumentBridge::undo | restore | user |
"""


class EditPathsTest(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="mg_edit_paths_"))
        self.write("src/workspace/service.cpp", SERVICE)
        self.write("src/workspace/document_bridge.cpp", "Result<X> DocumentBridge::edit() {}\nResult<X> DocumentBridge::undo() {}\n")
        self.write("docs/lab/engineering/rounds/round3/architecture/edit-paths.md", INVENTORY)

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def write(self, rel, text):
        p = self.root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text, encoding="utf-8")

    def run_check(self):
        return subprocess.run([sys.executable, "-I", str(TOOL), "--root", str(self.root)], capture_output=True, text=True)

    def assertFails(self, needle):
        r = self.run_check()
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn(needle, r.stdout)

    def test_clean_tree_passes(self):
        r = self.run_check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("edit_paths_check: OK (2 paths, 2 change kinds)", r.stdout)

    def test_missing_file(self):
        self.write("docs/lab/engineering/rounds/round3/architecture/edit-paths.md", INVENTORY + "| manual_edit | Gone | src/gui/gone.cpp | gone | commit | user |\n")
        self.assertFails("src/gui/gone.cpp")

    def test_missing_symbol(self):
        self.write("src/workspace/document_bridge.cpp", "Result<X> DocumentBridge::edit() {}\n")
        self.assertFails("DocumentBridge::undo")

    def test_unknown_operation(self):
        self.write("docs/lab/engineering/rounds/round3/architecture/edit-paths.md", INVENTORY.replace("| restore |", "| rewrite |"))
        self.assertFails("rewrite")

    def test_uncovered_change_kind(self):
        self.write("src/workspace/service.cpp", SERVICE.replace('case ChangeKind::Undo: return "undo";',
                                                                'case ChangeKind::Undo: return "undo";\n        case ChangeKind::Merge: return "merge";'))
        self.assertFails("merge")


if __name__ == "__main__":
    unittest.main()
