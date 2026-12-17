#pragma once

#include <set>
#include "midigenesis/generators/math.h"

namespace mg::gen {

// Only the editable fields of an existing performance. Never invoke a phrase generator here.
struct PolicyResult {
    int targetCount = 0;
    std::map<int,std::string> removed;
};
Json policyEditors();
Result<PolicyResult> applyPolicy(const Json& policy, const Json& context, int length,
                                 const std::set<int>& selected, JsonArray& notes);

// Original IDs are one-based input positions, even for a noncontiguous selection.
// The editor sees survivors only. No attack can appear without a source ID.
struct InputEdits {
    int targetCount = 0;
    Json rules;
    std::set<int> selection;
    bool percussion = false;
    bool declaredKey = false;
    JsonArray omissions;
};
Result<std::vector<Note>> editPerformance(const GeneratorRegistry& registry, const std::string& id,
                                          const std::vector<Note>& supplied, StrategyInput input,
                                          RandomStream& rng, InputEdits* edits);

struct PerformanceEditor {
    const char* fields;
    const char* effect;
    const char* constraint;
};
const PerformanceEditor* editorFor(const std::string& id);
// MG-3611 (F04 census): which adapter table answers editorFor(id): window | timing | passage | curve | drum | arp |
// bass | comp | table, or nullptr when the id has no existing-part adapter. Metadata only.
const char* editorSource(const std::string& id);
// MG-3611: the catalogue ids the morph policy accepts by name. Selectors only choose existing events (match.catalogue);
// actions change an existing section by two integer arguments. Both lists equal what applyPolicy accepts.
const std::vector<std::string>& policySelectorIds();
const std::vector<std::string>& policyActionIds();
inline bool percussionEditor(const std::string& id) {
    return id.starts_with("drums_") || id.starts_with("pc_") || id=="tr_drum_fill" ||
           id=="euclid_drum_layers" || id=="clave_son";
}
inline bool performanceEditor(const std::string& id) { return editorFor(id) != nullptr; }

Result<std::vector<Note>> editBassPerformance(const std::string& style, const Context& ctx,
                                              const std::vector<Note>& supplied, RandomStream& rng);
Result<std::vector<Note>> editChordPerformance(const CompSpec& spec, const Context& ctx,
                                               const std::vector<Note>& supplied, RandomStream& rng);
Result<std::vector<Note>> editDrumPerformance(const DrumSpec& spec, const Context& ctx,
                                              const std::vector<Note>& supplied, RandomStream& rng);
Result<std::vector<Note>> editArpPerformance(const ArpSpec& spec, const Context& ctx,
                                             const std::vector<Note>& supplied, RandomStream& rng);
} // namespace mg::gen
