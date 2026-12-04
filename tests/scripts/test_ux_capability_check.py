"""MG-309: the capability-map checker detects every seeded defect class (temp copies; written before the map)."""
import io
import json
import shutil
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import ux_capability_check as chk  # noqa: E402


class CapabilityMapTests(unittest.TestCase):
    # src/gui is copied once per class (RP-172 G): every case gets fresh copies of the two docs, and a case that edits
    # a gui file restores that file's original bytes in tearDown, so each case still starts from the repository state.
    @classmethod
    def setUpClass(cls):
        cls.tmp = Path(tempfile.mkdtemp(prefix="mg309_"))
        shutil.copytree(ROOT / "src" / "gui", cls.tmp / "src" / "gui")
        cls.ux = cls.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux"
        cls.ux.mkdir(parents=True)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def setUp(self):
        self._restore = {}
        for extra in self.ux.iterdir():
            extra.unlink()  # e.g. a baseline-inventory.json written by an earlier case
        for name in ("capability-map.md", "information-architecture.md"):
            shutil.copy(ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux" / name, self.ux / name)
        self.map = self.ux / "capability-map.md"
        self.ia = self.ux / "information-architecture.md"

    def tearDown(self):
        for path, data in self._restore.items():
            path.write_bytes(data)

    def run_check(self):
        buf = io.StringIO()
        with redirect_stdout(buf):
            rc = chk.main(["--root", str(self.tmp)])
        return rc, buf.getvalue()

    def edit(self, path, old, new, count=1):
        if (self.tmp / "src") in path.parents:
            self._restore.setdefault(path, path.read_bytes())
        text = path.read_text(encoding="utf-8")
        self.assertIn(old, text, f"fixture text not found: {old!r}")
        path.write_text(text.replace(old, new, count), encoding="utf-8")

    def row(self, obj):
        for line in self.map.read_text(encoding="utf-8").splitlines():
            if line.startswith(f"| `{obj}` |"):
                return line
        self.fail(f"no row for {obj}")

    def assertFails(self, needle):
        rc, out = self.run_check()
        self.assertEqual(rc, 1, out)
        self.assertIn(needle, out)

    def test_baseline_passes(self):
        rc, out = self.run_check()
        self.assertEqual(rc, 0, out)
        self.assertIn("0 orphans, 0 stale, 0 defects", out)
        self.assertIn("MG-302 cross-check: skipped", out)

    def test_orphan_row_removed(self):
        self.edit(self.map, self.row("actionSave") + "\n", "")
        self.assertFails("ERROR orphan actionSave")

    def test_orphan_new_control_in_source(self):
        self.edit(self.tmp / "src" / "gui" / "panels.cpp", 'setObjectName("libraryOpen")',
                  'setObjectName("libraryOpen"); x->setObjectName("brandNewControl")')
        self.assertFails("ERROR orphan brandNewControl")

    def test_orphan_new_dock(self):
        self.edit(self.tmp / "src" / "gui" / "mainwindow.cpp", '"dockTracks", Qt::LeftDockWidgetArea);',
                  '"dockTracks", Qt::LeftDockWidgetArea);\n    dock(tracks_, tr("X"), "dockSurprise", Qt::LeftDockWidgetArea);')
        self.assertFails("ERROR orphan dockSurprise")

    def test_stale_row(self):
        r = self.row("actionSave")
        self.edit(self.map, r, r + "\n" + r.replace("actionSave", "actionGone"))
        self.assertFails("ERROR stale actionGone")

    def test_duplicate_row(self):
        r = self.row("actionUndo")
        self.edit(self.map, r, r + "\n" + r)
        self.assertFails("ERROR duplicate actionUndo")

    def test_bad_workspace(self):
        r = self.row("actionUndo")
        cells = r.split("|")
        cells[4] = " Mixer "
        self.edit(self.map, r, "|".join(cells))
        self.assertFails("ERROR field actionUndo: workspace")

    def test_bad_level(self):
        r = self.row("actionUndo")
        self.edit(self.map, r, r.replace("| Both |", "| Expert |"))
        self.assertFails("ERROR field actionUndo: level")

    def test_steps_out_of_range(self):
        r = self.row("actionUndo")
        cells = r.split("|")
        cells[7] = " 4 "
        self.edit(self.map, r, "|".join(cells))
        self.assertFails("ERROR field actionUndo: steps")

    def test_empty_path(self):
        r = self.row("actionUndo")
        cells = r.split("|")
        cells[6] = "  "
        self.edit(self.map, r, "|".join(cells))
        self.assertFails("ERROR field actionUndo: empty discovery path")

    def test_professional_without_route(self):
        r = self.row("wbOps")
        cells = r.split("|")
        cells[5] = " Professional "
        cells[6] = " Composer panel, Operations tab "
        self.edit(self.map, r, "|".join(cells))
        self.assertFails("ERROR reach wbOps")

    def test_provider_surface_visible_by_default(self):
        r = self.row("studioMaxCost")
        cells = r.split("|")
        cells[7] = " 0 "
        self.edit(self.map, r, "|".join(cells))
        self.assertFails("ERROR reach studioMaxCost")

    def test_wrong_kind(self):
        r = self.row("dockTracks")
        self.edit(self.map, r, r.replace("| dock |", "| action |"))
        self.assertFails("ERROR field dockTracks: kind")

    def test_bad_header(self):
        self.edit(self.map, "| Object | Kind |", "| Object | Type |")
        self.assertFails("ERROR field header")

    def test_unknown_naming_site(self):
        self.edit(self.tmp / "src" / "gui" / "panels.cpp", 'setObjectName("libraryOpen")',
                  'setObjectName("libraryOpen"); y->setObjectName(someVariable)')
        self.assertFails("ERROR extractor panels.cpp")

    def test_inventory_name_unmapped(self):
        inv = {"docks": [{"objectName": "dockTracks"}], "items": [{"objectName": "mg302OnlyWidget"}]}
        (self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux" / "baseline-inventory.json").write_text(json.dumps(inv), encoding="utf-8")
        self.assertFails("ERROR inventory mg302OnlyWidget")

    def test_inventory_unreadable(self):
        (self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux" / "baseline-inventory.json").write_text("{not json", encoding="utf-8")
        self.assertFails("ERROR inventory baseline-inventory.json")

    def test_inventory_present_and_mapped(self):
        inv = {"items": [{"objectName": "dockTracks"}, {"objectName": "generatorParam_density"}]}
        (self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux" / "baseline-inventory.json").write_text(json.dumps(inv), encoding="utf-8")
        rc, out = self.run_check()
        self.assertEqual(rc, 0, out)
        self.assertIn("MG-302 cross-check: 2 inventory names checked", out)

    def test_ia_missing_workspace(self):
        self.edit(self.ia, "### History workspace", "### Past workspace")
        self.assertFails("ERROR ia History")

    def test_ia_missing_header_element(self):
        self.edit(self.ia, "| Save state |", "| Disk |")
        self.assertFails("ERROR ia header")


if __name__ == "__main__":
    unittest.main(verbosity=1)
