"""MG-302: negative and unit tests for scripts/ux_inventory.py (written before the script).

Synthetic live inventories exercise id assignment, computed gaps, the source scan, drift reporting, the
reference check of the curated review and the path-leak guard. No Qt, no network.
"""
import copy
import importlib.util
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("ux_inventory", ROOT / "scripts" / "ux_inventory.py")
ux = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ux)


def live():
    return {
        "platform": "offscreen",
        "window": {"objectName": "MidiGenesisMainWindow", "title": "MidiGenesis Studio", "accessibleName": "MidiGenesis Studio",
                   "central": ["TimelineWidget", "PianoRollWidget"]},
        "menus": [{"title": "File", "actions": ["actionNew", "actionSave"]},
                  {"title": "View", "actions": ["actionShowA"]}],
        "actions": [
            {"objectName": "actionNew", "menu": "File", "text": "New", "mnemonic": "N", "shortcut": "Ctrl+N",
             "shortcut_native": "Ctrl+N", "checkable": False, "status_tip": ""},
            {"objectName": "actionSave", "menu": "File", "text": "Save", "mnemonic": "S", "shortcut": "Ctrl+N",
             "shortcut_native": "Ctrl+N", "checkable": False, "status_tip": ""},
            {"objectName": "actionShowA", "menu": "View", "text": "Panel A", "mnemonic": "", "shortcut": "",
             "shortcut_native": "", "checkable": False, "status_tip": ""},
        ],
        "docks": [
            {"objectName": "dockA", "title": "Panel A", "area": "right", "tab_group": ["dockB"], "visible": True,
             "raised": True, "panel_type": "mg::gui::PanelA"},
            {"objectName": "dockB", "title": "Panel B", "area": "right", "tab_group": ["dockA"], "visible": True,
             "raised": False, "panel_type": "mg::gui::PanelB"},
        ],
        "controls": [
            {"owner": "dockA", "key": "runButton", "type": "QPushButton", "text": "Run", "accessible_name": "",
             "has_object_name": True, "has_accessible_name": False, "enabled": True},
            {"owner": "dockB", "key": "QToolButton#1", "type": "QToolButton", "text": "", "accessible_name": "",
             "has_object_name": False, "has_accessible_name": False, "enabled": True},
        ],
        "local_shortcuts": [],
        "dialogs": [{"name": "CompositionWizard", "class": "mg::gui::CompositionWizard", "title": "Compose",
                     "entry": "action:actionNew", "controls": []}],
    }


SRC = '''
void MainWindow::buildMenus() {
    act(file, tr("&Open..."), "actionOpen", QKeySequence::Open, [this] {
        QString p = QFileDialog::getOpenFileName(this, tr("Open project"), QString(), tr("x"));
    });
}
void PanelB::exportIt() {
    const QString p = QFileDialog::getSaveFileName(this, tr("Export evaluation"), QString(), tr("JSON (*.json)"));
}
'''


class UxInventoryTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg_ux_"))
        (self.tmp / "src" / "gui").mkdir(parents=True)
        (self.tmp / "src" / "gui" / "mainwindow.cpp").write_text(SRC, encoding="utf-8")
        self.inv = ux.build(live(), self.tmp)

    def ids(self):
        return ux.all_ids(self.inv)

    def test_ids_are_prefixed_and_unique(self):
        ids = self.ids()
        for want in ("menu:File", "action:actionNew", "dock:dockA", "control:dockA/runButton",
                     "control:dockB/QToolButton#1", "dialog:CompositionWizard"):
            self.assertIn(want, ids)
        self.assertEqual(len(ids), len(set(ids)))

    def test_view_action_maps_to_dock_and_gap_lists_dock_without_menu(self):
        a = {x["id"]: x for x in self.inv["actions"]}
        self.assertEqual(a["action:actionShowA"]["shows_dock"], "dock:dockA")
        self.assertEqual(self.inv["gaps"]["docks_without_menu_action"], ["dock:dockB"])

    def test_gaps(self):
        g = self.inv["gaps"]
        self.assertIn("action:actionShowA", g["actions_without_shortcut"])
        self.assertIn("control:dockB/QToolButton#1", g["controls_without_accessible_name"])
        self.assertNotIn("control:dockA/runButton", g["controls_without_accessible_name"])  # has visible text
        self.assertIn("control:dockB/QToolButton#1", g["controls_without_object_name"])
        self.assertEqual(g["duplicate_shortcuts"], [{"sequence": "Ctrl+N", "ids": ["action:actionNew", "action:actionSave"]}])

    def test_actionable_spoken_names(self):  # MG-529
        d = live()
        d["controls"][0]["spoken_name"] = "Run the selected strategy"
        d["controls"][1]["spoken_name"] = "+"
        d["controls"].append({"owner": "dockA", "key": "saveBtn", "type": "QPushButton", "text": "Save button",
                              "spoken_name": "Save button", "accessible_name": "", "has_object_name": True,
                              "has_accessible_name": False, "enabled": True})
        d["controls"].append({"owner": "dockA", "key": "blank", "type": "QPushButton", "text": "", "spoken_name": "",
                              "accessible_name": "", "has_object_name": True, "has_accessible_name": False,
                              "enabled": True})
        g = ux.build(d, self.tmp)["gaps"]["controls_without_actionable_name"]
        self.assertEqual(sorted(g), ["control:dockA/blank", "control:dockA/saveBtn", "control:dockB/QToolButton#1"])
        self.assertIn("controls without an actionable spoken name", ux.render_md(ux.build(d, self.tmp)))

    def test_duplicate_mnemonics(self):
        d = live()
        d["menus"][1]["mnemonic"] = "F"
        d["menus"][0]["mnemonic"] = "F"
        d["actions"][1]["mnemonic"] = "N"
        g = ux.build(d, self.tmp)["gaps"]["duplicate_mnemonics"]
        self.assertIn({"scope": "menubar", "mnemonic": "F", "ids": ["menu:File", "menu:View"]}, g)
        self.assertIn({"scope": "menu:File", "mnemonic": "N", "ids": ["action:actionNew", "action:actionSave"]}, g)
        self.assertEqual(self.inv["gaps"]["duplicate_mnemonics"], [])

    def test_local_shortcut_shadowing_menu_mnemonic(self):
        d = live()
        d["menus"][0]["mnemonic"] = "F"
        d["local_shortcuts"] = [{"owner": "dock:dockB", "kind": "QShortcut", "sequence": "Alt+F", "context": "widget"}]
        inv = ux.build(d, self.tmp)
        self.assertEqual(inv["gaps"]["local_shortcuts_shadowing_menu_mnemonics"],
                         [{"sequence": "Alt+F", "id": "shortcut:dock:dockB/Alt+F", "menu": "menu:File"}])
        self.assertIn("shortcut:dock:dockB/Alt+F", ux.all_ids(inv))

    def test_source_scan_dialogs_with_entry(self):
        d = {x["id"]: x for x in self.inv["dialogs"]}
        self.assertEqual(d["dialog:QFileDialog:Open project"]["entries"], ["action:actionOpen"])
        self.assertEqual(d["dialog:QFileDialog:Open project"]["kind"], "source-scan")
        self.assertEqual(d["dialog:QFileDialog:Open project"]["files"], ["src/gui/mainwindow.cpp"])
        self.assertEqual(d["dialog:QFileDialog:Export evaluation"]["entries"], ["dock:dockB"])  # PanelB is dockB's panel
        self.assertEqual(d["dialog:CompositionWizard"]["kind"], "live")
        self.assertEqual(d["dialog:CompositionWizard"]["entries"], ["action:actionNew"])
        self.assertEqual(self.inv["gaps"]["modal_dialog_sites"],
                         ["dialog:QFileDialog:Export evaluation", "dialog:QFileDialog:Open project"])

    def test_counts(self):
        self.assertEqual(self.inv["counts"], {"menus": 2, "actions": 3, "docks": 2, "controls": 2, "dialogs": 3})

    def test_deterministic_render(self):
        a = ux.dumps(self.inv)
        b = ux.dumps(ux.build(live(), self.tmp))
        self.assertEqual(a, b)
        self.assertEqual(ux.render_md(self.inv), ux.render_md(ux.build(live(), self.tmp)))
        self.assertIn("| `action:actionNew` |", ux.render_md(self.inv))

    def test_drift_names_changed_entry(self):
        other = copy.deepcopy(self.inv)
        other["actions"][0]["text"] = "Neu"
        drift = ux.diff_inventories(self.inv, other)
        self.assertTrue(any("action:actionNew" in x for x in drift), drift)
        other = copy.deepcopy(self.inv)
        other["docks"].pop()
        self.assertTrue(any("dock:dockB" in x for x in ux.diff_inventories(self.inv, other)))
        self.assertEqual(ux.diff_inventories(self.inv, copy.deepcopy(self.inv)), [])

    def test_reference_check(self):
        good = "Uses `action:actionNew` and `dock:dockA` and `control:dockA/runButton`; code `x` ignored."
        self.assertEqual(ux.check_refs(self.inv, good), [])
        bad = good + " Also `action:actionInvented` and `dock:nope`."
        self.assertEqual(ux.check_refs(self.inv, bad), ["action:actionInvented", "dock:nope"])

    def test_path_leak_guard(self):
        self.assertEqual(ux.find_path_leaks(self.inv), [])
        ok = copy.deepcopy(live())
        ok["actions"][0]["status_tip"] = "http://127.0.0.1:1234/v1 (a URL is not a file path)"
        self.assertEqual(ux.find_path_leaks(ux.build(ok, self.tmp)), [])
        profile = "C:" + "\\" + "Users\\someone\\x"  # assembled at runtime so no profile-like path sits in the source
        for leak in (profile, "D:/tmp/x", "/" + "home/u/x", "\\\\server\\share"):
            bad = copy.deepcopy(live())
            bad["actions"][0]["status_tip"] = leak
            self.assertTrue(ux.find_path_leaks(ux.build(bad, self.tmp)), leak)

    def test_source_oracle_counts(self):
        o = ux.source_counts(self.tmp)
        self.assertEqual(o["actions"], ["actionOpen"])


if __name__ == "__main__":
    unittest.main()
