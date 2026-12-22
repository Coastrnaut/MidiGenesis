// See orchestration/s5a_findings.h (MG-3283).
#include "midigenesis/orchestration/s5a_findings.h"

#include <cctype>
#include <set>

namespace mg::orch {
namespace {

// "bar" or "bars" (any letter case, not inside a longer word) followed by optional spaces and an integer of at least 1.
bool citesBar(const std::string& text) {
    const auto low = [&](std::size_t i) { return static_cast<char>(std::tolower(static_cast<unsigned char>(text[i]))); };
    for (std::size_t i = 0; i + 3 <= text.size(); ++i) {
        if (low(i) != 'b' || low(i + 1) != 'a' || low(i + 2) != 'r') continue;
        if (i > 0 && std::isalpha(static_cast<unsigned char>(text[i - 1]))) continue;
        std::size_t j = i + 3;
        if (j < text.size() && low(j) == 's') ++j;
        while (j < text.size() && text[j] == ' ') ++j;
        long long n = 0;
        bool digits = false;
        while (j < text.size() && std::isdigit(static_cast<unsigned char>(text[j])) && n < 1'000'000) {
            n = n * 10 + (text[j] - '0');
            digits = true;
            ++j;
        }
        if (digits && n >= 1) return true;
    }
    return false;
}

}  // namespace

S5aFindingsCheck checkS5aFindings(const Json& reply, const std::vector<CriticFact>& sent) {
    S5aFindingsCheck out;
    if (!reply.isObject() || !reply["findings"].isArray()) return out;
    out.present = true;
    std::set<std::string> known;
    for (const CriticFact& f : sent) known.insert(f.id);
    int index = 0;
    for (const Json& f : reply["findings"].asArray()) {
        FindingCheck c;
        c.index = index++;
        if (!f.isObject()) {
            c.reasons.push_back("not an object");
            out.checks.push_back(std::move(c));
            continue;
        }
        const bool bar = (f["bar"].isInt() && f["bar"].asInt() >= 1) || (f["note"].isString() && !f["note"].asString().empty()) ||
                         (f["problem"].isString() && citesBar(f["problem"].asString())) || (f["change"].isString() && citesBar(f["change"].asString()));
        if (!bar) c.reasons.push_back("no bar or note");
        std::vector<std::string> ids;  // an entry that is not a string is named by its JSON text, so it is an unknown fact
        if (f["facts"].isArray())
            for (const Json& id : f["facts"].asArray()) ids.push_back(id.isString() ? id.asString() : id.dump());
        if (ids.empty()) c.reasons.push_back("no fact");
        for (const std::string& id : ids)
            if (!known.count(id)) c.reasons.push_back("unknown fact " + id);
        const bool sure = (f["uncertainty"].isString() && !f["uncertainty"].asString().empty()) ||
                          (f["confidence"].isNumber() && f["confidence"].asDouble(-1) >= 0.0 && f["confidence"].asDouble(-1) <= 1.0);
        if (!sure) c.reasons.push_back("no uncertainty");
        c.accepted = c.reasons.empty();
        if (c.accepted) ++out.accepted;
        out.checks.push_back(std::move(c));
    }
    return out;
}

Json S5aFindingsCheck::rejectedJson() const {
    Json arr = Json::array();
    for (const FindingCheck& c : checks) {
        if (c.accepted) continue;
        Json j = Json::object();
        j["index"] = c.index;
        Json r = Json::array();
        for (const std::string& s : c.reasons) r.push(s);
        j["reasons"] = r;
        arr.push(std::move(j));
    }
    return arr;
}

}  // namespace mg::orch
