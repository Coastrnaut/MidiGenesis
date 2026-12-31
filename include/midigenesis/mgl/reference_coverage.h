#pragma once
// MG-2689: the grammar statements the model reference leaves to docs/mgl/grammar.md. Data for the completeness check
// (tests/mgl/model_reference_statements_check.cpp) only, never part of the reference text, so the reference bytes and
// every plan prompt version stay as they are. Qt-free.
#include <string>
#include <vector>

namespace mg::mgl {

struct GrammarPageOnlyStatement {
    std::string keyword;  // the statement's leading keyword, unique
    std::string reason;   // one line: why the model reference does not show it
};

const std::vector<GrammarPageOnlyStatement>& referenceGrammarPageOnly();

}  // namespace mg::mgl
