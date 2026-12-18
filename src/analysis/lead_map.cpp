// MG-3684: the industrial lead-lane map; see the header.
#include "midigenesis/analysis/lead_map.h"

#include <algorithm>
#include <cstddef>
#include <set>

#include "midigenesis/core/project.h"

namespace mg::factory::detail {  // the embedded text table generated from resources/MANIFEST.json (MG-3654)
struct EmbeddedGuide {
    const char* id;
    const unsigned char* data;
    std::size_t size;
};
extern const EmbeddedGuide kEmbeddedGuides[];
extern const std::size_t kEmbeddedGuideCount;
}  // namespace mg::factory::detail

namespace mg::analysis {

namespace {

Error formatError(std::size_t line, const std::string& message) {
    return Error{"lead_map.format", "line " + std::to_string(line) + ": " + message};
}

bool digits3(std::string_view s) {
    return s.size() == 3 && std::all_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; });
}

bool laneCode(std::string_view s) {
    return !s.empty() && s.size() <= 32 &&
           std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); });
}

bool hex64(std::string_view s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

std::vector<std::string> fields(const std::string& line) {
    std::vector<std::string> out(1);
    for (char c : line) {
        if (c == '\t') out.emplace_back();
        else out.back() += c;
    }
    return out;
}

}  // namespace

std::string embeddedResource(std::string_view manifestId) {
    for (std::size_t i = 0; i < factory::detail::kEmbeddedGuideCount; ++i) {
        const auto& e = factory::detail::kEmbeddedGuides[i];
        if (manifestId != e.id) continue;
        std::string text;
        for (std::size_t k = 0; k < e.size; ++k)
            if (e.data[k] != '\r') text += static_cast<char>(e.data[k]);  // a CRLF checkout embeds CR
        return text;
    }
    return {};
}

Result<LeadMap> readLeadMap(std::string_view raw) {
    std::string text;
    text.reserve(raw.size());
    for (char c : raw)
        if (c != '\r') text += c;
    if (text.empty() || text.back() != '\n') return formatError(0, "the map must end with a line end");
    LeadMap map;
    map.sha256 = sha256Hex(text);
    std::set<std::string> seen;
    std::size_t start = 0, lineNo = 0;
    while (start < text.size()) {
        const auto end = text.find('\n', start);
        const std::string line = text.substr(start, end - start);
        start = end + 1;
        ++lineNo;
        if (lineNo == 1) {
            if (line != kLeadMapHeader) return formatError(lineNo, std::string("the header must be: ") + kLeadMapHeader);
            continue;
        }
        const auto f = fields(line);
        if (f.size() != 4) return formatError(lineNo, "expected 4 tab-separated fields");
        if (!digits3(f[0])) return formatError(lineNo, "title must be three digits");
        if (!seen.insert(f[0]).second) return formatError(lineNo, "duplicate title " + f[0]);
        if (f[1].empty()) return formatError(lineNo, "empty lane (write unknown)");
        if (f[1] != "unknown" && !laneCode(f[1])) return formatError(lineNo, "lane must be letters and digits or unknown");
        if (!hex64(f[2])) return formatError(lineNo, "source_sha256 must be 64 lower-case hex digits");
        if (f[3].empty()) return formatError(lineNo, "empty reason");
        map.entries.push_back(LeadEntry{f[0], f[1] == "unknown" ? std::string() : f[1], f[2], f[3]});
    }
    if (map.entries.empty()) return formatError(lineNo, "no rows");
    return map;
}

const LeadEntry* findLead(const LeadMap& map, std::string_view title) {
    for (const auto& e : map.entries)
        if (e.title == title) return &e;
    return nullptr;
}

Result<LeadMap> industrialLeadMap() {
    static const Result<LeadMap> cached = []() -> Result<LeadMap> {
        const auto text = embeddedResource(kIndustrialLeadMapId);
        if (text.empty()) return Error{"lead_map.missing", "the build carries no factory.leadmap.industrial resource"};
        auto map = readLeadMap(text);
        if (!map.ok()) return map.error();
        auto value = std::move(map).take();
        value.id = kIndustrialLeadMapId;
        return value;
    }();
    return cached;
}

}  // namespace mg::analysis
