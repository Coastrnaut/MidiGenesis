#pragma once
// Model-facing MGL examples and reference (MG-163). Concise, original, canonical example plans (each proven by tests: loads,
// validates, previews, compiles deterministically, formats to itself, matches the schema) and a short Markdown reference
// (rules + examples + schema pin) for prompts. The reference text is pinned by SHA-256. Part of mg_core: no Qt, no I/O.
#include <string>
#include <vector>

namespace mg::mgl {

struct ModelExample {
    std::string id;       // identifier
    std::string purpose;  // one line
    std::string text;     // canonical MGL text (formatText output)
};

inline constexpr const char* kModelReferenceSha256 = "45b0aa17ae6bba93dce61b12814b6bca6720a5b4f4ec3d37ccc722e608404460";

const std::vector<ModelExample>& modelExamples();
std::string modelReference();

}  // namespace mg::mgl
