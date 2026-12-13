// The page of architecture decisions: several decision records in one file. A record starts at the comment line
// `<!-- decision: 0001-name -->` and ends at the next such line or at the end of the page. The rule file and the guides
// cite a record by that name or by its four digits. Text before the first record belongs to no record.
#pragma once
#include <map>
#include <string>
#include <vector>

namespace mg::repo_check::decisions {

inline constexpr const char* kPage = "docs/lab/reference/architecture/decisions.md";

struct Page {
    std::map<std::string, std::string> records;  // name -> text, without the mark
    std::vector<std::string> doubled;            // names whose mark is there more than once
    int headings = 0;                            // lines that start with "## ADR ": must be one per record
};

inline Page read(const std::string& text) {
    const std::string open = "<!-- decision: ", close = " -->";
    Page page;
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

}  // namespace mg::repo_check::decisions
