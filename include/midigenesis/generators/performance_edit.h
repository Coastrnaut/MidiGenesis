#pragma once

#include "midigenesis/generators/math.h"

namespace mg::gen {

// Only the editable fields of an existing performance. Never invoke a phrase generator here.
struct PerformanceEditor {
    const char* fields;
    const char* effect;
    const char* constraint;
};
const PerformanceEditor* editorFor(const std::string& id);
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
