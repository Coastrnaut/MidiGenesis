#pragma once
// MG-1364 (FR-004, SC-003): the tempo and mood words that brief redaction keeps, exactly the list of
// specs/1364-mg-1364-privacy-provider-provider-request-send-preview-paylo-8/contracts/intent-words.md (the brief reader's
// own tempo and mood words, and a 2- or 3-digit number followed by "bpm"). Not a metric. Pure C++20, no Qt.
#include <string>
#include <string_view>
#include <vector>

namespace mg::ai {

// The tempo words, then the mood words, lower case, in the contract's order.
const std::vector<std::string>& intentWords();
// True when `term` (any case) is one of intentWords() or a tempo number such as "92bpm" or "120 bpm".
bool isIntentWord(std::string_view term);

}  // namespace mg::ai
