#pragma once
// MG-3780 (MG-1696 AC-2): every failed song generation gets exactly one class from a closed list of four, each with its
// own advice (retry, shorten or fix). Decided from the failure's stable code only. Qt-free, network-free (mg_core).
// Contract: specs/3780-mg-3780-studio-failure-class-adherence-card/contracts/failure-and-card.md.
#include <string>
#include <string_view>
#include <vector>

namespace mg::shell {

struct GenerationFailure {
    std::string id;          // provider | too_long | brief | generation
    std::string label;       // "AI service did not answer"
    std::string advice;      // retry | shorten | fix
    std::string adviceText;  // one sentence ending in "."
};

// The closed list, in rule order.
const std::vector<GenerationFailure>& generationFailureClasses();
// First matching rule: too_long (code contains too_long, too_large, overflow, too_many); provider (provider., claude.,
// ai.provider., ai.local., http., net. prefixes, or plan.no_json / plan.bad_json / plan.not_object /
// plan.retries_exhausted); brief (plan., brief, adherence.brief., gen.bad_ prefixes, or .invalid / .infeasible
// suffixes); otherwise generation (unknown and empty codes included).
GenerationFailure classifyGenerationFailure(std::string_view code);
// "<label>: <advice sentence>"
std::string generationFailureText(const GenerationFailure& f);

}  // namespace mg::shell
