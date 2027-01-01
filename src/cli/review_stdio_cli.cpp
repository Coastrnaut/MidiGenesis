// MG-3698: `midigenesis review-stdio tools|check TOOL [--handoff]`, the review stdio adapter's listing and argument
// checks (scripts/experiments/review/morph_stdio.py). Contract: specs/3698-mg-3698-morph-stdio-schemas-cpp/contracts/
// review-stdio.md. Reads JSON on stdin; exit 0 ok, 2 refusal (exact text on stdout), 1 usage error (stderr).
#include <cstdio>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "midigenesis/orchestration/review_stdio.h"
#include "command_usage.h"

namespace mg::cli {

void writeReviewStdioUsage(std::ostream& os) {
    os << "usage: midigenesis review-stdio tools [--handoff] | check TOOL [--handoff]   (JSON on stdin)\n";
}

int runReviewStdioCommand(const std::vector<std::string>& args) {
    std::vector<std::string> words;
    bool handoff = false;
    for (const auto& a : args) {
        if (a == "--handoff") handoff = true;
        else words.push_back(a);
    }
    const bool isTools = words.size() == 1 && words[0] == "tools";
    const bool isCheck = words.size() == 2 && words[0] == "check";
    if (!isTools && !isCheck) {
        writeReviewStdioUsage(std::cerr);
        return 1;
    }
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    const std::string input{std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>()};
    const auto r = isTools ? orch::reviewstdio::tools(input, handoff) : orch::reviewstdio::check(words[1], input, handoff);
    if (r.exit == 1) {
        std::fprintf(stderr, "review-stdio: %s\n", r.text.c_str());
        return 1;
    }
    std::fwrite(r.text.data(), 1, r.text.size(), stdout);
    std::fflush(stdout);
    return r.exit;
}

}  // namespace mg::cli
