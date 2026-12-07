// See secret.h.
#include "secret.h"

#include <regex>

namespace mgevidence {

std::optional<std::size_t> secretLike(const std::vector<std::string>& argv) {
    static const std::regex text[] = {std::regex("sk-ant-"), std::regex("sk-[A-Za-z0-9_-]{20,}"),
                                      std::regex(R"(\bbearer\s+\S)", std::regex::icase), std::regex("AKIA[A-Z0-9]{16}")};
    static const std::regex option("(^|-)(key|token|password|secret)$", std::regex::icase);
    static const std::regex run("[A-Za-z0-9+=_-]{40,}");
    static const std::regex hex("[0-9a-f]{40}|[0-9a-f]{64}");
    static const std::regex upper("[A-Z]"), lower("[a-z]"), digit("[0-9]");
    for (std::size_t i = 0; i < argv.size(); ++i) {
        const std::string& t = argv[i];
        for (const auto& p : text)
            if (std::regex_search(t, p)) return i;
        if (i > 0 && argv[i - 1].rfind("--", 0) == 0 && std::regex_search(argv[i - 1].substr(2), option)) return i;
        for (std::sregex_iterator it(t.begin(), t.end(), run), end; it != end; ++it) {
            const std::string r = it->str();
            if (std::regex_match(r, hex)) continue;
            if (std::regex_search(r, upper) && std::regex_search(r, lower) && std::regex_search(r, digit)) return i;
        }
    }
    return std::nullopt;
}

}  // namespace mgevidence
