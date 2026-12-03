#pragma once
// Round 4 information-architecture catalogue (MG-584 data, read by MG-598 command palette and MG-599 panel help).
// Qt-free, network-free (mg_core). The single source is docs/lab/engineering/rounds/round4/ux/ia-catalogue.json, embedded in mg_core at
// configure time (src/CMakeLists.txt); nothing here duplicates its text.
// Contract: specs/598-mg-598-command-palette/contracts/palette-catalogue-contract.md.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::shell {

struct IaItem {
    std::string id;           // "action:actionUndo", "dock:dockTracks", "tab:dockComposer/approvals", "panel:RegionLockPanel"
    std::string kind;         // dock | tab | page | area | dialog | menu | action | panel
    std::string name;
    std::string help;         // user-facing description, at most 200 characters (MG-584 checker)
    std::string keys;         // keyboard path text
    std::string homeType;     // studio | contextual | settings | panels | palette | retire
    std::string homeTarget;   // settings section id when homeType == "settings"
    std::string panelsGroup;  // Panels tab group id (empty when none)
    std::vector<std::string> shells;  // "studio2", "classic"
    std::vector<std::string> covers;  // inventory ids covered by this item
    bool reachableToday = true;
    bool primary = false;
    // MG-596/597 (Panels tab, page placement): what the item is for, where it is now and the feature that moves it.
    std::string purpose;
    std::string current;
    std::string movedBy;

    bool inShell(std::string_view shell) const;
    bool isPanel() const;   // dock, tab or panel
    bool retired() const;   // homeType == "retire"
    bool inSettings() const { return homeType == "settings"; }
    // The part after "kind:" ("actionUndo", "dockComposer/approvals").
    std::string_view localId() const;
};

struct IaSection {
    std::string id;
    std::string name;
    std::string purpose;
};

// A Studio page of the catalogue (MG-596): id, name, key and purpose.
struct IaPageInfo {
    std::string id, name, key, purpose;
};

struct IaCatalogue {
    std::vector<IaItem> items;
    std::vector<IaSection> settingsSections;
    std::vector<IaSection> panelsGroups;  // Panels tab group order (MG-597)
    std::vector<IaPageInfo> pages;        // studio_pages (MG-596)
    const IaSection* group(std::string_view id) const;
    // Panel items of a Panels group in a shell, not retired; catalogue order (MG-597).
    std::vector<const IaItem*> panelsIn(std::string_view group, std::string_view shell = "studio2") const;

    const IaItem* find(std::string_view id) const;
    // The catalogue owner of an inventory id in a shell: the item itself when it is in the shell and not retired,
    // else the first non-retired item in the shell that covers it; null when none.
    const IaItem* owner(std::string_view inventoryId, std::string_view shell) const;
    // Inventory commands of a shell (action ids without the "action:" prefix): action items in the shell and action
    // ids covered by items in the shell, excluding retired items; catalogue order, no duplicates.
    std::vector<std::string> inventoryCommands(std::string_view shell) const;
    // Panel items (dock, tab, panel) of a shell, not retired; catalogue order.
    std::vector<const IaItem*> panels(std::string_view shell) const;
};

// Parses the catalogue JSON. Errors (code "shell.catalogue.parse"): invalid JSON, missing "items" array, an item
// without "id" or "kind".
Result<IaCatalogue> parseIaCatalogue(std::string_view json);

// The embedded catalogue bytes and the parsed catalogue (parsed once, thread-safe static).
std::string_view embeddedIaCatalogueText();
const Result<IaCatalogue>& embeddedIaCatalogue();
// The embedded catalogue, or an empty one when it does not parse (iaCatalogueError() then says why; the governance
// checker refuses such a catalogue before it is embedded). MG-596/597 convenience over embeddedIaCatalogue().
const IaCatalogue& iaCatalogue();
std::string iaCatalogueError();
// MG-596/597 structural rules the Panels tab relies on (codes): duplicate id (shell.ia.duplicate), a panel group that is
// not a Panels group (shell.ia.group), an item that is not retired without help (shell.ia.help).
Status validateIaCatalogue(const IaCatalogue& c);

}  // namespace mg::shell
