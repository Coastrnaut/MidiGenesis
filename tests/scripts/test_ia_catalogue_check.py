"""MG-584: the IA catalogue checker detects every seeded defect class (synthetic temp repositories)."""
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
import ia_catalogue_check as chk  # noqa: E402

INVENTORY = {
    "menus": [{"id": "menu:File"}],
    "actions": [{"id": "action:actionNew"}, {"id": "action:actionShowTracks"}],
    "docks": [{"id": "dock:dockTracks"}],
    "dialogs": [{"id": "dialog:About"}],
    "controls": [{"id": "control:dockTracks/list", "owner": "dock:dockTracks"}, {"id": "control:central/roll", "owner": "central"}],
    "local_shortcuts": [{"id": "shortcut:dock:dockTracks/Alt+T", "owner": "dock:dockTracks"}],
}
GUI = {"items": [{"objectName": "actionNew", "kind": "action"}, {"objectName": "dockRoles", "kind": "dock"},
                 {"objectName": "someControl", "kind": "control"}]}
SOURCES = {
    "src/shell/consolidation.cpp": '{"dockProviders", "AI providers", {{"setup", "Setup"}}},\n',
    "src/shell/composer_access.cpp": '        {"brief", "Brief", false, false},  // x\n',
    "src/gui/compare_dock.cpp": '    addHost("browser", tr("Candidates"), tr("x"), f);\n',
    "src/gui/role_views_host.cpp": '    add(new RoleCatalogPanel(doc_, tabs_), "catalog", tr("Catalog"));\n',
}
PLAN = "# plan\n#### MG-596 - Main window layout redesign\n#### MG-597 - Panels tab\n"


def item(iid, kind, **kw):
    base = {"id": iid, "kind": kind, "shells": ["studio2"], "name": iid.split(":")[-1], "purpose": "Does a thing.",
            "users": ["composer"], "frequency": "sometimes", "task": "edit", "primary": False, "current": "Today here",
            "home": {"type": "studio", "target": "edit"}, "panels_group": None, "routes": [], "keys": "Ctrl+1",
            "help": "Shows the thing you need.", "moved_by": "MG-596", "covers": [], "reachable_today": True}
    base.update(kw)
    return base


CATALOGUE = {
    "schema_version": 1,
    "studio_pages": [{"id": "create", "name": "Create", "key": "Ctrl+1", "purpose": "p"},
                     {"id": "edit", "name": "Edit", "key": "Ctrl+2", "purpose": "p"}],
    "panels_groups": [{"id": "edit", "name": "Edit", "purpose": "p"}, {"id": "ai_setup", "name": "AI setup", "purpose": "p"}],
    "settings_sections": [{"id": "ai", "name": "AI"}],
    "items": [
        item("menu:File", "menu"),
        item("action:actionNew", "action", primary=True, home={"type": "studio", "target": "create"}),
        item("dock:dockTracks", "dock", panels_group="edit", covers=["action:actionShowTracks"]),
        item("dialog:About", "dialog", home={"type": "palette", "target": "-"}),
        item("dock:dockRoles", "dock", panels_group="edit", home={"type": "panels", "target": "edit"}),
        item("tab:dockProviders/setup", "tab", panels_group="ai_setup", home={"type": "settings", "target": "ai"}),
        item("tab:dockComposer/brief", "tab", panels_group="edit", home={"type": "contextual", "target": "create/right"}),
        item("tab:dockCompare/browser", "tab", panels_group="edit"),
        item("tab:dockRoles/catalog", "tab", panels_group="edit"),
    ],
}


def mutate_items(fn):
    def apply(cat):
        fn({i["id"]: i for i in cat["items"]}, cat)
    return apply


CASES = {
    "orphan": (mutate_items(lambda m, c: c["items"].remove(m["dialog:About"])), "ORPHAN dialog:About"),
    "orphan_tab": (mutate_items(lambda m, c: c["items"].remove(m["tab:dockRoles/catalog"])), "ORPHAN tab:dockRoles/catalog"),
    "orphan_covered_action": (mutate_items(lambda m, c: m["dock:dockTracks"].update(covers=[])), "ORPHAN action:actionShowTracks"),
    "owner": (mutate_items(lambda m, c: m["dock:dockTracks"].update(id="dock:other")), "DEFECT owner control:dockTracks/list"),
    "duplicate": (mutate_items(lambda m, c: m["dock:dockRoles"].update(covers=["action:actionNew"])), "DEFECT duplicate action:actionNew"),
    "missing_purpose": (mutate_items(lambda m, c: m["menu:File"].update(purpose="")), "DEFECT missing menu:File: no purpose"),
    "missing_home": (mutate_items(lambda m, c: m["menu:File"].update(home={})), "DEFECT missing menu:File: no home"),
    "missing_users": (mutate_items(lambda m, c: m["menu:File"].update(users=[])), "DEFECT missing menu:File: users"),
    "missing_keys": (mutate_items(lambda m, c: m["menu:File"].update(keys="")), "DEFECT missing menu:File: no keys"),
    "bad_frequency": (mutate_items(lambda m, c: m["menu:File"].update(frequency="daily")), "DEFECT missing menu:File: frequency"),
    "unknown_page": (mutate_items(lambda m, c: m["menu:File"].update(home={"type": "studio", "target": "mix"})), "DEFECT home menu:File: Studio page"),
    "unknown_group_home": (mutate_items(lambda m, c: m["dock:dockRoles"].update(home={"type": "panels", "target": "x"})), "DEFECT home dock:dockRoles: Panels group"),
    "unknown_section": (mutate_items(lambda m, c: m["tab:dockProviders/setup"].update(home={"type": "settings", "target": "x"})), "DEFECT home tab:dockProviders/setup: settings"),
    "bad_contextual": (mutate_items(lambda m, c: m["tab:dockComposer/brief"].update(home={"type": "contextual", "target": "create"})), "DEFECT home tab:dockComposer/brief: contextual"),
    "unknown_home_type": (mutate_items(lambda m, c: m["menu:File"].update(home={"type": "menu", "target": "x"})), "DEFECT home menu:File: home type"),
    "retire_no_reason": (mutate_items(lambda m, c: m["menu:File"].update(home={"type": "retire", "target": "File"})), "DEFECT home menu:File: a retired item"),
    "group": (mutate_items(lambda m, c: m["dock:dockTracks"].update(panels_group=None)), "DEFECT group dock:dockTracks"),
    "view_only_panels": (mutate_items(lambda m, c: m["action:actionNew"].update(home={"type": "panels", "target": "edit"})), "DEFECT view_only action:actionNew"),
    "view_only_palette": (mutate_items(lambda m, c: m["action:actionNew"].update(home={"type": "palette", "target": "-"})), "DEFECT view_only action:actionNew"),
    "view_only_view_menu": (mutate_items(lambda m, c: m["action:actionNew"].update(home={"type": "contextual", "target": "View > Panels"})), "DEFECT view_only action:actionNew"),
    "help_empty": (mutate_items(lambda m, c: m["menu:File"].update(help="")), "DEFECT help menu:File: no help"),
    "help_long": (mutate_items(lambda m, c: m["menu:File"].update(help="x " * 120)), "DEFECT help menu:File: help text has"),
    "help_id": (mutate_items(lambda m, c: m["menu:File"].update(help="Opens dockTracks for you.")), "DEFECT help menu:File: help text names"),
    "help_prefix": (mutate_items(lambda m, c: m["menu:File"].update(help="See action:actionNew.")), "DEFECT help menu:File: help text names"),
    "feature": (mutate_items(lambda m, c: m["menu:File"].update(moved_by="MG-999")), "DEFECT feature menu:File"),
    "feature_round3": (mutate_items(lambda m, c: m["menu:File"].update(moved_by="MG-406")), "DEFECT feature menu:File"),
    # MG-596: an item moved by a built feature must be reachable today
    "reachable": (mutate_items(lambda m, c: (c.update(built_features=["MG-596"]), m["menu:File"].update(reachable_today=False))),
                  "DEFECT reachable menu:File"),
    "reachable_not_built": (mutate_items(lambda m, c: (c.update(built_features=["MG-596"]), m["menu:File"].update(current="Not built (MG-596)"))),
                            "DEFECT reachable menu:File"),
}


class IaCatalogueCheck(unittest.TestCase):
    def make_repo(self, tmp, cat=None, inventory=INVENTORY, skip=()):
        root = Path(tmp)
        files = {"docs/lab/engineering/rounds/round3/ux/inventory.json": json.dumps(inventory), "docs/lab/engineering/rounds/round4/round4-plan.md": PLAN, **SOURCES}
        for rel, text in files.items():
            if rel in skip:
                continue
            p = root / rel
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(text, encoding="utf-8")
        gui = root / "gui.json"
        gui.write_text(json.dumps(GUI), encoding="utf-8")
        c = root / chk.CATALOGUE
        c.parent.mkdir(parents=True, exist_ok=True)
        c.write_text(json.dumps(cat if cat is not None else CATALOGUE), encoding="utf-8")
        return root, gui

    def run_check(self, root, gui, write_md=False):
        buf = io.StringIO()
        with redirect_stdout(buf):
            code = chk.run(root, gui, write_md)
        return code, buf.getvalue()

    def test_valid_catalogue_passes(self):
        with tempfile.TemporaryDirectory() as tmp:
            root, gui = self.make_repo(tmp)
            code, out = self.run_check(root, gui, write_md=True)
            self.assertEqual(code, 0, out)
            self.assertIn("0 orphans, 0 defects", out)

    def test_each_defect_detected(self):
        detected = 0
        for name, (mutate, expect) in CASES.items():
            with self.subTest(name), tempfile.TemporaryDirectory() as tmp:
                cat = copy.deepcopy(CATALOGUE)
                mutate(cat)
                root, gui = self.make_repo(tmp, cat)
                (root / chk.RENDERED).write_text(chk.render(CATALOGUE), encoding="utf-8")
                code, out = self.run_check(root, gui)
                self.assertEqual(code, 1, f"{name} not detected:\n{out}")
                self.assertIn(expect, out, f"{name}:\n{out}")
                detected += 1
        CASES_DETECTED.append(detected)

    def test_stale_markdown(self):
        with tempfile.TemporaryDirectory() as tmp:
            root, gui = self.make_repo(tmp)
            self.run_check(root, gui, write_md=True)
            (root / chk.RENDERED).write_text("old\n", encoding="utf-8")
            code, out = self.run_check(root, gui)
            self.assertEqual(code, 1)
            self.assertIn("DEFECT stale_md", out)
            CASES_DETECTED.append(1)

    def test_missing_and_malformed_inputs(self):
        with tempfile.TemporaryDirectory() as tmp:
            root, gui = self.make_repo(tmp, skip=("docs/lab/engineering/rounds/round3/ux/inventory.json",))
            code, out = self.run_check(root, gui, write_md=True)
            self.assertEqual(code, 1)
            self.assertIn("DEFECT input inventory", out)
        with tempfile.TemporaryDirectory() as tmp:
            root, gui = self.make_repo(tmp)
            (root / chk.CATALOGUE).write_text("{not json", encoding="utf-8")
            code, out = self.run_check(root, gui)
            self.assertEqual(code, 1)
            self.assertIn("DEFECT input catalogue", out)
        with tempfile.TemporaryDirectory() as tmp:
            root, gui = self.make_repo(tmp, skip=("src/gui/role_views_host.cpp",))
            code, out = self.run_check(root, gui, write_md=True)
            self.assertEqual(code, 1)
            self.assertIn("DEFECT input tabs:roles", out)
        CASES_DETECTED.append(3)


CASES_DETECTED = []

if __name__ == "__main__":
    result = unittest.main(exit=False, verbosity=1).result
    if result.wasSuccessful():
        print(f"ia catalogue selftest: all {sum(CASES_DETECTED)} defects detected")
        sys.exit(0)
    sys.exit(1)
