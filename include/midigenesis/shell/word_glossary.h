#pragma once
// MG-1707 (CAP-0253): the studio words, one plain sentence each. Qt-free, network-free (mg_core).
// One list feeds the tooltips of the studio's main labels (each begins with the word's definition) and the "Studio
// words" section of docs/guides/quickstart.md (`- **<word>**: <definition>`, word for word).
// Contract: specs/1707-mg-1707-user-documentation-musician-present/contracts/studio-words.md.
#include <string>
#include <string_view>
#include <vector>

namespace mg::shell {

struct StudioWord {
    std::string_view term;        // the label text
    std::string_view definition;  // one sentence ending with a full stop
};

// Create, Edit, Arrange, Review, Studio, Panels, Simple, Professional (in this order).
const std::vector<StudioWord>& studioGlossary();
// The definition of `term`, or empty when the word is not in the glossary.
std::string_view glossaryDefinition(std::string_view term);
// definition + " " + hint (the definition alone when hint is empty; hint alone when the word is unknown).
std::string glossaryTooltip(std::string_view term, std::string_view hint);

}  // namespace mg::shell
