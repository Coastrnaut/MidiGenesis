// MG-741 (R6-210): critique fact matcher. See include/midigenesis/orchestration/critique_check_match.h.
#include "midigenesis/orchestration/critique_check_match.h"

#include <cctype>
#include <cmath>
#include <regex>

namespace mg::orch {

namespace {

std::string upperCopy(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

// Advice that states an expected measured value is a prediction (plan D5).
bool isPrediction(const CritiqueStatement& st) {
    static const std::regex advice(R"(\b(should|would|could|try|consider|expect)\b)", std::regex::icase);
    return st.number.has_value() && std::regex_search(st.text, advice);
}

const CritiqueFact* findFact(const std::vector<CritiqueFact>& facts, const std::string& kind, const std::string& metric) {
    for (const auto& f : facts)
        if (f.kind == kind && f.metric == metric) return &f;
    return nullptr;
}

const CritiqueSection* findSection(const CritiqueFactSet& set, const std::string& name) {
    for (const auto& s : set.sections)
        if (upperCopy(s.name) == upperCopy(name)) return &s;
    return nullptr;
}

std::string locatorText(const CritiqueStatement& st) {
    if (!st.locator.section.empty()) return st.locator.section;
    if (st.locator.bars)
        return "bars " + std::to_string(st.locator.bars->first) + "-" + std::to_string(st.locator.bars->second);
    return {};
}

CritiqueMatch matchOne(const CritiqueStatement& st, const CritiqueFactSet& set) {
    CritiqueMatch m;
    m.statement = st.index;
    m.stated = st.number;
    m.locator = locatorText(st);
    auto label = [&](const char* l, const char* r) {
        m.label = l;
        m.reason = r;
        return m;
    };
    // 1. not checkable (the splitter's reason kept); advice with an expected value needs post-change facts
    if (!st.checkable) {
        m.label = "not_checkable";
        m.reason = st.reason;
        return m;
    }
    const bool prediction = isPrediction(st);
    if (prediction && set.postFacts.empty()) return label("not_checkable", "prediction_without_post_facts");
    const std::vector<CritiqueFact>& pool = prediction ? set.postFacts : set.facts;
    // 2. unknown metric (never guessed)
    if (st.metric.empty()) return label("unsupported", "unknown_metric");
    // 3. the fact of the statement's kind
    const bool located = !st.locator.section.empty() || st.locator.bars.has_value();
    const bool aboveBelow = st.direction == "above" || st.direction == "below";
    const bool riseFall = st.direction == "rises" || st.direction == "falls";
    if (!st.number && !located && !aboveBelow) {
        if (riseFall) return label("unsupported", "no_fact");  // no fact kind records a change over time (D4)
        return label("not_checkable", "no_claim");
    }
    const CritiqueFact* fact = nullptr;
    if (located && !prediction)
        fact = findFact(pool, "located", st.metric);
    else if (aboveBelow && !prediction)
        fact = findFact(pool, "direction", st.metric);
    else
        fact = findFact(pool, "metric", st.metric);
    if (!fact) return label("unsupported", "no_fact");
    m.factId = fact->id;
    m.measured = fact->value;
    // 4. locator
    if (located && !prediction) {
        bool same = false;
        if (!st.locator.section.empty()) {
            same = upperCopy(st.locator.section) == upperCopy(fact->section);
        } else if (const CritiqueSection* s = findSection(set, fact->section)) {
            same = s->startBar <= st.locator.bars->first && st.locator.bars->second <= s->endBar;
        }
        if (!same) return label("contradicted", "locator");
    }
    // 5. direction
    if (aboveBelow && !prediction && fact->kind == "direction" && st.direction != fact->direction)
        return label("contradicted", "direction");
    // 6. number at the stated precision
    if (st.number && st.precision && std::fabs(*st.number - fact->value) > *st.precision + 1e-9)
        return label("contradicted", "number");
    return label("supported", "");
}

}  // namespace

std::vector<CritiqueMatch> matchCritique(const std::vector<CritiqueStatement>& statements, const CritiqueFactSet& facts) {
    std::vector<CritiqueMatch> out;
    out.reserve(statements.size());
    for (const auto& st : statements) out.push_back(matchOne(st, facts));
    return out;
}

std::string critiqueMatchesJson(const std::vector<CritiqueMatch>& matches) {
    Json arr = Json::array();
    for (const auto& m : matches) {
        Json o = Json::object();
        o["schema"] = "mg.critique.match/1";
        o["statement"] = static_cast<std::int64_t>(m.statement);
        o["label"] = m.label;
        o["reason"] = m.reason.empty() ? Json() : Json(m.reason);
        o["fact_id"] = m.factId.empty() ? Json() : Json(m.factId);
        o["stated"] = m.stated ? Json(*m.stated) : Json();
        o["measured"] = m.measured ? Json(*m.measured) : Json();
        o["locator"] = m.locator.empty() ? Json() : Json(m.locator);
        arr.push(o);
    }
    return arr.dump(1) + "\n";
}

CritiqueFactSet critiqueFactSetFromJson(const mg::Json& song) {
    CritiqueFactSet set;
    for (const auto& f : song["facts"].asArray()) {
        CritiqueFact c;
        c.id = f["id"].asString();
        c.kind = f["kind"].asString();
        c.metric = f["metric"].asString();
        c.section = f["section"].asString();
        c.direction = f["direction"].asString();
        c.value = f["value"].asDouble();
        c.median = f["median"].asDouble();
        set.facts.push_back(std::move(c));
    }
    for (const auto& s : song["sections"].asArray()) {
        CritiqueSection c;
        c.id = s["id"].asString();
        c.name = s["name"].asString();
        c.startBar = static_cast<int>(s["start_bar"].asInt());
        c.endBar = static_cast<int>(s["end_bar"].asInt());
        set.sections.push_back(std::move(c));
    }
    return set;
}

}  // namespace mg::orch
