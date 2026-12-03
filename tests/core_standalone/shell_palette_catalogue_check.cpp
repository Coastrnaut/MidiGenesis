// Qt-free catalogue palette check (MG-598): links only mg_core; runs in every preset.
// - catalogue parsing and its errors (shell.catalogue.parse);
// - inventory commands per shell (action items + covered actions, retired excluded), owner lookup;
// - buildCataloguePalette: panel entries absorb their show commands, settings-homed commands become Settings entries,
//   non-transient settings dialogs become Settings entries, transient dialogs and menus never do, descriptions are the
//   owner's help text verbatim, uncatalogued live commands are listed without a description, missing commands reported;
// - search: description words and categories match (description below menu words);
// - the embedded catalogue parses, every inventory command has an owner, and every help text is at most 200 characters.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/shell/ia_catalogue.h"
#include "midigenesis/shell/palette.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

namespace {
const char* kFixture = R"JSON({
 "schema_version": 1,
 "settings_sections": [{"id": "keyboard", "name": "Keyboard"}, {"id": "ai", "name": "AI"}],
 "panels_groups": [{"id": "edit", "name": "Edit", "purpose": "Note editing."}],
 "items": [
  {"id": "action:actionUndo", "kind": "action", "shells": ["studio2", "classic"], "name": "Undo", "help": "Take back the last change.",
   "keys": "Ctrl+Z", "home": {"type": "contextual", "target": "header/undo"}, "panels_group": null, "covers": [], "reachable_today": true},
  {"id": "action:actionShortcuts", "kind": "action", "shells": ["studio2", "classic"], "name": "Keyboard shortcuts", "help": "Change the keys of commands.",
   "keys": "Alt+T, K", "home": {"type": "settings", "target": "keyboard"}, "covers": []},
  {"id": "dialog:ShortcutsDialog", "kind": "dialog", "shells": ["studio2", "classic"], "name": "Keyboard shortcuts window", "help": "Pick a command and press its new keys.",
   "keys": "Alt+T, K", "home": {"type": "settings", "target": "keyboard"}, "covers": []},
  {"id": "dialog:QMessageBox:Delete", "kind": "dialog", "shells": ["studio2"], "name": "Delete", "help": "Confirm deleting.",
   "keys": "Enter", "home": {"type": "settings", "target": "ai"}, "covers": []},
  {"id": "menu:View/Text size", "kind": "menu", "shells": ["studio2"], "name": "Text size", "help": "Make text larger.",
   "keys": "Alt+V, Z", "home": {"type": "settings", "target": "appearance"}, "covers": ["action:actionTextSize125"]},
  {"id": "dock:dockTracks", "kind": "dock", "shells": ["studio2", "classic"], "name": "Tracks", "help": "Pick the track to edit.",
   "keys": "", "home": {"type": "contextual", "target": "edit/left"}, "panels_group": "edit", "covers": ["action:actionShowTracks"]},
  {"id": "tab:dockComposer/approvals", "kind": "tab", "shells": ["studio2"], "name": "Approvals", "help": "Decide on proposed changes.",
   "keys": "", "home": {"type": "studio", "target": "review"}, "panels_group": "edit", "covers": []},
  {"id": "panel:LockPanel", "kind": "panel", "shells": ["studio2"], "name": "Region locks", "help": "Lock bars.",
   "keys": "", "home": {"type": "contextual", "target": "edit/right"}, "panels_group": "edit", "covers": [], "reachable_today": false},
  {"id": "action:actionOldStart", "kind": "action", "shells": ["studio2"], "name": "Return to start", "help": "Old duplicate.",
   "keys": "", "home": {"type": "retire", "target": "x", "reason": "duplicate"}, "covers": []},
  {"id": "action:actionClassicOnly", "kind": "action", "shells": ["classic"], "name": "Classic thing", "help": "Only in classic.",
   "keys": "", "home": {"type": "contextual", "target": "header/menu bar"}, "covers": []}
 ]})JSON";

LiveCommand live(const char* id, const char* label, const char* menu, bool available = true, const char* reason = "") {
    LiveCommand c;
    c.id = id;
    c.label = label;
    c.topMenu = menu;
    c.menuPath = std::string(menu) + " > " + label;
    c.keyPath = std::string(id) == "actionUndo" ? "Ctrl+Z or Alt+E, U" : "";
    c.available = available;
    c.reason = reason;
    return c;
}

const PaletteEntry* byId(const CataloguePalette& p, const std::string& id) {
    for (const auto& e : p.entries)
        if (e.id == id) return &e;
    return nullptr;
}

bool reaches(const CataloguePalette& p, const std::string& cmd) {
    for (const auto& e : p.entries)
        for (const auto& c : e.commandIds)
            if (c == cmd) return true;
    return false;
}
}  // namespace

MG_TEST_MAIN(shell_palette_catalogue_check) {
    // Parse errors.
    CHECK(!parseIaCatalogue("{").ok());
    CHECK(parseIaCatalogue("{").error().code == "shell.catalogue.parse");
    CHECK(!parseIaCatalogue(R"({"items": 3})").ok());
    CHECK(!parseIaCatalogue(R"({"items": [{"kind": "action"}]})").ok());
    CHECK(!parseIaCatalogue(R"({"items": [{"id": "action:x"}]})").ok());

    auto parsed = parseIaCatalogue(kFixture);
    CHECK(parsed.ok());
    const IaCatalogue& cat = parsed.value();
    CHECK(cat.items.size() == 10);
    CHECK(cat.settingsSections.size() == 2 && cat.settingsSections[0].id == "keyboard");
    CHECK(cat.panelsGroups.size() == 1 && cat.panelsGroups[0].purpose == "Note editing.");
    const IaItem* undo = cat.find("action:actionUndo");
    CHECK(undo && undo->help == "Take back the last change." && undo->inShell("classic") && !undo->retired());
    CHECK(undo->localId() == "actionUndo");
    CHECK(cat.find("panel:LockPanel") && !cat.find("panel:LockPanel")->reachableToday && cat.find("panel:LockPanel")->isPanel());
    CHECK(cat.find("dock:dockTracks")->panelsGroup == "edit");
    CHECK(cat.find("action:actionOldStart")->retired());

    // Inventory commands and owners.
    const auto inv2 = cat.inventoryCommands("studio2");
    const std::set<std::string> s2(inv2.begin(), inv2.end());
    CHECK((s2 == std::set<std::string>{"actionUndo", "actionShortcuts", "actionTextSize125", "actionShowTracks"}));
    const auto invc = cat.inventoryCommands("classic");
    const std::set<std::string> sc(invc.begin(), invc.end());
    CHECK((sc == std::set<std::string>{"actionUndo", "actionShortcuts", "actionShowTracks", "actionClassicOnly"}));
    CHECK(cat.owner("action:actionShowTracks", "studio2") == cat.find("dock:dockTracks"));
    CHECK(cat.owner("action:actionTextSize125", "classic") == nullptr);  // the menu is studio2 only
    CHECK(cat.owner("action:actionOldStart", "studio2") == nullptr);     // retired
    CHECK(cat.panels("studio2").size() == 3 && cat.panels("classic").size() == 1);
    CHECK(isTransientDialog(*cat.find("dialog:QMessageBox:Delete")) && !isTransientDialog(*cat.find("dialog:ShortcutsDialog")));

    // Build the studio2 palette: one live command missing (actionTextSize125), one uncatalogued (actionMystery).
    std::vector<LiveCommand> lives{live("actionUndo", "Undo", "Edit", false, "Nothing to undo"), live("actionShortcuts", "Keyboard shortcuts", "Tools"),
                                   live("actionShowTracks", "Tracks", "View"), live("actionMystery", "Mystery", "Tools"),
                                   live("actionOldStart", "Return to start", "Transport")};
    auto reason = [](const IaItem& i) { return i.reachableToday ? std::string() : std::string("This panel is not placed in this window yet."); };
    CataloguePalette p = buildCataloguePalette(cat, "studio2", lives, reason);
    // Commands.
    const PaletteEntry* eu = byId(p, "actionUndo");
    CHECK(eu && eu->kind == PaletteKind::Command && eu->category == "Edit" && eu->description == undo->help);
    CHECK(eu->catalogueId == "action:actionUndo" && !eu->available && eu->reason == "Nothing to undo" && eu->keyPath == "Ctrl+Z or Alt+E, U");
    CHECK(eu->commandIds == std::vector<std::string>{"actionUndo"});
    // Settings-homed command.
    const PaletteEntry* es = byId(p, "actionShortcuts");
    CHECK(es && es->kind == PaletteKind::Setting && es->category == kCategorySettings && es->section == "keyboard");
    CHECK(es->description == "Change the keys of commands.");
    // Settings dialog (non-transient) entry; transient dialog and menu are not entries.
    const PaletteEntry* ed = byId(p, "dialog:ShortcutsDialog");
    CHECK(ed && ed->kind == PaletteKind::Setting && ed->section == "keyboard" && ed->label == "Keyboard shortcuts window");
    CHECK(ed->description == "Pick a command and press its new keys." && ed->commandIds.empty());
    CHECK(!byId(p, "dialog:QMessageBox:Delete") && !byId(p, "menu:View/Text size"));
    // Panels: show command absorbed; tab entry; panel not placed is unavailable with a reason.
    CHECK(!byId(p, "actionShowTracks"));
    const PaletteEntry* et = byId(p, "dock:dockTracks");
    CHECK(et && et->kind == PaletteKind::Panel && et->category == kCategoryPanel && et->label == "Tracks");
    CHECK(et->description == "Pick the track to edit." && et->commandIds == std::vector<std::string>{"actionShowTracks"} && et->available);
    const PaletteEntry* ea = byId(p, "tab:dockComposer/approvals");
    CHECK(ea && ea->kind == PaletteKind::Panel && ea->available);
    const PaletteEntry* el = byId(p, "panel:LockPanel");
    CHECK(el && !el->available && el->reason == "This panel is not placed in this window yet.");
    // Uncatalogued and retired live commands stay listed (nothing becomes unreachable); uncatalogued has no description.
    const PaletteEntry* em = byId(p, "actionMystery");
    CHECK(em && em->kind == PaletteKind::Command && em->description.empty() && em->catalogueId.empty());
    CHECK(p.uncatalogued == std::vector<std::string>{"actionMystery"});
    CHECK(byId(p, "actionOldStart") != nullptr);
    // Missing: actionTextSize125 has no live command.
    CHECK(p.missing == std::vector<std::string>{"actionTextSize125"});
    CHECK(reaches(p, "actionShowTracks") && reaches(p, "actionUndo") && reaches(p, "actionShortcuts"));
    // Order field is the index; one entry per id.
    std::set<std::string> ids;
    for (std::size_t i = 0; i < p.entries.size(); ++i) {
        CHECK(p.entries[i].order == i);
        CHECK(ids.insert(p.entries[i].id).second);
    }
    // Classic: the studio2-only tab is not an entry; actionClassicOnly missing without a live command.
    CataloguePalette pc = buildCataloguePalette(cat, "classic", {live("actionUndo", "Undo", "Edit")}, reason);
    CHECK(!byId(pc, "tab:dockComposer/approvals") && byId(pc, "dock:dockTracks"));
    CHECK((std::set<std::string>(pc.missing.begin(), pc.missing.end()) == std::set<std::string>{"actionShortcuts", "actionClassicOnly", "actionShowTracks"}));

    // Search: description words and category.
    auto top = [&](const char* q) -> std::string {
        auto m = searchPalette(p.entries, q);
        return m.empty() ? std::string() : p.entries[m.front().index].id;
    };
    CHECK(top("decide") == "tab:dockComposer/approvals");  // description word
    {
        const PaletteMatch m = scoreEntry(*ea, "decide");
        CHECK(m.score == kScoreDescription);
    }
    CHECK(scoreEntry(*et, "open panel").score == kScoreMenuWord);  // category words
    CHECK(top("tracks") == "dock:dockTracks");

    // The embedded catalogue: parses, matches the source schema, every inventory command has an owner with help.
    const auto& emb = embeddedIaCatalogue();
    CHECK(emb.ok());
    CHECK(!embeddedIaCatalogueText().empty() && embeddedIaCatalogueText().front() == '{');
    CHECK(emb.value().items.size() >= 200);
    CHECK(emb.value().settingsSections.size() == 5);
    std::size_t commands = 0;
    for (const char* shell : {"studio2", "classic"}) {
        for (const auto& id : emb.value().inventoryCommands(shell)) {
            const IaItem* o = emb.value().owner("action:" + id, shell);
            CHECK(o && !o->help.empty());
            ++commands;
        }
    }
    for (const auto& item : emb.value().items) CHECK(item.help.size() <= 200);
    std::printf("shell_palette_catalogue_check: %zu embedded items, %zu shell commands with an owner\n", emb.value().items.size(), commands);
    std::printf("shell_palette_catalogue_check: OK\n");
    return 0;
}
