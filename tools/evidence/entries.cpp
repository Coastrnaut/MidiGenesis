// See entries.h.
#include "entries.h"

#include "cli.h"
#include "experiments.h"
#include "pyfmt.h"

#include <regex>

namespace mgevidence {

std::optional<std::string> Entry::field(const std::string& name) const {
    auto it = fields.find(name);
    if (it == fields.end()) return std::nullopt;
    return it->second;
}

const Entry* Entries::find(const std::string& id) const {
    for (const auto& e : list)
        if (e.id == id) return &e;
    return nullptr;
}

std::vector<std::string> pyList(const std::optional<std::string>& value) {
    const std::string v = pyStrip(value.value_or(""));
    std::vector<std::string> out;
    if (v.empty() || startsWith(asciiLower(v), "none")) return out;
    std::size_t start = 0;
    for (;;) {
        const std::size_t c = v.find(',', start);
        const std::string t = pyStrip(v.substr(start, c == std::string::npos ? std::string::npos : c - start));
        if (!t.empty()) out.push_back(t);
        if (c == std::string::npos) break;
        start = c + 1;
    }
    return out;
}

namespace {

// `^## (E\d+)\s*$` on one line: the id, or empty.
std::string headingId(const std::string& line) {
    if (!startsWith(line, "## E")) return {};
    std::size_t i = 4;
    while (i < line.size() && line[i] >= '0' && line[i] <= '9') ++i;
    if (i == 4) return {};
    if (!pyStrip(line.substr(i)).empty()) return {};
    return line.substr(3, i - 3);
}

// FIELD `^- \*\*(.+?)\*\*: (.*)$`: name and value, stripped.
bool fieldOf(const std::string& line, std::string& name, std::string& value) {
    if (!startsWith(line, "- **")) return false;
    const std::size_t at = line.find("**: ", 5);
    if (at == std::string::npos) return false;
    name = pyStrip(line.substr(4, at - 4));
    value = pyStrip(line.substr(at + 4));
    return true;
}

}  // namespace

Entries loadEntries(const fs::path& root) {
    const auto text = readTextLf(root / kExperimentsFile);
    if (!text) throw EvidenceError(kExitIo, "evidence.io.experiments", std::string("cannot read ") + kExperimentsFile);
    Entries out;
    static const std::regex indexRow(R"re(^\| \[(E[0-9]+)\]\(#e[0-9]+\) \|.*\| `([0-9a-f]{64})` \|[ \t\r\f\v]*$)re");
    const auto lines = splitLf(*text);
    for (const auto& l : lines) {
        std::smatch m;
        if (std::regex_match(l, m, indexRow)) out.index[m[1].str()] = m[2].str();
    }
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string id = headingId(lines[i]);
        if (id.empty()) continue;
        std::size_t j = i + 1;
        while (j < lines.size() && !startsWith(lines[j], "## ")) ++j;
        std::string joined;
        for (std::size_t k = i; k < j; ++k) joined += (k > i ? "\n" : "") + lines[k];
        while (!joined.empty() && joined.back() == '\n') joined.pop_back();
        Entry e;
        e.id = id;
        e.number = id.substr(1);
        e.text = joined;
        for (const auto& l : splitLf(joined)) {
            std::string n, v;
            if (fieldOf(l, n, v)) e.fields[n] = v;
        }
        e.sha256 = sha256(joined);
        if (auto it = out.index.find(id); it != out.index.end()) e.indexSha256 = it->second;
        e.weight = pyStrip(e.field("Evidence weight").value_or(""));
        const std::string family = pyStrip(e.field("Claim family (Holm)").value_or(""));
        if (!(family.empty() || startsWith(asciiLower(family), "none") || family == "-")) e.family = pySplit(family)[0];
        e.moves = pyList(e.field("Claim reasons it may move"));
        e.methods = pyList(e.field("Methods (R6-127 ids)"));
        const std::string rule = pyStrip(e.field("Support predicate").value_or(""));
        if (!rule.empty()) e.supportRule = rule;
        bool replaced = false;
        for (auto& old : out.list)
            if (old.id == id) {
                old = e;
                replaced = true;
            }
        if (!replaced) out.list.push_back(std::move(e));
    }
    return out;
}

std::string titleOf(const Entry& e) {
    const auto lines = splitLf(e.text);
    for (std::size_t i = 1; i < lines.size(); ++i) {
        const auto& l = lines[i];
        if (startsWith(l, "**") && endsWith(l, "**")) {
            std::size_t b = 0, x = l.size();
            while (b < x && l[b] == '*') ++b;
            while (x > b && l[x - 1] == '*') --x;
            return l.substr(b, x - b);
        }
    }
    return "";
}

std::optional<std::string> rulesSha256(const fs::path& root) {
    std::error_code ec;
    if (!fs::is_regular_file(root / kRulesFile, ec)) return std::nullopt;
    const auto t = readTextLf(root / kRulesFile);
    if (!t) return std::nullopt;
    return sha256(*t);
}

}  // namespace mgevidence
