// MG-747 (R6-159): critique check and commentary guard. See include/midigenesis/orchestration/critique_check_guard.h.
#include "midigenesis/orchestration/critique_check_guard.h"

#include <algorithm>
#include <cctype>

#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/orchestration/independent_critic.h"

namespace mg::orch {

namespace {

std::string upperName(const std::string& s) {
    std::string u;
    for (char c : s) u += c == ' ' ? '_' : static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return u;
}

// Does the located fact `f` sit where the statement says (named section, or a section whose bars hold the bar span)?
bool factAtLocator(const CritiqueFact& f, const CritiqueStatement& st, const CritiqueFactSet& set) {
    if (!st.locator.section.empty()) return upperName(st.locator.section) == upperName(f.section);
    if (!st.locator.bars) return false;
    for (const auto& s : set.sections)
        if (upperName(s.name) == upperName(f.section)) return s.startBar <= st.locator.bars->first && st.locator.bars->second <= s.endBar;
    return false;
}

// Plan D2: for a located statement, the located fact of its metric at the named place goes first, so the MG-741
// matcher (which takes the first located fact of the metric) compares the statement with the fact it refers to.
CritiqueFactSet orderedFor(const CritiqueStatement& st, const CritiqueFactSet& set) {
    CritiqueFactSet out = set;
    if (st.metric.empty() || (st.locator.section.empty() && !st.locator.bars)) return out;
    std::stable_partition(out.facts.begin(), out.facts.end(), [&](const CritiqueFact& f) {
        return f.kind == "located" && f.metric == st.metric && factAtLocator(f, st, set);
    });
    return out;
}

}  // namespace

CritiqueCheck checkCritique(const std::string& text, const CritiqueFactSet& facts, const CritiqueSplitOptions& options) {
    CritiqueCheck c;
    CritiqueSplitOptions opt = options;  // the fact set's section names are recognised unless the caller names others
    if (opt.extraSectionNames.empty())
        for (const auto& s : facts.sections) opt.extraSectionNames.push_back(s.name);
    c.statements = splitCritique(text, opt);
    for (const auto& st : c.statements) {
        auto m = matchCritique({st}, orderedFor(st, facts));
        c.matches.push_back(m.empty() ? CritiqueMatch{} : m.front());
    }
    for (const auto& m : c.matches) {
        if (m.label == "supported") ++c.counts.supported;
        else if (m.label == "contradicted") ++c.counts.contradicted;
        else if (m.label == "unsupported") ++c.counts.unsupported;
        else ++c.counts.notCheckable;
    }
    c.counts.total = c.matches.size();
    c.outcome = c.counts.contradicted + c.counts.unsupported == 0 ? "all_supported" : "unsupported_present";
    return c;
}

std::string markCritique(const std::string& text, const CritiqueCheck& check) {
    struct Ins {
        std::size_t at;
        std::string mark;
    };
    std::vector<Ins> ins;
    for (std::size_t i = 0; i < check.statements.size() && i < check.matches.size(); ++i) {
        const auto& m = check.matches[i];
        if (m.label != "contradicted" && m.label != "unsupported") continue;
        ins.push_back({std::min(check.statements[i].end, text.size()), " [" + m.label + ": " + m.reason + "]"});
    }
    std::stable_sort(ins.begin(), ins.end(), [](const Ins& a, const Ins& b) { return a.at > b.at; });  // right to left
    std::string out = text;
    for (const auto& x : ins) out.insert(x.at, x.mark);
    return out;
}

Json critiqueCountsJson(const CritiqueCounts& counts) {
    Json o = Json::object();
    o["supported"] = static_cast<std::int64_t>(counts.supported);
    o["contradicted"] = static_cast<std::int64_t>(counts.contradicted);
    o["unsupported"] = static_cast<std::int64_t>(counts.unsupported);
    o["not_checkable"] = static_cast<std::int64_t>(counts.notCheckable);
    o["total"] = static_cast<std::int64_t>(counts.total);
    return o;
}

Json critiqueCheckJson(const CritiqueCheck& check, const std::string& text) {
    Json o = Json::object();
    o["schema"] = kCritiqueCheckSchema;
    o["outcome"] = check.outcome;
    o["counts"] = critiqueCountsJson(check.counts);
    auto st = Json::parse(critiqueStatementsJson(check.statements));
    o["statements"] = st.ok() ? st.value() : Json::array();
    auto ms = Json::parse(critiqueMatchesJson(check.matches));
    o["matches"] = ms.ok() ? ms.value() : Json::array();
    o["marked"] = markCritique(text, check);
    return o;
}

CritiqueFactSet critiqueFactsFromScore(const Composition& score, const CriticReport& report) {
    CritiqueFactSet set;
    for (const auto& v : analysis::registryReport(score).values) {
        if (v.unknown) continue;
        CritiqueFact f;
        f.id = "M-" + v.id;
        f.kind = "metric";
        f.metric = v.id;
        f.value = v.value;
        set.facts.push_back(std::move(f));
    }
    for (const auto& s : score.sections) {
        CritiqueSection c;
        c.name = upperName(s.label);
        c.id = "S-" + c.name;
        c.startBar = s.startBar + 1;
        c.endBar = s.startBar + s.bars;
        set.sections.push_back(std::move(c));
    }
    for (std::size_t i = 0; i < report.findings.size(); ++i) {
        const auto& fd = report.findings[i];
        CritiqueFact f;
        f.id = "F" + std::to_string(i + 1);
        f.kind = "located";
        f.metric = fd.metric;
        f.value = fd.value;
        for (const auto& s : set.sections)
            if (s.startBar <= fd.bar && fd.bar <= s.endBar) {
                f.section = s.name;
                break;
            }
        set.facts.push_back(std::move(f));
    }
    return set;
}

Json critiqueFactSetJson(const CritiqueFactSet& facts) {
    Json fs = Json::array();
    for (const auto& f : facts.facts) {
        Json o = Json::object();
        o["id"] = f.id;
        o["kind"] = f.kind;
        o["metric"] = f.metric;
        o["value"] = f.value;
        if (!f.section.empty()) o["section"] = f.section;
        if (!f.direction.empty()) {
            o["direction"] = f.direction;
            o["median"] = f.median;
        }
        fs.push(o);
    }
    Json ss = Json::array();
    for (const auto& s : facts.sections) {
        Json o = Json::object();
        o["id"] = s.id;
        o["name"] = s.name;
        o["start_bar"] = static_cast<std::int64_t>(s.startBar);
        o["end_bar"] = static_cast<std::int64_t>(s.endBar);
        ss.push(o);
    }
    Json j = Json::object();
    j["facts"] = fs;
    j["sections"] = ss;
    return j;
}

std::vector<CritiqueCheck> checkCriticDiffClaims(const std::vector<CriticDiffChange>& changes, const CritiqueFactSet& facts) {
    std::vector<CritiqueCheck> out;
    for (const auto& ch : changes) out.push_back(checkCritique(ch.expected, facts));
    return out;
}

}  // namespace mg::orch
