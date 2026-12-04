#pragma once
// Round 4 Settings window (MG-601). Qt-free table (mg_core) of the one Settings window: five sections (AI, Audio and
// MIDI, Appearance, Keyboard, Advanced) and their entries. Every former settings place is one entry in exactly the
// section the MG-584 catalogue (docs/lab/engineering/rounds/round4/ux/ia-catalogue.json) names as its Settings home, and every catalogue item
// homed in Settings is served by exactly one entry (no duplicate settings paths). Every entry is searchable by its
// label, section and keywords. Contract: specs/601-mg-601-settings-consolidation/contracts/settings-window.md.
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace mg::shell::settings {

enum class EntryKind : std::uint8_t {
    Page,     // a settings page embedded in the window (created when its section is first shown)
    Toggle,   // a check box bound to a checkable window command (object name in `target`)
    Choice,   // one radio button per window command of an exclusive group (`target`: comma-separated object names)
    Command   // a button running a window command that opens its own dialog (object name in `target`)
};

struct Section {
    std::string_view id, label, purpose;
};

struct Entry {
    std::string_view id, section, label, description, keywords;  // keywords: space-separated search words
    EntryKind kind;
    std::string_view target;
    std::vector<std::string_view> items;  // catalogue ids this entry serves
};

const std::vector<Section>& sections();
const std::vector<Entry>& entries();
const Section* findSection(std::string_view id);
const Entry* findEntry(std::string_view id);
std::vector<const Entry*> entriesOf(std::string_view section);
// The entry that serves a catalogue item (nullptr when none).
const Entry* entryForItem(std::string_view catalogueItem);
std::vector<std::string_view> targetsOf(const Entry& e);  // object names in `target`
// Case-insensitive search over label, description, section label and keywords; every word of the query must match.
// Results keep table order. An empty query matches nothing.
std::vector<const Entry*> search(std::string_view query);
std::vector<std::string> validate();

}  // namespace mg::shell::settings
