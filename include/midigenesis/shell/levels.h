#pragma once
// Round 4 Simple and Professional levels (MG-602). Qt-free rule (mg_core) for which MG-584 catalogue items
// (docs/lab/engineering/rounds/round4/ux/ia-catalogue.json) the Simple level shows, building on the MG-394 Simple mode and the MG-395 level
// layouts. The level changes the view only: it never changes the song, a setting other than the level itself, or any
// hidden state, and every item hidden at Simple keeps a second way in (the Panels tab, the command palette, a menu or
// Settings), so no data is reachable only at Professional.
//
// Rule: an item is shown at Simple when it is primary, when new users use it, when its home is Settings (settings are
// never hidden) or when it is one of the documented overrides; every other item is Professional. Professional shows
// everything. Live objects that the catalogue does not list are shown at both levels.
#include <string_view>
#include <vector>

#include "midigenesis/shell/presentation.h"

namespace mg::shell::levels {

struct ItemFacts {
    std::string_view id;
    bool primary = false;
    bool newUser = false;
    std::string_view homeType;  // "studio", "contextual", "settings", "panels", "palette", "retire"
};

struct Override {
    std::string_view id;
    Level level;
    std::string_view reason;
};

const std::vector<Override>& overrides();
Level minimumLevel(const ItemFacts& f);
bool visibleAt(const ItemFacts& f, Level l);

// The catalogue items shown at the Simple level and every catalogue item (retired ones left out), as the rule gives
// them; the studio uses these tables at run time (the catalogue is a design document, not shipped) and the core check
// compares them with the rule over the catalogue in both directions.
const std::vector<std::string_view>& simpleItems();
const std::vector<std::string_view>& catalogueItems();
// Whether a catalogue item ("dock:<objectName>", "tab:<dock>/<tab>", "action:<objectName>", ...) is shown at `l`. Ids
// the catalogue does not list are shown at both levels.
bool itemVisibleAt(std::string_view catalogueId, Level l);

}  // namespace mg::shell::levels
