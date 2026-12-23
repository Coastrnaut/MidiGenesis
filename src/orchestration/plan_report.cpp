// MG-1982: see include/midigenesis/orchestration/plan_report.h.
#include "midigenesis/orchestration/plan_report.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <set>

#include "midigenesis/core/score.h"
#include "midigenesis/core/text.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/orchestration/song_layers.h"
#include "midigenesis/theory/theory.h"

namespace mg::orch {

namespace {

constexpr double kLengthTolerance = 0.10;
constexpr std::size_t kMaxRows = 200;

// Lower case, '_' as a space.
std::string plainWords(std::string_view s) {
    std::string out = text::asciiLower(s);
    std::replace(out.begin(), out.end(), '_', ' ');
    return out;
}

bool contains(const std::string& text, const std::string& part) { return !part.empty() && text.find(part) != std::string::npos; }

// The role a person means by a common name.
std::string usualRole(const std::string& instrument) {
    if (contains(instrument, "key")) return "piano";
    if (contains(instrument, "voice") || contains(instrument, "vocal") || contains(instrument, "melody")) return "lead";
    return {};
}

std::string trackRole(const mgl::TrackStmt& t) {
    if (t.role) return plainWords(*t.role);
    if (t.instrument)
        if (auto profile = theory::findInstrument(*t.instrument); profile.ok()) return plainWords(roleName(profile.value().role));
    return {};
}

// The name of the first track that plays `wanted`, or "". Tracks in `others` are left out: they have the name of another instrument.
std::string trackPlaying(const mgl::Document& plan, const std::string& wanted, const std::set<std::string>& others) {
    const std::string wish = plainWords(wanted), usual = usualRole(wish);
    for (const auto& t : plan.tracks) {
        if (others.count(t.name) != 0) continue;
        const std::string role = trackRole(t);
        if (contains(plainWords(t.name), wish) || contains(plainWords(t.instrument.value_or("")), wish)) return t.name;
        if (contains(role, wish) || contains(wish, role) || (!usual.empty() && role == usual)) return t.name;
    }
    return {};
}

// The track of each instrument of the brief, or "". The request of a song with a chosen number of layers names the tracks, so these
// names count first; two equal instruments then have two tracks.
std::vector<std::string> tracksOfInstruments(const mgl::Document& plan, const PlanBrief& brief) {
    const auto inPlan = [&plan](const std::string& name) {
        return std::any_of(plan.tracks.begin(), plan.tracks.end(), [&](const mgl::TrackStmt& t) { return t.name == name; });
    };
    std::vector<std::string> tracks(brief.instruments.size());
    std::set<std::string> found;
    if (!layerNamesText(brief).empty()) {
        const std::vector<std::string> given = layerTrackNames(brief.instruments);
        for (std::size_t i = 0; i < given.size(); ++i)
            if (inPlan(given[i])) {
                tracks[i] = given[i];
                found.insert(given[i]);
            }
    }
    for (std::size_t i = 0; i < tracks.size(); ++i)
        if (tracks[i].empty()) tracks[i] = trackPlaying(plan, brief.instruments[i], found);
    return tracks;
}

std::string metre(int numerator, int denominator) { return std::to_string(numerator) + "/" + std::to_string(denominator); }

PlanPart compared(std::string part, std::string brief, std::string plan) {
    const char* result = plan.empty() ? kPartBriefUsed : plainWords(plan) == plainWords(brief) ? kPartKept : kPartChanged;
    return {std::move(part), std::move(brief), std::move(plan), result};
}

// MG-3986: the keys are compared as they are read, so "F#m" and F# minor are the same key. A text that is no key is compared as text.
PlanPart comparedKey(const std::string& brief, const mgl::Document& plan) {
    PlanPart row = compared("key", brief, plan.key ? plan.key->tonic + " " + plan.key->mode : std::string());
    if (!plan.key) return row;
    const auto wanted = planKeyFromText(brief);
    if (!wanted.ok()) return row;
    const auto a = theory::pitchClassFromName(wanted.value().tonic), b = theory::pitchClassFromName(plan.key->tonic);
    const bool same = a.ok() && b.ok() && a.value() == b.value() && plainWords(wanted.value().mode) == plainWords(plan.key->mode);
    row.result = same ? kPartKept : kPartChanged;
    return row;
}

// ---- statements of a plan text ----

struct Statement {
    std::string keyword, name, text;
    bool used = false;
};

bool isWordCharacter(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; }

// Removes comments and writes every run of spaces as one space; line breaks stay.
std::string withoutComments(std::string_view text) {
    std::string out;
    bool quoted = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '"') quoted = !quoted;
        if (c == '\n') quoted = false;  // a text in quotes ends with its line
        if (!quoted && c == '/' && i + 1 < text.size() && text[i + 1] == '/') {
            while (i < text.size() && text[i] != '\n') ++i;
            if (i < text.size()) out += '\n';
            continue;
        }
        if (!quoted && c == '/' && i + 1 < text.size() && text[i + 1] == '*') {
            const std::size_t end = text.find("*/", i + 2);
            if (end == std::string_view::npos) break;
            i = end + 1;
            continue;
        }
        if (c == ' ' || c == '\t' || c == '\r') {
            if (!out.empty() && out.back() != ' ' && out.back() != '\n') out += ' ';
            continue;
        }
        out += c;
    }
    return out;
}

// The text without the spaces that stand beside a sign, which mean nothing to the plan language. Texts in quotes stay as they are.
// Round brackets and the colon are no such signs: they belong to a word or a number (C7(b9) is a chord, C7 (b9) is an error).
std::string withoutIdleSpaces(const std::string& text) {
    const auto isSign = [](char c) { return std::string_view("{}[];,|=").find(c) != std::string_view::npos; };
    std::string out;
    bool quoted = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '"') quoted = !quoted;
        const bool idle = c == ' ' && !quoted && (out.empty() || i + 1 == text.size() || isSign(out.back()) || isSign(text[i + 1]));
        if (!idle) out += c;
    }
    return out;
}

std::string firstWord(const std::string& line, std::size_t& at) {
    while (at < line.size() && line[at] == ' ') ++at;
    const std::size_t from = at;
    while (at < line.size() && isWordCharacter(line[at])) ++at;
    return line.substr(from, at - from);
}

// CHANNELS starts a statement too, but the plan language does not reserve the word.
bool startsStatement(const std::string& word) { return mgl::isKeyword(word) || word == "CHANNELS"; }

// SECTION and TRACK never stand inside another statement, so they also end one whose closing brace is missing.
bool neverInside(const std::string& keyword) { return keyword == "SECTION" || keyword == "TRACK"; }

std::vector<Statement> statementsOf(std::string_view text) {
    std::vector<Statement> out;
    const std::string clean = withoutComments(text);
    int depth = 0;
    std::size_t from = 0;
    while (from < clean.size()) {
        std::size_t end = clean.find('\n', from);
        if (end == std::string::npos) end = clean.size();
        std::string line = clean.substr(from, end - from);
        from = end + 1;
        while (!line.empty() && line.back() == ' ') line.pop_back();
        if (line.empty()) continue;
        std::size_t at = 0;
        const std::string keyword = firstWord(line, at);
        if (startsStatement(keyword) && (depth <= 0 || neverInside(keyword))) {
            depth = 0;
            out.push_back({keyword, firstWord(line, at), {}});
        }
        if (out.empty()) continue;  // text before the first statement
        out.back().text += line + ' ';
        bool quoted = false;
        for (char c : line) {
            if (c == '"') quoted = !quoted;
            if (quoted) continue;
            if (c == '{') ++depth;
            if (c == '}') --depth;
        }
    }
    for (auto& s : out)  // a number after TEMPO, MGL or METER is a value, not a name
        if (s.name.empty() || std::isdigit(static_cast<unsigned char>(s.name.front())) || s.keyword == "KEY") s.name.clear();
    return out;
}

}  // namespace

std::vector<PlanPart> planTranslation(const PlanDraft& draft, const mgl::Document& plan) {
    const PlanBrief& brief = draft.brief;
    std::vector<PlanPart> out;
    if (!brief.key.empty()) out.push_back(comparedKey(brief.key, plan));
    const auto unlessDefault = [](PlanPart row, bool isDefault) {
        if (isDefault) row.result = kPartDefault;
        return row;
    };
    out.push_back(unlessDefault(compared("tempo", std::to_string(brief.tempoBpm),
                           plan.tempos.empty() ? std::string() : std::to_string(static_cast<int>(plan.tempos.front().bpm + 0.5))),
                                draft.defaults.tempo));
    out.push_back(unlessDefault(compared("metre", metre(brief.meterNumerator, brief.meterDenominator),
                           plan.meters.empty() ? std::string() : metre(plan.meters.front().numerator, plan.meters.front().denominator)),
                                draft.defaults.metre));
    if (brief.targetSeconds > 0) {
        int bars = 0;
        for (const auto& s : plan.sections) bars += s.bars;
        const double seconds = estimatePlanSeconds(bars, brief.tempoBpm, brief.meterNumerator, brief.meterDenominator);
        const bool near = std::abs(seconds - brief.targetSeconds) <= kLengthTolerance * brief.targetSeconds;
        out.push_back({"length", std::to_string(brief.targetSeconds) + " s", std::to_string(static_cast<int>(seconds + 0.5)) + " s", near ? kPartKept : kPartChanged});
    } else if (draft.defaults.statedBars > 0) {  // MG-4136: a length in bars from the brief's text, kept within one bar per section
        int bars = 0;
        for (const auto& s : plan.sections) bars += s.bars;
        const int slack = std::max(1, static_cast<int>(plan.sections.size()));
        const bool near = std::abs(bars - draft.defaults.statedBars) <= slack;
        out.push_back({"length", std::to_string(draft.defaults.statedBars) + " bars", std::to_string(bars) + " bars", near ? kPartKept : kPartChanged});
    }
    if (brief.layers != 0) out.push_back(compared("layers", std::to_string(brief.layers), std::to_string(plan.tracks.size())));  // MG-3538
    const std::vector<std::string> tracks = tracksOfInstruments(plan, brief);
    for (std::size_t k = 0; k < tracks.size(); ++k) {
        const std::string &i = brief.instruments[k], &track = tracks[k];
        out.push_back({"instrument " + i, i, track.empty() ? std::string() : "track " + track, track.empty() ? kPartDropped : kPartKept});
    }
    std::vector<bool> taken(plan.sections.size(), false);  // a label may occur more than once
    for (const auto& wanted : draft.sections) {
        PlanPart row{"section " + wanted.label, std::to_string(wanted.bars) + " bars", "", kPartDropped};
        for (std::size_t i = 0; i < plan.sections.size(); ++i) {
            if (taken[i] || plainWords(plan.sections[i].name) != plainWords(wanted.label)) continue;
            taken[i] = true;
            row.plan = std::to_string(plan.sections[i].bars) + " bars";
            row.result = plan.sections[i].bars == wanted.bars ? kPartKept : kPartChanged;
            break;
        }
        out.push_back(unlessDefault(std::move(row), draft.defaults.sections));
    }
    if (!brief.genre.empty()) out.push_back({"genre", brief.genre, "", kPartNotChecked});
    if (!brief.mood.empty()) out.push_back({"mood", brief.mood, "", kPartNotChecked});
    for (std::size_t i = 0; i < brief.constraints.size(); ++i) out.push_back({"wish " + std::to_string(i + 1), "(free text)", "", kPartNotChecked});
    if (out.size() > kMaxRows) out.resize(kMaxRows);
    return out;
}

std::string planTranslationText(const std::vector<PlanPart>& parts) {
    std::string s;
    for (const auto& p : parts) {
        if (p.result != kPartChanged && p.result != kPartDropped) continue;
        s += (s.empty() ? "" : "; ") + p.part + " " + p.result;
        if (p.result == kPartChanged) s += " (" + p.brief + " to " + p.plan + ")";
    }
    return s;
}

std::string planValuesUsedText(const std::vector<PlanPart>& parts) {
    std::string tempo, metreText;
    for (const auto& p : parts) {
        if (p.result != kPartPlanUsed) continue;
        if (p.part == "tempo") tempo = p.plan + " BPM";
        if (p.part == "metre") metreText = p.plan;
    }
    if (tempo.empty() && metreText.empty()) return {};
    if (metreText.empty()) return "Tempo " + tempo + " from the plan.";
    if (tempo.empty()) return "Metre " + metreText + " from the plan.";
    return "Tempo " + tempo + " and metre " + metreText + " from the plan.";
}

std::string planAddedText(const std::vector<PlanPart>& parts) {
    std::string s;
    for (const auto& p : parts) {
        if (p.result == kPartAdded) s += (s.empty() ? "" : " ") + ("The program added " + p.plan + ".");
        if (p.result == kPartShared) s += (s.empty() ? "" : " ") + p.plan + ".";
    }
    return s;
}

Json planTranslationJson(const std::vector<PlanPart>& parts) {
    Json list = Json::array();
    for (const auto& p : parts) {
        Json o = Json::object();
        o["part"] = Json(p.part);
        o["brief"] = Json(p.brief);
        o["plan"] = Json(p.plan);
        o["result"] = Json(p.result);
        list.push(o);
    }
    return list;
}

std::vector<PlanPart> planTranslationFromJson(const Json& list) {
    std::vector<PlanPart> out;
    if (!list.isArray()) return out;
    for (const auto& o : list.asArray())
        if (o.isObject()) out.push_back({o["part"].asString(), o["brief"].asString(), o["plan"].asString(), o["result"].asString()});
    return out;
}

std::vector<StatementChange> compareStatements(std::string_view before, std::string_view after) {
    const std::vector<Statement> first = statementsOf(before);
    std::vector<Statement> second = statementsOf(after);
    std::vector<StatementChange> out;
    for (const auto& old : first) {
        auto match = std::find_if(second.begin(), second.end(),
                                  [&](const Statement& s) { return !s.used && s.keyword == old.keyword && s.name == old.name; });
        if (match == second.end()) {
            out.push_back({old.keyword, old.name, "dropped"});
            continue;
        }
        match->used = true;
        if (withoutIdleSpaces(match->text) != withoutIdleSpaces(old.text)) out.push_back({old.keyword, old.name, "repaired"});
    }
    for (const auto& s : second)
        if (!s.used) out.push_back({s.keyword, s.name, "added"});
    if (out.size() > kMaxRows) out.resize(kMaxRows);
    return out;
}

std::string planRepairText(const PlanRepairReport& report) {
    std::string s;
    for (const auto& c : report.changes)
        if (c.change == "dropped") s += (s.empty() ? "" : ", ") + c.statement + (c.name.empty() ? "" : " " + c.name);
    return s;
}

Json planRepairJson(const PlanRepairReport& report) {
    Json checks = Json::array(), changes = Json::array();
    for (const auto& f : report.failedChecks) {
        Json o = Json::object();
        o["code"] = Json(f.code);
        o["where"] = Json(f.where);
        o["message"] = Json(f.message);
        checks.push(o);
    }
    for (const auto& c : report.changes) {
        Json o = Json::object();
        o["statement"] = Json(c.statement);
        o["name"] = Json(c.name);
        o["change"] = Json(c.change);
        changes.push(o);
    }
    Json j = Json::object();
    j["failed_checks"] = checks;
    j["changes"] = changes;
    return j;
}

PlanRepairReport planRepairFromJson(const Json& j) {
    PlanRepairReport r;
    if (!j.isObject()) return r;
    if (j["failed_checks"].isArray())
        for (const auto& o : j["failed_checks"].asArray()) r.failedChecks.push_back({o["code"].asString(), o["where"].asString(), o["message"].asString()});
    if (j["changes"].isArray())
        for (const auto& o : j["changes"].asArray()) r.changes.push_back({o["statement"].asString(), o["name"].asString(), o["change"].asString()});
    return r;
}

}  // namespace mg::orch
