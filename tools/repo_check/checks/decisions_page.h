// The page of architecture decisions: several decision records in one file. A record starts at the comment line
// `<!-- decision: 0001-name -->` and ends at the next such line or at the end of the page. The rule file and the guides
// cite a record by that name or by its four digits. Text before the first record belongs to no record.
// The page is folded into docs/architecture/README.md under kPart (owner decision 97, phase 2 wave 1); read() looks
// only at that part, with its headings one level higher, as the page was before the fold.
#pragma once
#include <map>
#include <string>
#include <vector>

#include "checks/folded_doc.h"

namespace mg::repo_check::decisions {

inline constexpr const char* kPage = "docs/architecture/README.md";
inline constexpr const char* kPart = "## Reference: Architecture: layers, portability and decisions";

struct Page {
    std::map<std::string, std::string> records;  // name -> text, without the mark
    std::vector<std::string> doubled;            // names whose mark is there more than once
    int headings = 0;                            // lines that start with "## ADR ": must be one per record
    bool partFound = true;                       // false: kPart is not in the page (then no records)
};

inline Page read(const std::string& pageText) {
    const auto part = folded::foldedPart(pageText, kPart, folded::Form::Kept);
    Page page;
    if (!part) {
        page.partFound = false;
        return page;
    }
    const std::string& text = *part;
    const std::string open = "<!-- decision: ", close = " -->";
    std::string* record = nullptr;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(at, end - at);
        at = end + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.compare(0, 7, "## ADR ") == 0) ++page.headings;
        const bool mark = line.size() > open.size() + close.size() && line.compare(0, open.size(), open) == 0 &&
                          line.compare(line.size() - close.size(), close.size(), close) == 0;
        if (mark) {
            const std::string name = line.substr(open.size(), line.size() - open.size() - close.size());
            const auto [it, fresh] = page.records.emplace(name, std::string());
            if (!fresh) page.doubled.push_back(name);
            record = &it->second;
        } else if (record) {
            *record += line + "\n";
        }
    }
    return page;
}

// The link end of a record's heading, as GitHub makes it: "## ADR 0002: MGL lives in the core" gives
// "adr-0002-mgl-lives-in-the-core". Empty when the record has no heading.
inline std::string headingAnchor(const std::string& record) {
    const std::size_t at = record.compare(0, 3, "## ") == 0 ? 0 : record.find("\n## ");
    if (at == std::string::npos) return {};
    const std::size_t begin = at == 0 ? 3 : at + 4;
    std::string out;
    for (const char c : record.substr(begin, record.find('\n', begin) - begin)) {
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_') out += c;
        else if (c >= 'A' && c <= 'Z') out += static_cast<char>(c - 'A' + 'a');
        else if (c == ' ') out += '-';
    }
    return out;
}

}  // namespace mg::repo_check::decisions
