#pragma once
// Outbound summary (MG-2528, extends MG-484): which parts of a request leave the computer and which musical tools the
// model may call, by name and count, never their content. Shown in the consent dialog before a remote job and kept in
// the dispatch record of every remote role task. Part of mg_core: no Qt, no network.
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"

namespace mg::ai {

struct OutboundField {
    std::string name;  // system | turns | earlier_tool_calls | tool_results | tools | output_limit | reasoning | response_format | grammar
    int count = 0;     // how many of them; the setting itself for output_limit
};
struct OutboundSummary {
    std::vector<OutboundField> fields;  // the parts present, in the order above
    std::vector<std::string> tools;     // names only
};
OutboundSummary outboundSummary(const StructuredRequest& req);
// One sentence in plain words, e.g. "instructions for the model; 1 message; no tools; at most 4096 output tokens".
std::string outboundSummaryText(const OutboundSummary& s);
Json outboundSummaryToJson(const OutboundSummary& s);  // {"fields": {name: count}, "tools": [names]}

// Every part any request of MidiGenesis can hold, in the same words: what a standing permission covers.
std::string outboundEveryPartText();

}  // namespace mg::ai
