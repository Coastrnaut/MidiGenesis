"""MG-605: the panel reference generator/checker detects every seeded defect class (synthetic temp repositories)."""
import copy
import io
import json
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import panel_reference as ref  # noqa: E402


def item(iid, kind, **kw):
    base = {"id": iid, "kind": kind, "shells": ["studio2"], "name": iid.split(":")[-1], "purpose": "Does a thing.",
            "users": ["new_user", "composer"], "frequency": "sometimes", "task": "edit", "primary": False,
            "current": "Today here", "home": {"type": "studio", "target": "edit"}, "panels_group": None, "routes": [],
            "keys": "Ctrl+2", "help": "Shows the thing you need.", "moved_by": "MG-596", "covers": [],
            "reachable_today": True}
    base.update(kw)
    return base


CATALOGUE = {
    "schema_version": 1,
    "studio_pages": [{"id": "create", "name": "Create", "key": "Ctrl+1", "purpose": "Make songs."},
                     {"id": "edit", "name": "Edit", "key": "Ctrl+2", "purpose": "Change notes."},
                     {"id": "arrange", "name": "Arrange", "key": "Ctrl+3", "purpose": "Shape."},
                     {"id": "review", "name": "Review", "key": "Ctrl+4", "purpose": "Decide."}],
    "panels_groups": [{"id": "edit", "name": "Edit", "purpose": "Editing panels."},
                      {"id": "ai_setup", "name": "AI setup", "purpose": "Providers."}],
    "settings_sections": [{"id": "ai", "name": "AI"}],
    "items": [
        item("menu:File", "menu"),
        item("action:actionNew", "action"),
        item("page:edit", "page", primary=True),
        item("area:header", "area", home={"type": "contextual", "target": "header/top bar"}),
        item("dock:dockTracks", "dock", panels_group="edit", home={"type": "contextual", "target": "edit/left"},
             purpose="Tracks | mute\nand solo."),
        item("tab:dockProviders/setup", "tab", panels_group="ai_setup", home={"type": "settings", "target": "ai"}),
        item("tab:dockRoles/catalog", "tab", panels_group="edit", home={"type": "panels", "target": "edit"}),
        item("panel:RegionLockPanel", "panel", panels_group="edit", home={"type": "contextual", "target": "edit/right"}),
        item("dialog:About", "dialog", home={"type": "palette", "target": "-"}),
        item("dialog:Start", "dialog", home={"type": "contextual", "target": "start/screen"}),
    ],
}


class PanelReferenceTest(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        (self.root / "docs/lab/engineering/rounds/round4/ux").mkdir(parents=True)
        self.write_catalogue(CATALOGUE)
        self.assertEqual(self.run_tool(write=True)[0], 0)

    def tearDown(self):
        self._tmp.cleanup()

    def write_catalogue(self, data):
        (self.root / ref.CATALOGUE).write_text(json.dumps(data), encoding="utf-8")

    def doc(self):
        return (self.root / ref.REFERENCE).read_text(encoding="utf-8")

    def set_doc(self, text):
        (self.root / ref.REFERENCE).write_bytes(text.encode("utf-8"))

    def run_tool(self, write=False):
        out = io.StringIO()
        args = ["--root", str(self.root)] + (["--write"] if write else [])
        with redirect_stdout(out):
            code = ref.main(args)
        return code, out.getvalue()

    def assert_defect(self, cls, subject=None):
        code, out = self.run_tool()
        self.assertEqual(code, 1, out)
        wanted = f"DEFECT {cls}" + (f" {subject}" if subject else "")
        self.assertIn(wanted, out)
        return out

    # clean pass, determinism and content
    def test_clean(self):
        code, out = self.run_tool()
        self.assertEqual(code, 0, out)
        self.assertIn("panel reference: 8 entries, 2 groups, 0 defects", out)

    def test_deterministic_and_lf(self):
        first = (self.root / ref.REFERENCE).read_bytes()
        self.assertEqual(self.run_tool(write=True)[0], 0)
        self.assertEqual(first, (self.root / ref.REFERENCE).read_bytes())
        self.assertNotIn(b"\r\n", first)

    def test_anchor_rule(self):
        self.assertEqual(ref.anchor("tab:dockRoles/catalog"), "ref-tab-dockroles-catalog")
        self.assertEqual(ref.anchor("dialog:QFileDialog:Export preview as MIDI"), "ref-dialog-qfiledialog-export-preview-as-midi")
        self.assertEqual(ref.anchor("dock:dockTracks"), "ref-dock-docktracks")

    def test_content(self):
        text = self.doc()
        self.assertIn('<a id="ref-dock-docktracks"></a>', text)
        self.assertNotIn("menu:File", text)
        self.assertNotIn("actionNew", text)
        self.assertIn("Tracks \\| mute and solo.", text)  # escaped pipe, line break folded
        self.assertIn("Not anchored in the Panels tab", text)
        self.assertIn("Sometimes; task: edit; for new user, composer", text)
        self.assertIn("## Retired\n\nNone.", text)
        self.assertIn("[dockTracks](#ref-dock-docktracks)", text)
        for label in ref.LABELS:
            self.assertEqual(text.count(f"- **{label}:**"), 8, label)

    # defect classes
    def test_undocumented(self):
        data = copy.deepcopy(CATALOGUE)
        data["items"].append(item("dock:dockNew", "dock", panels_group="edit"))
        self.write_catalogue(data)
        self.assert_defect("undocumented", "dock:dockNew")

    def test_extra(self):
        self.set_doc(self.doc() + '\n<a id="ref-dock-gone"></a>\n### Gone\n')
        self.assert_defect("extra", "ref-dock-gone")

    def test_duplicate_anchor_catalogue(self):
        data = copy.deepcopy(CATALOGUE)
        data["items"].append(item("dock:docktracks", "dock"))
        self.write_catalogue(data)
        self.assert_defect("duplicate_anchor", "ref-dock-docktracks")

    def test_duplicate_anchor_document(self):
        text = self.doc()
        block = text[text.index('<a id="ref-dock-docktracks">'):]
        block = block[:block.index("\n\n<a id=") + 1]
        self.set_doc(text + "\n" + block)
        self.assert_defect("duplicate_anchor", "ref-dock-docktracks")

    def test_field(self):
        self.set_doc(self.doc().replace("- **Keys:** Ctrl+2\n", "", 1))
        self.assert_defect("field")

    def test_stale(self):
        self.set_doc(self.doc().replace("Shows the thing you need.", "Hand edit.", 1))
        out = self.assert_defect("stale")
        self.assertIn("line", out)

    def test_stale_crlf(self):
        self.set_doc(self.doc().replace("\n", "\r\n"))
        self.assert_defect("stale")

    def test_input_missing(self):
        (self.root / ref.CATALOGUE).unlink()
        self.assert_defect("input")

    def test_input_bad_json(self):
        (self.root / ref.CATALOGUE).write_text("{not json", encoding="utf-8")
        self.assert_defect("input")

    def test_input_unknown_group(self):
        data = copy.deepcopy(CATALOGUE)
        data["items"][4]["panels_group"] = "nowhere"
        self.write_catalogue(data)
        self.assert_defect("input", "dock:dockTracks")

    def test_input_unknown_frequency(self):
        data = copy.deepcopy(CATALOGUE)
        data["items"][4]["frequency"] = "often"
        self.write_catalogue(data)
        self.assert_defect("input", "dock:dockTracks")

    def test_input_empty_field(self):
        data = copy.deepcopy(CATALOGUE)
        data["items"][4]["help"] = ""
        self.write_catalogue(data)
        self.assert_defect("input", "dock:dockTracks")

    def test_input_unknown_page(self):
        data = copy.deepcopy(CATALOGUE)
        data["items"][2]["home"] = {"type": "studio", "target": "mix"}
        self.write_catalogue(data)
        self.assert_defect("input", "page:edit")

    def test_write_refused_on_input_defect(self):
        before = self.doc()
        data = copy.deepcopy(CATALOGUE)
        data["items"][4]["frequency"] = "often"
        self.write_catalogue(data)
        code, _ = self.run_tool(write=True)
        self.assertEqual(code, 1)
        self.assertEqual(before, self.doc())

    def test_missing_reference(self):
        (self.root / ref.REFERENCE).unlink()
        out = self.assert_defect("undocumented", "page:edit")
        self.assertIn("DEFECT stale", out)


DEFECT_TESTS = ["test_undocumented", "test_extra", "test_duplicate_anchor_catalogue", "test_duplicate_anchor_document",
                "test_field", "test_stale", "test_stale_crlf", "test_input_missing", "test_input_bad_json",
                "test_input_unknown_group", "test_input_unknown_frequency", "test_input_empty_field",
                "test_input_unknown_page", "test_write_refused_on_input_defect", "test_missing_reference"]

if __name__ == "__main__":
    result = unittest.main(exit=False, verbosity=2).result
    if result.wasSuccessful():
        print(f"panel reference selftest: all {len(DEFECT_TESTS)} defects detected")
        sys.exit(0)
    sys.exit(1)
