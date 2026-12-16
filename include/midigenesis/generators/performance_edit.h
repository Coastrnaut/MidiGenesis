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

Result<std::vector<Note>> editPerformance(const std::string& id, const std::vector<Note>& original,
                                          const StrategyInput& in, RandomStream& rng);
} // namespace mg::gen
