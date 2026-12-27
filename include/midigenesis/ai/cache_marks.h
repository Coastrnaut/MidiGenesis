#pragma once
// MG-1368 (CAP-0082): the places of one request that carry a prompt-cache breakpoint. One source for the Claude request
// body and the audit record, so what is recorded is what was marked.
#include <string>
#include <vector>
#include "midigenesis/ai/provider.h"

namespace mg::ai {
// Ordered subset of "system", "tools" and "turn:<n>". Empty unless req.cachePrefix: "system" when the system text is
// non-empty, "tools" when tools exist (MG-1330), "turn:<n>" when req.stableContextTurn is set and n < turns.size().
std::vector<std::string> cacheBreakpoints(const StructuredRequest& req);
}  // namespace mg::ai
