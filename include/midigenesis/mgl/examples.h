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

inline constexpr const char* kModelReferenceSha256 = "e769d2191a6466759219a8a0241164f8bcd4475fa62e45369cd84a70d8e38d15";

const std::vector<ModelExample>& modelExamples();
std::string modelReference();

}  // namespace mg::mgl
