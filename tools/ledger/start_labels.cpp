// MG-1143 (CR-08): reader and checker of start-labels.tsv; see start_labels.h.
#include "start_labels.h"

#include "ledger.h"
#include "text.h"

#include <set>

namespace mgledger {

const std::vector<std::string>& startLabelVocabulary() {
    static const std::vector<std::string> v = {"PRE", "WIN", "X06", "T6", "AFTER-PAID-WINDOW"};
    return v;
}

namespace {

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> parts;
    size_t b = 0;
    for (;;) {
        const size_t t = line.find('\t', b);
        parts.push_back(line.substr(b, t == std::string::npos ? std::string::npos : t - b));
        if (t == std::string::npos) return parts;
        b = t + 1;
    }
}

}  // namespace

bool readStartLabels(const std::filesystem::path& file, const Value& features, std::map<std::string, StartLabel>& labels,
                     std::string& error) {
    const auto bytes = readFileBytes(file);
    if (!bytes) {
        error = "start-labels.tsv:0: missing file " + pathToUtf8(file);
        return false;
    }
    std::map<std::string, std::string> stateOf;
    if (features.isArray())
        for (const Value& f : features.arr) {
            const Value* id = f.isObject() ? f.find("id") : nullptr;
            const Value* st = f.isObject() ? f.find("state") : nullptr;
            if (id && id->isString()) stateOf[id->text] = st && st->isString() ? st->text : std::string();
        }
    const auto& vocab = startLabelVocabulary();
    std::set<std::string> seen;
    size_t lineNo = 0, b = 0;
    const std::string& s = *bytes;
    while (b < s.size()) {
        size_t e = s.find('\n', b);
        std::string line = s.substr(b, e == std::string::npos ? std::string::npos : e - b);
        b = e == std::string::npos ? s.size() : e + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        ++lineNo;
        const std::string at = "start-labels.tsv:" + std::to_string(lineNo) + ": ";
        if (lineNo == 1) {
            if (line != "id\tlabel\treason") {
                error = at + "bad header " + line;
                return false;
            }
            continue;
        }
        if (line.empty()) continue;
        const auto parts = splitTabs(line);
        if (parts.size() != 3 || parts[0].empty() || parts[1].empty() || parts[2].empty()) {
            error = at + "missing field " + line;
            return false;
        }
        const std::string &id = parts[0], &label = parts[1], &reason = parts[2];
        bool known = false;
        for (const auto& v : vocab) known = known || v == label;
        if (!known) {
            error = at + "unknown label " + label;
            return false;
        }
        if (!seen.insert(id).second) {
            error = at + "duplicate id " + id;
            return false;
        }
        const auto it = stateOf.find(id);
        if (it == stateOf.end()) {
            error = at + "id not in ledger " + id;
            return false;
        }
        if (it->second == "pass") continue;  // a row for a passed id is ignored
        labels[id] = {label, reason};
    }
    if (lineNo == 0) {
        error = "start-labels.tsv:1: bad header (empty file)";
        return false;
    }
    return true;
}

}  // namespace mgledger
