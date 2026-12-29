#pragma once
// MG-1367 AC-2: no timing or allowance text in what the program sends. Finds the whole words "elapsed", "remaining" and
// "allowance" (ASCII case-insensitive; a letter, digit or underscore on either side makes it part of another word) in a
// request's system text, each turn's text, each tool result and each offered tool (description and input schema). Qt-free and pure: it reads the request only.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"

namespace mg::ai {

struct TimingMatch {
    std::string word;   // the matched word in lower case
    std::string place;  // "system", "turn <n>", "tool result <n>" (1-based, in request order) or "tool <name>"
    std::size_t offset = 0;
    bool operator==(const TimingMatch&) const = default;
};
// Matches in one text, with `place` set.
std::vector<TimingMatch> findTimingTerms(std::string_view text, std::string_view place);
// Matches over the whole request.
std::vector<TimingMatch> findTimingTerms(const StructuredRequest& request);

}  // namespace mg::ai
