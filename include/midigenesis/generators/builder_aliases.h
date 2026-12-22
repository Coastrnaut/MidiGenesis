#pragma once
// MG-2384 (extends MG-223): plain words for the 17 registered melodic builders of the catalogue: the six contour
// builders, the three phrase-pair builders (call and response, antecedent and consequent, question and answer) and the
// eight phrase forms of MG-224. A word is matched without regard to letter case, spaces, hyphens or underscores; a
// builder's own catalogue name resolves to itself; an unknown word is refused with motif.unknown_builder. Pure C++20,
// no Qt. Contract: specs/2384-mg-2384-extends-mg-223-motivic-transformation-library/contracts/.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::gen::motif {

struct BuilderAlias {
    std::string alias;     // a plain word
    std::string strategy;  // the catalogue id it stands for
    std::string family;    // contour | call_response | phrase_form
};

const std::vector<BuilderAlias>& builderAliases();

struct ResolvedBuilder {
    std::string strategy;
    std::string family;
};

std::string normaliseBuilderWord(std::string_view word);
Result<ResolvedBuilder> resolveBuilder(std::string_view word);

}  // namespace mg::gen::motif
