#pragma once
// Round 4 information-architecture catalogue at run time (MG-596, MG-597). Qt-free (mg_core).
//
// docs/round4/ux/ia-catalogue.json is the single source of every panel's name, purpose, help text, keys, home and
// Panels group (MG-584). Its bytes are embedded into mg_core at configure time (src/CMakeLists.txt, as the MG-410
// design tokens), so the studio never reads a file for it and the text shown in the Panels tab, the panel help (MG-599)
// and the command palette (MG-598) is exactly the checked catalogue. Editing the JSON re-runs configure.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::shell {

struct IaPageInfo {
    std::string id, name, key, purpose;
};
struct IaGroup {
    std::string id, name, purpose;
};
struct IaItem {
    std::string id;     // e.g. "dock:dockMgl", "tab:dockComposer/brief", "panel:RegionLockPanel", "action:actionSave"
    std::string kind;   // dock, tab, page, area, dialog, menu, action, panel
    std::string name;
    std::string purpose;
    std::string help;   // plain words, at most 200 characters (governance.ia_catalogue)
    std::string keys;
    std::string homeType;    // studio, contextual, settings, panels, palette, retire
    std::string homeTarget;  // page id, "<page|header|start>/<region>", settings section, group id, ...
    std::string panelsGroup;  // empty when the item is not a panel
    std::string current;
    std::string movedBy;
    bool primary = false;
    bool reachable = false;  // "reachable_today"
    std::vector<std::string> covers;
};
struct IaCatalogue {
    std::vector<IaPageInfo> pages;
    std::vector<IaGroup> groups;  // Panels tab group order
    std::vector<IaItem> items;
    const IaItem* find(std::string_view id) const;
    const IaGroup* group(std::string_view id) const;
    // Items with a Panels group, in catalogue order.
    std::vector<const IaItem*> panels() const;
    std::vector<const IaItem*> panelsIn(std::string_view group) const;
};

// Parses catalogue text (schema_version 1). Refuses a missing section, an item without id, name or help (unless
// retired), a panel whose group is unknown or a duplicate id.
Result<IaCatalogue> parseIaCatalogue(std::string_view json);
// The embedded catalogue, parsed once. A defect in the embedded text is a build defect: the result is empty and
// iaCatalogueError() says why (the governance checker refuses such a catalogue before it is embedded).
const IaCatalogue& iaCatalogue();
std::string iaCatalogueError();
std::string_view embeddedIaCatalogueText();

}  // namespace mg::shell
