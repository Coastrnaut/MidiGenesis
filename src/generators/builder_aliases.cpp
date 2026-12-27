// MG-2384: see include/midigenesis/generators/builder_aliases.h.
#include "midigenesis/generators/builder_aliases.h"

#include <cctype>

namespace mg::gen::motif {

const std::vector<BuilderAlias>& builderAliases() {
    static const std::vector<BuilderAlias> table = {
        {"arch", "contour_arch", "contour"},
        {"rise and fall", "contour_arch", "contour"},
        {"rising line", "contour_ascending", "contour"},
        {"ascending", "contour_ascending", "contour"},
        {"falling line", "contour_descending", "contour"},
        {"descending", "contour_descending", "contour"},
        {"flat line", "contour_flat", "contour"},
        {"static line", "contour_flat", "contour"},
        {"inverted arch", "contour_inverted_arch", "contour"},
        {"valley", "contour_inverted_arch", "contour"},
        {"wave", "contour_wave", "contour"},
        {"undulating line", "contour_wave", "contour"},
        {"call and response", "call_response", "call_response"},
        {"call response", "call_response", "call_response"},
        {"antecedent and consequent", "antecedent_consequent", "call_response"},
        {"period pair", "antecedent_consequent", "call_response"},
        {"question and answer", "question_answer", "call_response"},
        {"sentence", "phrase_sentence", "phrase_form"},
        {"contrasting period", "phrase_contrasting_period", "phrase_form"},
        {"compound period", "phrase_compound_period", "phrase_form"},
        {"double period", "phrase_compound_period", "phrase_form"},
        {"rounded", "phrase_rounded", "phrase_form"},
        {"rounded phrase", "phrase_rounded", "phrase_form"},
        {"sequence to cadence", "phrase_sequence_to_cadence", "phrase_form"},
        {"sequential phrase", "phrase_sequence_to_cadence", "phrase_form"},
        {"expansion", "phrase_antecedent_expansion", "phrase_form"},
        {"expanded antecedent", "phrase_antecedent_expansion", "phrase_form"},
        {"elision", "phrase_elision", "phrase_form"},
        {"phrase overlap", "phrase_elision", "phrase_form"},
        {"truncation", "phrase_truncation", "phrase_form"},
        {"truncated phrase", "phrase_truncation", "phrase_form"},
    };
    return table;
}

std::string normaliseBuilderWord(std::string_view word) {
    std::string out;
    for (char c : word) {
        if (c == ' ' || c == '-' || c == '_' || c == '\t') continue;
        out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    return out;
}

Result<ResolvedBuilder> resolveBuilder(std::string_view word) {
    const std::string w = normaliseBuilderWord(word);
    if (!w.empty())
        for (const BuilderAlias& a : builderAliases())
            if (normaliseBuilderWord(a.alias) == w || normaliseBuilderWord(a.strategy) == w)
                return ResolvedBuilder{a.strategy, a.family};
    return Result<ResolvedBuilder>::fail("motif.unknown_builder", "no melodic builder is called '" + std::string(word) + "'");
}

}  // namespace mg::gen::motif
