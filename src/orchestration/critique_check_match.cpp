// MG-741 (R6-210): critique fact matcher. See include/midigenesis/orchestration/critique_check_match.h.
#include "midigenesis/orchestration/critique_check_match.h"

#include <algorithm>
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

// Section names are compared without case, a space as '_'.
bool sameSectionName(std::string a, std::string b) {
    std::replace(a.begin(), a.end(), ' ', '_');
    std::replace(b.begin(), b.end(), ' ', '_');
    return upperCopy(a) == upperCopy(b);
}

// Do all these bars lie in one section of that name?
bool barsInSection(const CritiqueFactSet& set, const std::string& name, int first, int last) {
    return std::any_of(set.sections.begin(), set.sections.end(), [&](const CritiqueSection& s) {
        return sameSectionName(s.name, name) && s.startBar <= first && last <= s.endBar;
    });
}

// The splitter reads one word of letters, digits, '_' and '-' after "track", so only that part of a track's name is compared.
bool namesTrackOf(const CritiqueStatement& st, const CritiqueFact& f) {
    const auto end = std::find_if(f.track.begin(), f.track.end(), [](char c) { return !std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '-'; });
    const std::string word(f.track.begin(), end);
    return !word.empty() && upperCopy(st.locator.track) == upperCopy(word);
}

// The word itself, not the name the splitter reads after it: "the BASS track's density" names a track too.
bool speaksOfTrack(const CritiqueStatement& st) {
    static const std::regex word(R"(\btrack\b)", std::regex::icase);
    return std::regex_search(st.text, word);
}

// Is this located fact at the place the statement names?
bool atPlace(const CritiqueFact& f, const CritiqueStatement& st, const CritiqueFactSet& set) {
    const std::string& section = st.locator.section;
    const auto& bars = st.locator.bars;
    if (f.firstBar <= 0) return section.empty() ? barsInSection(set, f.section, bars->first, bars->second) : sameSectionName(section, f.section);
    if (bars && (bars->first != f.firstBar || bars->second != f.lastBar)) return false;
    return section.empty() || barsInSection(set, section, f.firstBar, f.lastBar);
}

bool numberFits(const CritiqueStatement& st, const CritiqueFact& f) {
    return !st.number || !st.precision || std::fabs(*st.number - f.value) <= *st.precision + 1e-9;
}

// The located fact a statement is about: the place first, then the number. Null when no fact is at the place.
const CritiqueFact* factAtPlace(const CritiqueStatement& st, const std::vector<CritiqueFact>& facts, const CritiqueFactSet& set) {
    // A word after "track" that is no fact's track ("the BASS track is ...") is not judged.
    const bool knownTrack = std::any_of(facts.begin(), facts.end(), [&](const CritiqueFact& f) { return namesTrackOf(st, f); });
    const CritiqueFact* first = nullptr;
    for (const auto& f : facts) {
        if (f.kind != "located" || f.metric != st.metric || !atPlace(f, st, set)) continue;
        if (knownTrack && !f.track.empty() && !namesTrackOf(st, f)) continue;
        if (numberFits(st, f)) return &f;
        if (!first) first = &f;
    }
    return first;
}

// Does the song have a section of the name the statement uses? True when it names none.
bool knowsSection(const CritiqueStatement& st, const CritiqueFactSet& set) {
    const std::string& name = st.locator.section;
    return name.empty() || std::any_of(set.sections.begin(), set.sections.end(), [&](const CritiqueSection& s) { return sameSectionName(s.name, name); }) ||
           std::any_of(set.facts.begin(), set.facts.end(), [&](const CritiqueFact& f) { return sameSectionName(f.section, name); });
}

// The first located fact of the statement's metric, anywhere in the song, with the statement's number.
const CritiqueFact* factWithNumber(const CritiqueStatement& st, const std::vector<CritiqueFact>& facts) {
    for (const auto& f : facts)
        if (f.kind == "located" && f.metric == st.metric && numberFits(st, f)) return &f;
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
    // A track without bars or a section: the song, or one finding of the track? (MG-4291)
    if (!located && speaksOfTrack(st)) return label("not_checkable", "track_without_place");
    const CritiqueFact* fact = nullptr;
    if (located && !prediction)
        fact = findFact(pool, "located", st.metric);
    else if (aboveBelow && !prediction)
        fact = findFact(pool, "direction", st.metric);
    else
        fact = findFact(pool, "metric", st.metric);
    if (!fact) return label("unsupported", "no_fact");
    // 4. locator: the fact at the named place. Without one, a number that was found elsewhere is at the wrong place; about any
    // other number, and about a section the song does not have, nothing is known.
    bool wrongPlace = false;
    if (located && !prediction) {
        fact = factAtPlace(st, pool, set);
        wrongPlace = !fact;
        if (wrongPlace && (!st.number || knowsSection(st, set))) fact = factWithNumber(st, pool);
        if (!fact) return label("unsupported", "no_finding_at_place");
    }
    m.factId = fact->id;
    m.measured = fact->value;
    if (wrongPlace) return label("contradicted", "locator");
    // 5. direction
    if (aboveBelow && !prediction && fact->kind == "direction" && st.direction != fact->direction)
        return label("contradicted", "direction");
    // 6. number at the stated precision
    if (!numberFits(st, *fact)) return label("contradicted", "number");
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
        c.track = f["track"].asString();
        c.firstBar = static_cast<int>(f["first_bar"].asInt());
        c.lastBar = std::max(c.firstBar, static_cast<int>(f["last_bar"].asInt()));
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
