// MG-755 (R6-248): core.r6_metric_catalog_comment (RP-168 N10). The comment on the metricCatalog() declaration in
// include/midigenesis/analysis/analysis.h must state the catalogue size as its only number and name the metric
// registry; the number must equal metricCatalog().size(). Self-checked on doctored comments (wrong count, no number,
// no registry name). Qt-free; reads one committed header; offline.
// Usage: r6_metric_catalog_comment_check <path of analysis.h>.
#include "mg_test_main.h"

#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"

namespace {

// Empty when the comment states `size` as its only integer and contains "metric registry"; otherwise the reason.
std::string checkComment(const std::string& comment, std::size_t size) {
    std::vector<std::string> numbers;
    for (std::size_t i = 0; i < comment.size();) {
        if (std::isdigit(static_cast<unsigned char>(comment[i]))) {
            std::size_t j = i;
            while (j < comment.size() && std::isdigit(static_cast<unsigned char>(comment[j]))) ++j;
            numbers.push_back(comment.substr(i, j - i));
            i = j;
        } else {
            ++i;
        }
    }
    if (numbers.empty()) return "the comment states no number";
    if (numbers.size() > 1) return "the comment states more than one number";
    if (comment.find("metric registry") == std::string::npos) return "the comment does not name the metric registry";
    if (numbers[0] != std::to_string(size)) return "the comment states " + numbers[0] + " but the catalogue has " + std::to_string(size);
    return {};
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_metric_catalog_comment_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("r6_metric_catalog_comment_check: FAIL usage: <analysis.h>\n");
        return 1;
    }
    const std::size_t size = mg::analysis::metricCatalog().size();

    // Self-checks on doctored comments.
    struct Doctored { const char* text; const char* expect; };
    const Doctored doctored[] = {
        {"// >= 30 named metrics; the metric registry holds the rest", "but the catalogue has"},
        {"// the named metrics; the metric registry holds the rest", "no number"},
        {"// the 39 named metrics", "metric registry"},
    };
    for (const auto& d : doctored) {
        const std::string why = checkComment(d.text, size == 30 ? 31 : size);
        if (why.find(d.expect) == std::string::npos) {
            std::printf("r6_metric_catalog_comment_check: FAIL self-check '%s' gave '%s'\n", d.text, why.c_str());
            return 1;
        }
    }
    std::printf("self-checks: 3 doctored comments refused\n");

    std::ifstream in(argv[1], std::ios::binary);
    if (!in) {
        std::printf("r6_metric_catalog_comment_check: FAIL cannot read the header\n");
        return 1;
    }
    std::string line, comment;
    bool found = false;
    while (std::getline(in, line)) {
        if (line.find("metricCatalog()") == std::string::npos || line.find("const std::vector<MetricInfo>&") == std::string::npos) continue;
        const auto at = line.find("//");
        comment = at == std::string::npos ? std::string() : line.substr(at);
        found = true;
        break;
    }
    if (!found) {
        std::printf("r6_metric_catalog_comment_check: FAIL no metricCatalog() declaration found\n");
        return 1;
    }
    std::printf("comment: %s\ncatalogue size: %zu\n", comment.c_str(), size);
    if (const std::string why = checkComment(comment, size); !why.empty()) {
        std::printf("r6_metric_catalog_comment_check: FAIL %s\n", why.c_str());
        return 1;
    }
    std::printf("r6_metric_catalog_comment_check: OK\n");
    return 0;
}
