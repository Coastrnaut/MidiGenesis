#pragma once
// MG-3698: the tool listing and argument checks of the review stdio adapter (scripts/experiments/review/morph_stdio.py),
// moved out of Python. Contract: specs/3698-mg-3698-morph-stdio-schemas-cpp/contracts/review-stdio.md. Qt-free, no I/O.
#include <string>
#include <string_view>

namespace mg::orch::reviewstdio {

// exit 0: ok (text is the listing for tools, empty for check); 2: refusal (text is the exact reply text);
// 1: usage error (text is the message, for stderr).
struct Outcome {
    int exit = 0;
    std::string text;
};

// nativeTools: the `tools` array of midigenesis_mcp's tools/list result, as Python's json.dumps wrote it.
Outcome tools(std::string_view nativeTools, bool handoff);

// tool: morph, morph.opportunities, chart.suggest, chart.review, chart.deliver or chart.experiment.
// request: {"arguments": A, "alnum": [selector keys whose string value Python's isalnum() accepts]}.
Outcome check(std::string_view tool, std::string_view request, bool handoff);

}  // namespace mg::orch::reviewstdio
