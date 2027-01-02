// Optional AI layer core contracts (MG-061, MG-064..MG-067, MG-069, MG-076).
#include "midigenesis/ai/ai.h"
#include "metre_words.h"
#include "midigenesis/ai/number_words.h"
#include "midigenesis/ai/beat_unit.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <regex>
#include <set>
#include <sstream>
#include <string_view>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/sent_names.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/theory/low_tuning.h"

namespace mg::ai {

using theory::pc;

namespace {
std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
bool engineIdValid(const std::string& e) {
    if (e.empty() || e.size() > 64) return false;
    for (char c : e) if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == ':' || c == '-' || c == '.')) return false;
    if (e.rfind("llm:", 0) == 0 || e.rfind("neural:", 0) == 0) return true;
    return gen::GeneratorRegistry::builtin().contains(e);
}
std::string defaultStrategyFor(TrackRole r) {
    switch (r) {
        case TrackRole::Drums: return "drums_rock";
        case TrackRole::Bass: return "bass_root_fifth";
        case TrackRole::Piano: case TrackRole::Chords: return "comp_block";
        case TrackRole::Pad: return "pad_voice_led";
        case TrackRole::Strings: return "pad_voice_led";
        case TrackRole::Arpeggio: return "arp_up";
        case TrackRole::Guitar: return "comp_broken";
        case TrackRole::Brass: return "comp_block";
        case TrackRole::Winds: return "contour_arch";
        default: return "contour_arch";
    }
}
// Extract the first balanced JSON object from free text (models often wrap JSON in prose or code fences).
std::optional<std::string> firstJsonObject(const std::string& s) {
    std::size_t start = s.find('{');
    while (start != std::string::npos) {
        int depth = 0;
        bool inStr = false, esc = false;
        for (std::size_t i = start; i < s.size(); ++i) {
            char c = s[i];
            if (inStr) { if (esc) esc = false; else if (c == '\\') esc = true; else if (c == '"') inStr = false; continue; }
            if (c == '"') inStr = true;
            else if (c == '{') ++depth;
            else if (c == '}' && --depth == 0) return s.substr(start, i - start + 1);
        }
        start = s.find('{', start + 1);
    }
    return std::nullopt;
}
}  // namespace

// ---------------- MG-061 ----------------
int SongPlan::totalBars() const { int b = 0; for (const auto& s : sections) b += s.bars; return b; }

Json planToJson(const SongPlan& p) {
    Json j = Json::object();
    j["title"] = p.title;
    j["genre"] = p.genre;
    j["tempo"] = p.tempo;
    if (!p.sources.empty()) {  // MG-3385: a new brief's plan only
        Json s = Json::object();
        for (const auto& [control, source] : p.sources) s[control] = source;
        j["sources"] = s;
    }
    if (p.tempoEnd) j["tempo_end"] = *p.tempoEnd;  // MG-2550: only for an accelerando, so other plans are unchanged
    if (p.tempoBeat) {  // MG-3384: only for a tempo written with another note value
        Json b = Json::object();
        b["quarters_per_beat"] = p.tempoBeat->quartersPerBeat;
        b["per_minute"] = p.tempoBeat->perMinute;
        b["written"] = p.tempoBeat->written;
        j["tempo_beat"] = b;
    }
    if (p.instrumentsApplied) j["instruments_applied"] = true;  // MG-3321
    Json key = Json::object(); key["tonic"] = p.key.tonic; key["scale"] = p.key.scale; j["key"] = key;
    j["meter"] = Json(JsonArray{Json(p.meterNumerator), Json(p.meterDenominator)});
    j["mood"] = p.mood;
    Json th = Json::array(); for (const auto& t : p.themes) th.push(t); j["themes"] = th;
    Json secs = Json::array();
    for (const auto& s : p.sections) {
        Json e = Json::object(); e["label"] = s.label; e["type"] = s.type; e["bars"] = s.bars; e["energy"] = s.energy;
        if (!s.harmony.empty()) e["harmony"] = s.harmony;
        if (s.tension) e["tension"] = *s.tension;
        secs.push(e);
    }
    j["sections"] = secs;
    Json tr = Json::array();
    for (const auto& t : p.tracks) {
        Json e = Json::object(); e["role"] = roleName(t.role); e["engine"] = t.engine;
        if (!t.instrument.empty()) e["instrument"] = t.instrument;
        if (!t.notes.empty()) e["notes"] = t.notes;
        tr.push(e);
    }
    j["tracks"] = tr;
    j["provenance"] = p.provenance;
    return j;
}

namespace {
constexpr std::size_t kMaxPlanTracks = 32;  // MG-3538: as many as a song may have layers
}

Result<SongPlan> planFromJson(const Json& j) {
    using R = Result<SongPlan>;
    if (!j.isObject()) return R::fail("plan.not_object", "plan must be a JSON object");
    SongPlan p;
    if (!j["title"].isString()) return R::fail("plan.title", "title must be a string");
    p.title = j["title"].asString().substr(0, 200);
    if (!j["genre"].isString() || !gen::findPreset(j["genre"].asString())) return R::fail("plan.genre", "genre must be a known preset id");
    p.genre = j["genre"].asString();
    if (!j["tempo"].isNumber() || j["tempo"].asDouble() < 40 || j["tempo"].asDouble() > 200) return R::fail("plan.tempo", "tempo must be 40..200");
    p.tempo = j["tempo"].asDouble();
    if (j.contains("tempo_end")) {  // MG-2550
        if (!j["tempo_end"].isNumber() || j["tempo_end"].asDouble() < 40 || j["tempo_end"].asDouble() > 200) return R::fail("plan.tempo_end", "tempo_end must be 40..200");
        p.tempoEnd = j["tempo_end"].asDouble();
    }
    if (j.contains("sources")) {  // MG-3385: absent = no sources (every plan before MG-3385 and replayed briefs)
        if (!j["sources"].isObject()) return R::fail("plan.sources", "sources must be an object");
        for (const auto& [control, source] : j["sources"].asObject()) {
            if (control != "meter" && control != "length") return R::fail("plan.sources", "unknown control '" + control + "' in sources");
            const std::string v = source.asString();
            if (!source.isString() || (v != "explicit" && v != "inherited" && v != "default"))
                return R::fail("plan.sources", "source of " + control + " must be explicit, inherited or default");
            p.sources[control] = v;
        }
    }
    if (j.contains("instruments_applied")) {  // MG-3321: absent = the tracks' instrument names are not played
        if (!j["instruments_applied"].isBool()) return R::fail("plan.instruments_applied", "instruments_applied must be true or false");
        p.instrumentsApplied = j["instruments_applied"].asBool();
    }
    if (j.contains("tempo_beat")) {  // MG-3384: absent = no beat unit (every plan before MG-3384)
        const Json& b = j["tempo_beat"];
        if (!b.isObject() || !b["quarters_per_beat"].isNumber() || !b["per_minute"].isNumber() || !b["written"].isString() ||
            b["quarters_per_beat"].asDouble() <= 0 || std::abs(b["quarters_per_beat"].asDouble() - 1) < 1e-9 ||
            b["per_minute"].asDouble() <= 0 || b["written"].asString().empty())
            return R::fail("plan.tempo_beat", "tempo_beat needs quarters_per_beat > 0 and not 1, per_minute > 0 and the written text");
        TempoBeat beat{b["quarters_per_beat"].asDouble(), b["per_minute"].asDouble(), b["written"].asString().substr(0, 200)};
        if (std::abs(std::clamp(beat.perMinute * beat.quartersPerBeat, 40.0, 200.0) - p.tempo) > 0.01)
            return R::fail("plan.tempo_beat", "tempo_beat per_minute x quarters_per_beat does not give the plan tempo");
        p.tempoBeat = beat;
    }
    const Json& key = j["key"];
    if (!key["tonic"].isInt() || key["tonic"].asInt() < 0 || key["tonic"].asInt() > 11 || !key["scale"].isString() || !theory::findScale(key["scale"].asString()))
        return R::fail("plan.key", "key needs tonic 0..11 and a known scale");
    p.key = {static_cast<int>(key["tonic"].asInt()), key["scale"].asString()};
    if (j.contains("meter")) {
        const auto& m = j["meter"].asArray();
        if (m.size() != 2 || !m[0].isInt() || !m[1].isInt()) return R::fail("plan.meter", "meter must be [numerator, denominator]");
        int n = static_cast<int>(m[0].asInt()), d = static_cast<int>(m[1].asInt());
        if (n < 1 || n > 16 || (d != 2 && d != 4 && d != 8 && d != 16)) return R::fail("plan.meter", "unsupported meter");
        p.meterNumerator = n; p.meterDenominator = d;
    }
    p.mood = j["mood"].asString().substr(0, 100);
    for (const auto& t : j["themes"].asArray()) if (t.isString()) p.themes.push_back(t.asString().substr(0, 200));
    const auto& secs = j["sections"].asArray();
    if (secs.empty() || secs.size() > 64) return R::fail("plan.sections", "1..64 sections required");
    for (const auto& s : secs) {
        PlanSection ps;
        if (!s["label"].isString() || s["label"].asString().empty() || s["label"].asString().size() > 64) return R::fail("plan.section", "section label required");
        ps.label = s["label"].asString();
        ps.type = s["type"].asString(ps.label);
        if (!s["bars"].isInt() || s["bars"].asInt() < 1 || s["bars"].asInt() > 512) return R::fail("plan.section", "section bars must be 1..512");
        ps.bars = static_cast<int>(s["bars"].asInt());
        double e = s["energy"].asDouble(0.5);
        if (!(e >= 0 && e <= 1)) return R::fail("plan.section", "section energy must be 0..1");
        ps.energy = e;
        ps.harmony = s["harmony"].asString().substr(0, 400);
        if (s.contains("tension")) {  // optional declared section tension (research mismatch item 14)
            const double t = s["tension"].asDouble(-1.0);
            if (!s["tension"].isNumber() || !(t >= 0 && t <= 1)) return R::fail("plan.section", "section tension must be 0..1");
            ps.tension = t;
        }
        p.sections.push_back(ps);
    }
    if (p.totalBars() > 2048) return R::fail("plan.too_long", "plan exceeds 2048 bars");
    const auto& tracks = j["tracks"].asArray();
    if (tracks.empty() || tracks.size() > kMaxPlanTracks) return R::fail("plan.tracks", "1..32 tracks required");
    for (const auto& t : tracks) {
        TrackPlan tp;
        auto role = roleFromName(t["role"].asString());
        if (!role) return R::fail("plan.track", "unknown track role '" + t["role"].asString() + "'");
        tp.role = role.value();
        tp.engine = t["engine"].asString();
        if (!engineIdValid(tp.engine)) return R::fail("plan.engine", "unknown or unsafe engine id '" + tp.engine + "'");
        tp.instrument = t["instrument"].asString();
        if (!tp.instrument.empty() && !theory::findInstrument(tp.instrument)) return R::fail("plan.instrument", "unknown instrument '" + tp.instrument + "'");
        tp.notes = t["notes"].asString().substr(0, 400);
        p.tracks.push_back(tp);
    }
    p.provenance = j["provenance"].asString();
    return p;
}

Result<SongPlan> planFromText(const std::string& text) {
    auto obj = firstJsonObject(text);
    if (!obj) return Result<SongPlan>::fail("plan.no_json", "response contains no JSON object");
    Json::Limits lim; lim.maxBytes = 256 * 1024; lim.maxDepth = 16;
    auto j = Json::parse(*obj, lim);
    if (!j) return Result<SongPlan>::fail("plan.bad_json", j.error().message);
    return planFromJson(j.value());
}

ProviderResponse MockProvider::complete(const std::string&, const std::string& user) {
    ++calls_;
    lastUser_ = user;
    if (responses_.empty()) return {"", "mock", false, "no scripted response"};
    return {responses_[static_cast<std::size_t>(std::min<int>(calls_, static_cast<int>(responses_.size())) - 1)], "mock", true, ""};
}

// ---------------- MG-173 amendment: engine catalogue ----------------
const std::vector<std::string>& EngineCatalog::forRole(TrackRole r) const {
    static const std::vector<std::string> none;
    for (const auto& [role, ids] : roles)
        if (role == r) return ids;
    return none;
}

std::vector<std::string> EngineCatalog::allIds() const {
    std::set<std::string> all;
    for (const auto& entry : roles) all.insert(entry.second.begin(), entry.second.end());
    return {all.begin(), all.end()};
}

EngineCatalog planEngineCatalog(const std::string& prompt) {
    const auto& reg = gen::GeneratorRegistry::builtin();
    EngineCatalog cat;
    const ConstraintSet c = compilePrompt(prompt);
    std::vector<gen::RoleSpec> genreRoles;
    if (c.genre)
        if (auto preset = gen::findPreset(*c.genre)) {
            cat.genre = *c.genre;
            genreRoles = preset.value().roles;
        }
    const auto registryList = reg.list();
    for (int i = 0; i <= static_cast<int>(TrackRole::Other); ++i) {
        const auto role = static_cast<TrackRole>(i);
        std::vector<std::string> ids;
        auto add = [&](const std::string& id) {
            if (ids.size() >= kMaxEngineIdsPerRole || !reg.contains(id) || !reg.enabled(id)) return;
            if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
        };
        for (const auto& rs : genreRoles)
            if (rs.role == role) add(rs.strategy);
        for (const auto& preset : gen::genrePresets())
            for (const auto& rs : preset.roles)
                if (rs.role == role) add(rs.strategy);
        add(defaultStrategyFor(role));
        for (const auto& info : registryList)
            if (std::find(info.roles.begin(), info.roles.end(), role) != info.roles.end()) add(info.id);
        cat.roles.emplace_back(role, std::move(ids));
    }
    return cat;
}

namespace {
std::string joinIds(const std::vector<std::string>& ids) {
    std::string out;
    for (const auto& id : ids) out += (out.empty() ? "" : ", ") + id;
    return out;
}
std::string planSystemPromptFor(const EngineCatalog& cat) {
    std::string presets;
    for (const auto& p : gen::genrePresets()) presets += (presets.empty() ? "" : ", ") + p.id;
    std::string engines;
    for (const auto& [role, ids] : cat.roles) engines += "\n" + roleName(role) + ": " + joinIds(ids);
    return "You plan original music for a local MIDI composition engine. Reply with ONE JSON object only, no prose. Schema: "
           "{\"title\":string,\"genre\":one of [" + presets + "],\"tempo\":40-200,\"key\":{\"tonic\":0-11,\"scale\":\"major\"|\"minor\"|mode},"
           "\"meter\":[n,d],\"mood\":string,\"themes\":[string],\"sections\":[{\"label\":string,\"type\":string,\"bars\":1-512,\"energy\":0-1}],"
           "\"tracks\":[{\"role\":drums|bass|piano|lead|pad|strings|arpeggio|guitar|winds|brass|chords,\"engine\":engine id}]}. "
           "Each track's \"engine\" must be copied exactly from the list for its role below; any other id is rejected"
           + (cat.genre.empty() ? std::string() : " (the first id of a role suits the " + cat.genre + " genre)") + "."
           "\nAllowed engine ids by role:" + engines +
           "\nNever imitate named artists or reproduce existing songs.";
}
}  // namespace

std::string planSystemPrompt() { return planSystemPromptFor(planEngineCatalog()); }
std::string planSystemPrompt(const std::string& prompt) { return planSystemPromptFor(planEngineCatalog(prompt)); }

std::string engineRepairHint(const Json& plan, const EngineCatalog& catalog) {
    if (!plan.isObject() || !plan["tracks"].isArray()) return {};
    const auto allowed = catalog.allIds();
    std::string out;
    int named = 0;
    const auto& tracks = plan["tracks"].asArray();
    for (std::size_t i = 0; i < tracks.size() && i < 16 && named < 4; ++i) {
        const Json& t = tracks[i];
        const std::string engine = t["engine"].isString() ? t["engine"].asString() : std::string();
        if (!engine.empty() && std::binary_search(allowed.begin(), allowed.end(), engine)) continue;
        auto role = roleFromName(t["role"].isString() ? t["role"].asString() : std::string());
        std::string shown = engine.substr(0, 64);
        for (char& ch : shown)
            if (!(std::isalnum(static_cast<unsigned char>(ch)) || ch == '_' || ch == ':' || ch == '-' || ch == '.')) ch = '?';
        out += (out.empty() ? "" : " ") + std::string("Track ") + std::to_string(i) + (role ? " (" + roleName(role.value()) + ")" : std::string()) +
               ": engine '" + shown + "' is not a valid engine id; use exactly one of: " +
               joinIds(role ? catalog.forRole(role.value()) : allowed) + ".";
        ++named;
    }
    return out;
}

Result<SongPlan> requestPlan(PlanProvider& provider, const std::string& prompt, int maxAttempts, RetryReport* report) {
    RetryReport local;
    RetryReport& rep = report ? *report : local;
    const EngineCatalog catalog = planEngineCatalog(prompt);
    const std::string system = planSystemPromptFor(catalog);
    std::string lastError, lastHint;
    for (int a = 1; a <= std::max(1, maxAttempts); ++a) {
        rep.attempts = a;
        std::string user = prompt;
        if (!lastError.empty()) user += "\n\nYour previous reply was rejected (" + lastError + ")." + (lastHint.empty() ? "" : " " + lastHint) + " Reply with valid JSON only.";
        auto resp = provider.complete(system, user);
        if (resp.sent) ++rep.sent;  // MG-4051: a request refused before it left the computer is not counted as sent
        lastHint.clear();
        if (!resp.locked.empty()) return Result<SongPlan>::fail(resp.lockedCode.empty() ? kComposeLockedCode : resp.lockedCode, resp.locked);  // MG-4883, MG-4707
        if (!resp.ok) {
            // MG-2570: the call may already have been processed and charged; it is never sent again by itself.
            rep.failures.push_back("provider error (not resent): " + resp.error);
            return Result<SongPlan>::fail("plan.retries_exhausted", "provider call failed and was not resent: " + resp.error);
        }
        auto plan = planFromText(resp.text);
        if (!plan) {
            lastError = plan.error().message;
            rep.failures.push_back(lastError);
            if (auto obj = firstJsonObject(resp.text)) {
                Json::Limits lim; lim.maxBytes = 256 * 1024; lim.maxDepth = 16;
                if (auto j = Json::parse(*obj, lim)) lastHint = engineRepairHint(j.value(), catalog);
            }
            continue;
        }
        SongPlan p = plan.value();
        p.provenance = provider.isMock() ? "mock" : "llm:" + resp.model + "@" + provider.name();
        return p;
    }
    return Result<SongPlan>::fail("plan.retries_exhausted", "no valid plan after " + std::to_string(rep.attempts) + " attempts: " + lastError);
}

Result<SongPlan> planWithFallback(PlanProvider* provider, const std::string& prompt, int maxAttempts, std::uint64_t seed, FallbackReport* report) {
    FallbackReport local;
    FallbackReport& rep = report ? *report : local;
    ConstraintSet c = compileNewPrompt(prompt);  // MG-3948: a new request, the newest reading
    if (provider) {
        auto p = requestPlan(*provider, prompt, maxAttempts, &rep.retries);
        if (p) { rep.usedProvider = true; rep.note = "plan from " + p.value().provenance; return p; }
        if (endsPlanWithoutFallback(p.error().code)) return p;  // MG-4883, MG-4707: nothing in its place
        // MG-4051: the note names the failure, how many requests were sent and that none was sent again.
        rep.note = "provider failed (" + p.error().message + ") after " + std::to_string(rep.retries.sent) +
                   " request(s); algorithmic fallback; nothing was sent again";
    } else {
        rep.note = "no provider configured; algorithmic planner";
    }
    // MG-634: the algorithmic planner follows the prompt's genre words or announces the default it used.
    rep.presetNote = c.presetResolution.fallback ? "notice: " + c.presetResolution.announcement : "prompt preset: " + c.presetResolution.announcement;
    auto plan = planFromConstraints(c, seed);
    if (plan) rep.keyNote = keyAnnouncement(c, plan.value().key, plan.value().genre);  // MG-064 fix: the key is announced, never a silent default
    if (plan) rep.tempoNote = tempoAnnouncement(c, plan.value().tempo, plan.value().genre, plan.value().tempoEnd);  // MG-064 tempo fix: likewise the tempo
    if (plan) rep.unsupportedNote = unsupportedWordsNotice(prompt);  // MG-2207: words the planner ignored are named, never silently dropped
    return plan;
}

// ---------------- MG-064 ----------------
namespace {
// A stated key spelled with a flat ("Bb", "B-flat", "B♭"; an "in " prefix is ignored) is announced with flats.
bool isFlatSpelling(const std::string& t) {
    auto l = lower(t);
    if (l.rfind("in ", 0) == 0) l = l.substr(3);
    return l.find("flat") != std::string::npos || l.find("\xE2\x99\xAD") != std::string::npos || (l.size() > 1 && l[1] == 'b') || (l.size() > 2 && l[1] == ' ' && l[2] == 'b');
}
std::vector<StatedKey> round1Keys(const std::string& prompt) {
    const std::string s = lower(prompt);
    std::regex keyRe(R"(\b([a-g])\s*(#|sharp|b|flat)?\s*(major|minor|dorian|phrygian|lydian|mixolydian|aeolian|locrian)\b)");
    std::vector<StatedKey> out;
    for (auto it = std::sregex_iterator(s.begin(), s.end(), keyRe); it != std::sregex_iterator(); ++it) {
        std::string note(1, static_cast<char>(std::toupper(static_cast<unsigned char>((*it)[1].str()[0]))));
        std::string acc = (*it)[2].str();
        if (acc == "#" || acc == "sharp") note += "#";
        else if (acc == "b" || acc == "flat") note += "b";
        auto p = theory::pitchClassFromName(note);
        if (p) out.push_back({KeySignature{p.value(), (*it)[3].str()}, static_cast<std::size_t>(it->position(0)), prompt.substr(static_cast<std::size_t>(it->position(0)), static_cast<std::size_t>(it->length(0))), true});
    }
    return out;
}
// Current grammar (documented in ai.h): a hand-written scanner so every rule is explicit and testable.
bool keyWordChar(char ch) { const auto u = static_cast<unsigned char>(ch); return u < 0x80 && (std::isalnum(u) || ch == '_'); }
bool keyStartsWith(const std::string& s, std::size_t i, const char* w) {
    std::size_t n = std::char_traits<char>::length(w);
    if (i + n > s.size()) return false;
    for (std::size_t k = 0; k < n; ++k)
        if (std::tolower(static_cast<unsigned char>(s[i + k])) != static_cast<unsigned char>(w[k])) return false;
    return true;
}
bool keyWordEnd(const std::string& s, std::size_t i) { return i >= s.size() || !keyWordChar(s[i]); }
// A bare tonic is not a key when a hyphen or apostrophe joins it to a word ("in G-funk style", "in A's").
bool joinedWord(const std::string& s, std::size_t i) { return i + 1 < s.size() && (s[i] == '-' || s[i] == '\'') && keyWordChar(s[i + 1]); }
std::size_t keySkip(const std::string& s, std::size_t i, bool hyphen) {
    while (i < s.size() && (std::isspace(static_cast<unsigned char>(s[i])) || (hyphen && s[i] == '-'))) ++i;
    return i;
}
// The previous word before offset i is "in", "key" or "key of" (spaces and ':' skipped).
bool keyContext(const std::string& s, std::size_t i) {
    auto prevWord = [&](std::size_t end, std::size_t& start) {
        while (end > 0 && (std::isspace(static_cast<unsigned char>(s[end - 1])) || s[end - 1] == ':')) --end;
        start = end;
        while (start > 0 && std::isalpha(static_cast<unsigned char>(s[start - 1])) && static_cast<unsigned char>(s[start - 1]) < 0x80) --start;
        return lower(s.substr(start, end - start));
    };
    std::size_t st = 0;
    const std::string w = prevWord(i, st);
    if (w == "in" || w == "key") return true;
    if (w == "of") { std::size_t st2 = 0; return prevWord(st, st2) == "key"; }
    return false;
}
std::vector<StatedKey> currentKeys(const std::string& s) {
    static const std::pair<const char*, const char*> kModes[] = {
        {"major", "major"}, {"minor", "minor"}, {"mixolydian", "mixolydian"}, {"dorian", "dorian"}, {"phrygian", "phrygian"},
        {"lydian", "lydian"}, {"aeolian", "aeolian"}, {"locrian", "locrian"}, {"maj", "major"}, {"min", "minor"}};
    std::vector<StatedKey> out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const char lc = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
        if (lc < 'a' || lc > 'g' || static_cast<unsigned char>(s[i]) >= 0x80 || (i > 0 && keyWordChar(s[i - 1]))) continue;
        const bool capital = s[i] >= 'A' && s[i] <= 'G';
        const bool shortOk = capital && keyContext(s, i);
        // accidental candidates (sign, end offset), most specific first; {0, i+1} = none
        std::vector<std::pair<int, std::size_t>> accs;
        {
            const std::size_t k = keySkip(s, i + 1, false);
            if (k < s.size() && s[k] == '#') accs.push_back({1, k + 1});
            if (keyStartsWith(s, k, "\xE2\x99\xAF")) accs.push_back({1, k + 3});
            if (keyStartsWith(s, k, "\xE2\x99\xAD")) accs.push_back({-1, k + 3});
            const std::size_t h = keySkip(s, i + 1, true);
            if (keyStartsWith(s, h, "sharp") && keyWordEnd(s, h + 5)) accs.push_back({1, h + 5});
            if (keyStartsWith(s, h, "flat") && keyWordEnd(s, h + 4)) accs.push_back({-1, h + 4});
            if (k < s.size() && (s[k] == 'b' || s[k] == 'B')) accs.push_back({-1, k + 1});
            accs.push_back({0, i + 1});
        }
        for (const auto& [sign, end] : accs) {
            std::string scale;
            bool modeStated = false;
            std::size_t stop = end;
            const std::size_t t = keySkip(s, end, true);
            for (const auto& [word, name] : kModes) {
                const std::size_t n = std::char_traits<char>::length(word);
                if (keyStartsWith(s, t, word) && keyWordEnd(s, t + n)) {
                    const bool abbreviation = n == 3;
                    if (abbreviation && !(shortOk && t > end)) break;  // "maj"/"min" after a space, context rule
                    scale = name; modeStated = true; stop = t + n;
                    break;
                }
            }
            if (scale.empty() && shortOk && end < s.size() && s[end] == 'm' && keyWordEnd(s, end + 1)) { scale = "minor"; modeStated = true; stop = end + 1; }
            if (scale.empty() && shortOk && keyWordEnd(s, end) && !joinedWord(s, end)) { scale = "major"; stop = end; }
            // MG-2603: a lowercase note with a joined accidental ('#', a sign, or "-flat"/"-sharp") after "in", "key" or
            // "key of" is a bare-tonic major key ("in e-flat", "in f#"); "in eb" and "in a flat" stay unread.
            if (scale.empty() && !capital && sign != 0 && i + 1 < s.size() && (s[i + 1] == '#' || s[i + 1] == '-' || s[i + 1] == '\xE2') &&
                keyContext(s, i) && keyWordEnd(s, end) && !joinedWord(s, end)) { scale = "major"; stop = end; }
            if (scale.empty()) continue;
            std::string note(1, static_cast<char>(std::toupper(static_cast<unsigned char>(lc))));
            if (sign > 0) note += "#";
            if (sign < 0) note += "b";
            auto p = theory::pitchClassFromName(note);
            if (!p) continue;
            out.push_back({KeySignature{p.value(), scale}, i, s.substr(i, stop - i), modeStated});
            i = stop - 1;
            break;
        }
    }
    return out;
}
// Tempo, Round 1: the historical regex over the lowercased prompt.
std::vector<StatedTempo> round1Tempi(const std::string& prompt) {
    const std::string s = lower(prompt);
    std::regex re(R"((\d{2,3}(?:\.\d+)?)\s*bpm)");
    std::vector<StatedTempo> out;
    for (auto it = std::sregex_iterator(s.begin(), s.end(), re); it != std::sregex_iterator(); ++it)
        out.push_back({std::stod((*it)[1].str()), static_cast<std::size_t>(it->position(0)), prompt.substr(static_cast<std::size_t>(it->position(0)), static_cast<std::size_t>(it->length(0))), false});
    return out;
}
// Tempo, Current grammar (documented in ai.h): a hand-written scanner, like the key scanner.
struct TempoNumber { double value = 0; std::size_t end = 0; };
// A number with a 2- or 3-digit integer part and optional decimals that does not continue a word or a number.
std::optional<TempoNumber> tempoNumberAt(const std::string& s, std::size_t i) {
    if (i >= s.size() || !std::isdigit(static_cast<unsigned char>(s[i]))) return std::nullopt;
    if (i > 0 && (keyWordChar(s[i - 1]) || s[i - 1] == '.')) return std::nullopt;
    std::size_t j = i;
    while (j < s.size() && std::isdigit(static_cast<unsigned char>(s[j]))) ++j;
    if (j - i < 2 || j - i > 3) return std::nullopt;
    if (j + 1 < s.size() && s[j] == '.' && std::isdigit(static_cast<unsigned char>(s[j + 1]))) {
        ++j;
        while (j < s.size() && std::isdigit(static_cast<unsigned char>(s[j]))) ++j;
    }
    return TempoNumber{std::stod(s.substr(i, j - i)), j};
}
struct TempoValue { double bpm = 0; std::size_t end = 0; bool range = false; double low = 0, high = 0; };
std::size_t tempoSpaces(const std::string& s, std::size_t i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
    return i;
}
// A number, or a range "<lo>-<hi>", "<lo> - <hi>", "<lo>–<hi>" (en dash), "<lo> to <hi>" read as its midpoint. A range
// needs 20 <= lo < hi <= 2 * lo, so "track 12 - 120 bpm" reads 120, not a range.
std::optional<TempoValue> tempoValueAt(const std::string& s, std::size_t i) {
    const auto lo = tempoNumberAt(s, i);
    if (!lo) return std::nullopt;
    std::size_t j = tempoSpaces(s, lo->end);
    std::size_t k = std::string::npos;
    if (j < s.size() && s[j] == '-') k = j + 1;
    else if (keyStartsWith(s, j, "\xE2\x80\x93")) k = j + 3;
    else if (keyStartsWith(s, j, "to") && keyWordEnd(s, j + 2)) k = j + 2;
    if (k != std::string::npos)
        if (const auto hi = tempoNumberAt(s, tempoSpaces(s, k)); hi && lo->value >= 20 && lo->value < hi->value && hi->value <= 2 * lo->value)
            return TempoValue{(lo->value + hi->value) / 2.0, hi->end, true, lo->value, hi->value};
    return TempoValue{lo->value, lo->end, false};
}
// A tempo unit at i ("bpm", "beats per minute", "beats a minute"), after optional spaces or one hyphen; returns its end.
std::size_t tempoUnitAt(const std::string& s, std::size_t i) {
    i = tempoSpaces(s, i);
    if (i < s.size() && s[i] == '-') i = tempoSpaces(s, i + 1);
    if (keyStartsWith(s, i, "bpm") && keyWordEnd(s, i + 3)) return i + 3;
    if (keyStartsWith(s, i, "beats") && keyWordEnd(s, i + 5)) {
        std::size_t j = tempoSpaces(s, i + 5);
        if (keyStartsWith(s, j, "per") && keyWordEnd(s, j + 3)) j += 3;
        else if (keyStartsWith(s, j, "a") && keyWordEnd(s, j + 1)) j += 1;
        else return std::string::npos;
        j = tempoSpaces(s, j);
        if (keyStartsWith(s, j, "minute") && keyWordEnd(s, j + 6)) return j + 6;
    }
    return std::string::npos;
}
// MG-4134 (reading 3, contracts/reading3.md §2 of specs/4134-mg-4134-brief-text-read-right): after the tempo that ends at
// `end`, words of correction and a number may replace it; returns the index after the last correction. The words: "no" and
// the stronger "make that", "make it", "or rather", "rather", "i mean", "actually", "sorry", "wait", in any sequence ("no,
// make that", "no wait"), across commas, dashes and a sentence end ("120 bpm. No, 126."). The number, 20 to 300 BPM, replaces
// the tempo when nothing but punctuation or the end of the text follows it (with or without a unit), or, after a stronger
// word, when a tempo unit follows it ("actually 85 bpm with vinyl crackle"). "no" alone before a tempo with more words after
// it refuses that tempo ("no 140 bpm stuff"). Whenever such a number is not taken (and is not a count of something, such as
// "no 808 drums"), the first tempo stays and t.unread names the phrase.
constexpr double kCorrectionTempoLow = 20.0, kCorrectionTempoHigh = 300.0;
std::size_t tempoCorrection(const std::string& s, std::size_t end, StatedTempo& t) {
    // spaces, punctuation, a bracket, a new line and an en or em dash ("120 bpm (no, 126)", "120 bpm \u2014 no, 126")
    const auto skip = [&](std::size_t k) {
        for (;;) {
            if (k < s.size() && (s[k] == ' ' || s[k] == '\t' || s[k] == ',' || s[k] == '.' || s[k] == ';' || s[k] == '!' || s[k] == '-' ||
                                 s[k] == '(' || s[k] == '\n' || s[k] == '\r'))
                ++k;
            else if (s.compare(k, 3, "\xE2\x80\x94") == 0 || s.compare(k, 3, "\xE2\x80\x93") == 0)
                k += 3;
            else
                return k;
        }
    };
    // words that may follow a corrected tempo: "instead" after any word of correction ("no, 126 instead"), the others after a
    // stronger one ("make that 126 please"); any other word keeps the first tempo, with a line ("actually 126 is better")
    static const std::set<std::string, std::less<>> kAfter = {"please", "then", "ok", "okay", "thanks", "thank", "now", "here", "really"};
    // words after a number that make it a count of something, not a tempo ("no 808 drums", "no 2 guitars", "make that 32 bars")
    static const std::set<std::string, std::less<>> kCounted = {
        "bar", "bars", "measure", "measures", "drum", "drums", "cowbell", "cowbells", "guitar", "guitars", "percent", "beat", "beats",
        "note", "notes", "hat", "hats", "hihat", "hihats", "kick", "kicks", "snare", "snares", "clap", "claps", "tom", "toms", "step",
        "steps", "voice", "voices", "track", "tracks", "part", "parts", "chord", "chords", "synth", "synths", "sample", "samples", "loop",
        "loops", "layer", "layers", "bass", "basses", "string", "strings", "horn", "horns", "key", "keys", "times", "x", "seconds",
        "second", "minutes", "minute", "min", "sec", "ms", "hz", "khz", "db", "cents", "semitones", "octave", "octaves", "of", "piano",
        "pianos", "pad", "pads", "lead", "leads", "vocal", "vocals", "sound", "sounds", "instruments", "instrument", "people", "players"};
    const auto wordAfter = [&](std::size_t k) {
        std::size_t e = k;
        while (e < s.size() && keyWordChar(s[e])) ++e;
        std::string w = s.substr(k, e - k);
        for (auto& ch : w) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return w;
    };
    for (;;) {
        const std::size_t j = skip(end);
        std::size_t w = j;
        bool any = false, strong = false;
        for (bool found = true; found;) {
            found = false;
            for (const char* word : {"or rather", "make that", "make it", "i meant", "i mean", "actually", "sorry", "rather", "wait", "no"})
                if (keyStartsWith(s, w, word) && keyWordEnd(s, w + std::char_traits<char>::length(word))) {
                    strong = strong || std::string_view(word) != "no";
                    any = found = true;
                    w = skip(w + std::char_traits<char>::length(word));
                    break;
                }
        }
        if (!any) return end;
        const auto n = tempoNumberAt(s, w);
        if (!n) return end;
        const std::size_t unit = tempoUnitAt(s, n->end);
        const bool hasUnit = unit != std::string::npos;
        const std::size_t e = hasUnit ? unit : n->end;
        const std::size_t k = tempoSpaces(s, e);
        const bool joined = k == e && k < s.size() && (keyWordChar(s[k]) || s[k] == '/' || s[k] == '%' || s[k] == ':');  // "808s", "12/8"
        const std::string next = !joined && k < s.size() && keyWordChar(s[k]) ? wordAfter(k) : std::string();
        const bool endsPhrase = k >= s.size() || s[k] == ',' || s[k] == '.' || s[k] == ';' || s[k] == '!' || s[k] == '?' || s[k] == ')' ||
                                s[k] == '\n' || s[k] == '\r' || (!hasUnit && (next == "instead" || (strong && kAfter.count(next))));
        const bool inRange = n->value >= kCorrectionTempoLow && n->value <= kCorrectionTempoHigh;
        if (!(inRange && (endsPhrase || (strong && hasUnit)))) {  // in doubt the first tempo stays, and is said
            const bool countOfSomething = !hasUnit && (joined || (!next.empty() && kCounted.count(next)));  // "no 808 drums", "12/8"
            if (!countOfSomething) t.unread.push_back(s.substr(j, e - j));
            return hasUnit ? e : end;  // a refused tempo is no second tempo
        }
        if (t.correctedFrom == 0) t.correctedFrom = t.bpm;
        t.bpm = n->value;
        t.range = false;
        t.low = t.high = 0;
        t.quartersPerBeat = 1;
        t.text = s.substr(t.offset, e - t.offset);
        end = e;
    }
}

// MG-4134 (reading 3): the start of "no " or "not " just before i, else npos ("not 140 bpm, 90 bpm": 140 is refused).
std::size_t refusalStartBefore(const std::string& s, std::size_t i) {
    std::size_t e = i;
    while (e > 0 && (s[e - 1] == ' ' || s[e - 1] == '\t')) --e;
    if (e == i) return std::string::npos;
    for (const char* w : {"not", "no"}) {
        const std::size_t n = std::char_traits<char>::length(w);
        if (e >= n && keyStartsWith(s, e - n, w) && (e == n || !keyWordChar(s[e - n - 1]))) {
            std::size_t b = e - n;  // "why not 120 bpm" is a suggestion, no refusal
            while (b > 0 && s[b - 1] == ' ') --b;
            if (std::string_view(w) == "not" && b >= 3 && keyStartsWith(s, b - 3, "why") && (b == 3 || !keyWordChar(s[b - 4]))) return std::string::npos;
            return e - n;
        }
    }
    return std::string::npos;
}

std::vector<StatedTempo> currentTempi(const std::string& s, RequestReading reading = RequestReading::Earlier,
                                      std::vector<std::string>* refused = nullptr) {
    std::vector<StatedTempo> out;
    const bool newest = reading >= RequestReading::NoteValues;
    // a tempo with "no" or "not" just before it is refused: never the tempo, and named (MG-4134, reading 3)
    const auto refusedAt = [&](std::size_t at, std::size_t end) {
        if (!newest) return false;
        const std::size_t r = refusalStartBefore(s, at);
        if (r == std::string::npos) return false;
        if (refused) refused->push_back(s.substr(r, end - r));
        return true;
    };
    const auto after = [&](std::size_t end) { return newest ? tempoCorrection(s, end, out.back()) : end; };
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (const auto beat = beatUnitTempoAt(s, i)) {  // MG-1408: "dotted quarter = 60"
            out.push_back({beat->bpm, i, s.substr(i, beat->end - i), beat->range, beat->quartersPerBeat});
            i = after(beat->end) - 1;
            continue;
        }
        const bool wordStart = i == 0 || !keyWordChar(s[i - 1]);
        // word before: "tempo 140", "tempo: 140", "a tempo of about 140", "bpm 92", "BPM: 128"
        std::size_t kw = 0;
        if (wordStart && keyStartsWith(s, i, "tempo") && keyWordEnd(s, i + 5)) kw = 5;
        else if (wordStart && keyStartsWith(s, i, "bpm") && keyWordEnd(s, i + 3)) kw = 3;
        if (kw) {
            std::size_t j = i + kw;
            while (j < s.size() && (s[j] == ' ' || s[j] == '\t' || s[j] == ':' || s[j] == '=' || s[j] == '~')) ++j;
            if (keyStartsWith(s, j, "of") && keyWordEnd(s, j + 2)) j = tempoSpaces(s, j + 2);
            for (const char* approx : {"about", "around", "approximately", "roughly", "approx"})
                if (keyStartsWith(s, j, approx) && keyWordEnd(s, j + std::char_traits<char>::length(approx))) {
                    j = tempoSpaces(s, j + std::char_traits<char>::length(approx));
                    break;
                }
            while (j < s.size() && s[j] == '~') ++j;
            if (const auto v = tempoValueAt(s, j)) {
                std::size_t end = v->end;
                if (const auto u = tempoUnitAt(s, end); u != std::string::npos) end = u;
                else if (end < s.size() && (keyWordChar(s[end]) || s[end] == '/' || s[end] == '%')) continue;  // "tempo 12/8"
                out.push_back({v->bpm, i, s.substr(i, end - i), v->range, 1, v->low, v->high});
                i = after(end) - 1;
                continue;
            }
        }
        // unit after: "120 bpm", "120BPM", "120-bpm", "92 beats per minute", "90-100 bpm"
        if (const auto v = tempoValueAt(s, i)) {
            if (const auto u = tempoUnitAt(s, v->end); u != std::string::npos) {
                if (refusedAt(i, u)) {
                    i = u - 1;
                    continue;
                }
                out.push_back({v->bpm, i, s.substr(i, u - i), v->range, 1, v->low, v->high});
                i = after(u) - 1;
            } else if (const auto n = tempoNumberAt(s, i)) {
                i = n->end - 1;  // a number without a unit is not a tempo ("808", "track 12")
            }
        } else if (wordStart && (i == 0 || s[i - 1] != '-') && std::isalpha(static_cast<unsigned char>(s[i]))) {  // not "one-twenty"
            // MG-3329: number words before a tempo unit ("ninety beats a minute", "one hundred twenty bpm"), 10..999
            // MG-4134: reading 3 also reads the spoken form "one forty bpm" = 140
            const auto w = newest ? readSpokenTempoWords(s, i) : readNumberWords(s, i);
            if (w && w->first >= 10 && w->first <= 999) {
                if (const auto u = tempoUnitAt(s, w->second); u != std::string::npos) {
                    if (refusedAt(i, u)) {
                        i = u - 1;
                        continue;
                    }
                    out.push_back({w->first, i, s.substr(i, u - i), false, 1, 0, 0});
                    i = after(u) - 1;
                }
            }
        }
    }
    return out;
}
}  // namespace

std::vector<StatedTempo> statedTemposInPrompt(const std::string& prompt, PromptTempoGrammar grammar) {
    return grammar == PromptTempoGrammar::Round1 ? round1Tempi(prompt) : currentTempi(prompt);
}
std::vector<StatedTempo> statedTemposInPrompt(const std::string& prompt, PromptTempoGrammar grammar, RequestReading reading) {
    return grammar == PromptTempoGrammar::Round1 ? round1Tempi(prompt) : currentTempi(prompt, reading);
}

std::string formatBpm(double bpm) {
    std::ostringstream o;
    const double r = std::round(bpm * 100.0) / 100.0;
    if (r == std::floor(r)) o << static_cast<long long>(r);
    else o << r;
    return o.str();
}

std::string tempoAnnouncement(const ConstraintSet& c, double used, const std::string& preset, std::optional<double> tempoEnd) {
    if (!c.tempoResolution.stated || !c.tempo) return "notice: tempo not stated; using " + formatBpm(used) + " BPM (default of preset " + preset + ")";
    if (!c.tempoResolution.word.empty()) {  // MG-2603: a tempo word read the preset's band
        auto p = gen::findPreset(c.tempoResolution.wordPreset);
        const std::string end = c.tempoResolution.wordKind == "slow" ? "the low end" : c.tempoResolution.wordKind == "fast" ? "the high end" : "the default";
        std::string line = "prompt tempo: " + formatBpm(used) + " BPM (tempo word \"" + c.tempoResolution.word + "\": ";
        if (c.tempoResolution.rangeHigh > 0)  // MG-1405: the word's fixed range, then the preset band
            line += "the " + formatBpm(c.tempoResolution.rangeLow) + "-" + formatBpm(c.tempoResolution.rangeHigh) + " BPM range, preset " + c.tempoResolution.wordPreset +
                    (p ? " " + formatBpm(p.value().tempoMin) + "-" + formatBpm(p.value().tempoMax) + " BPM" : std::string());
        else {
            line += end + " of preset " + c.tempoResolution.wordPreset;
            if (p) line += ", " + formatBpm(p.value().tempoMin) + "-" + formatBpm(p.value().tempoMax) + " BPM";
        }
        if (std::abs(used - *c.tempo) > 1e-9) line += ", clamped to 40-200 BPM";
        line += ")";
        if (!c.tempoResolution.otherWords.empty()) {
            line += "; also read and not used:";
            for (const auto& w : c.tempoResolution.otherWords) line += " \"" + w + "\"";
        }
        return line;
    }
    if (c.tempoStart && c.tempoEnd && tempoEnd && std::abs(*tempoEnd - used) > 1e-9) {  // MG-2550: an accelerando range
        std::string line = "prompt tempo: accelerando " + formatBpm(used) + " to " + formatBpm(*tempoEnd) + " BPM (stated \"" + c.tempoResolution.matched + "\"";
        if (std::abs(used - *c.tempoStart) > 1e-9 || std::abs(*tempoEnd - *c.tempoEnd) > 1e-9) line += ", clamped to 40-200 BPM";
        return line + ")";
    }
    std::string line = "prompt tempo: " + formatBpm(used) + " BPM (stated \"" + c.tempoResolution.matched + "\"";
    if (c.tempoResolution.range) line += ", midpoint of the range";
    if (c.tempoResolution.quartersPerBeat != 1) line += ", converted to quarter notes";
    if (std::abs(used - *c.tempo) > 1e-9) line += ", clamped to 40-200 BPM";
    return line + ")";
}

std::vector<TempoWord> tempoWordsInPrompt(const std::string& prompt) {
    static const std::pair<const char*, const char*> kWords[] = {
        {"laid-back", "slow"}, {"laid back", "slow"}, {"slowly", "slow"}, {"slow", "slow"}, {"largo", "slow"}, {"adagio", "slow"},
        {"up-tempo", "fast"}, {"uptempo", "fast"}, {"upbeat", "fast"}, {"fast", "fast"}, {"quick", "fast"}, {"allegro", "fast"}, {"presto", "fast"},
        {"mid-tempo", "moderate"}, {"midtempo", "moderate"}, {"medium tempo", "moderate"}, {"moderate", "moderate"}, {"moderato", "moderate"},
        {"andante", "moderate"}};
    const std::string s = lower(prompt);
    std::vector<TempoWord> out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (i > 0 && (keyWordChar(s[i - 1]) || s[i - 1] == '-')) continue;
        for (const auto& [w, kind] : kWords) {
            const std::size_t n = std::char_traits<char>::length(w);
            if (keyStartsWith(s, i, w) && keyWordEnd(s, i + n) && !joinedWord(s, i + n)) {
                out.push_back({w, kind, i});
                i += n - 1;
                break;
            }
        }
    }
    return out;
}

void applyTempoWords(ConstraintSet& c, const std::string& prompt, TempoWordRoute route) {
    const auto words = tempoWordsInPrompt(prompt);
    if (words.empty()) return;
    if (c.tempoResolution.stated) { c.tempoResolution.unusedWord = words.front().word; return; }
    const std::string preset = c.genre.value_or(gen::kPromptFallbackPreset);
    auto p = gen::findPreset(preset);
    if (!p) return;
    const auto& w = words.front();
    double bpm = w.kind == "slow" ? p.value().tempoMin : w.kind == "fast" ? p.value().tempoMax : p.value().tempoDefault;
    std::string kind = w.kind;
    double lo = 0, hi = 0;
    if (route == TempoWordRoute::Ranges) {  // MG-1405
        if (w.word == "upbeat") { kind = "upbeat"; bpm = p.value().tempoDefault; lo = 110; hi = 130; }
        else if (kind == "slow") { lo = 60; hi = 80; }
        else if (kind == "fast") { lo = 130; hi = 160; }
        if (hi > 0) bpm = std::clamp(bpm, lo, hi);
    }
    c.tempo = bpm;
    c.explicitChoices.push_back("tempo");
    c.tempoResolution = {true, w.word, false, 1};
    c.tempoResolution.word = w.word;
    c.tempoResolution.wordKind = kind;
    c.tempoResolution.wordPreset = preset;
    c.tempoResolution.rangeLow = lo;
    c.tempoResolution.rangeHigh = hi;
    for (std::size_t i = 1; i < words.size(); ++i) c.tempoResolution.otherWords.push_back(words[i].word);
}

std::vector<StatedKey> statedKeysInPrompt(const std::string& prompt, PromptKeyGrammar grammar) {
    return grammar == PromptKeyGrammar::Round1 ? round1Keys(prompt) : currentKeys(prompt);
}

std::string describeKey(const KeySignature& k, bool preferFlats) { return theory::spellPitchClass(k.tonic, preferFlats) + " " + k.scale; }

std::string keyAnnouncement(const ConstraintSet& c, const KeySignature& used, const std::string& preset) {
    if (c.keyResolution.stated && !c.keyResolution.modeStated)  // MG-3381: a bare tonic states the tonic only
        return "prompt key: " + describeKey(used, isFlatSpelling(c.keyResolution.matched)) + " (tonic stated \"" + c.keyResolution.matched + "\"; mode not stated, major by default)";
    if (c.keyResolution.stated) return "prompt key: " + describeKey(used, isFlatSpelling(c.keyResolution.matched)) + " (stated \"" + c.keyResolution.matched + "\")";
    return "notice: key not stated; using " + describeKey(used) + " (default of preset " + preset + ")";
}

namespace {
// MG-2550: whole-word accelerando words in the lower-cased prompt.
bool hasAccelerandoWord(const std::string& s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (i > 0 && keyWordChar(s[i - 1])) continue;
        for (const char* w : {"accelerando", "accelerating", "accel", "speeding up", "speed up"})
            if (keyStartsWith(s, i, w) && keyWordEnd(s, i + std::char_traits<char>::length(w))) return true;
    }
    return false;
}

// MG-3948: the words of a lower-cased request (a letter, a digit or a byte above 0x7F belongs to a word), each with
// whether only spaces separate it from the word before (for the phrase "very complex").
struct RequestWord { std::string text; bool spaceBefore = false; std::size_t at = 0; };
std::vector<RequestWord> requestWordsOf(const std::string& s) {
    const auto inWord = [&](std::size_t i) { return std::isalnum(static_cast<unsigned char>(s[i])) || static_cast<unsigned char>(s[i]) >= 0x80; };
    std::vector<RequestWord> out;
    std::size_t gapFrom = 0;
    for (std::size_t i = 0; i < s.size();) {
        if (!inWord(i)) { ++i; continue; }
        const std::size_t from = i;
        while (i < s.size() && inWord(i)) ++i;
        bool spaces = !out.empty() && from > gapFrom;
        for (std::size_t k = gapFrom; spaces && k < from; ++k) spaces = s[k] == ' ' || s[k] == '\t';
        out.push_back({s.substr(from, i - from), spaces, from});
        gapFrom = i;
    }
    return out;
}
// MG-3948 FR-001/FR-002: a whole word names this instrument word: the word, its plural "s", or a joined form of its part.
bool namesInstrument(const std::string& w, const std::string& kw, TrackRole role) {
    if (w == kw || w == kw + "s") return true;
    for (const auto& [form, r] : joinedInstrumentWords())
        if (r == role && (w == form || w == form + "s")) return true;
    return false;
}
// The one matcher of instrument words: Earlier finds the word inside the lower-cased text, WholeWords as a whole word.
bool instrumentNamed(const std::string& s, const std::vector<RequestWord>& words, bool whole, const std::string& kw, TrackRole role) {
    if (!whole) return s.find(kw) != std::string::npos;
    return std::any_of(words.begin(), words.end(), [&](const RequestWord& w) { return namesInstrument(w.text, kw, role); });
}
// MG-4134 (reading 3, contracts/reading3.md §3): an instrument keyword is asked for when one of its whole-word occurrences
// in the lower-cased text has no refusal before it. A keyword named only after refusals is not asked for, and its refusal
// phrases go to `refused`. A keyword inside a refused name ("without electric bass") is neither: the name's own line says it.
bool instrumentAsked(const std::string& s, const std::vector<RequestWord>& words, const std::vector<RefusedInstrument>& refusedNames,
                     const std::string& kw, TrackRole role, std::vector<std::string>* refused) {
    bool asked = false;
    for (const RequestWord& w : words) {
        if (!namesInstrument(w.text, kw, role)) continue;
        if (std::any_of(refusedNames.begin(), refusedNames.end(), [&](const RefusedInstrument& n) { return w.at >= n.from && w.at < n.to; })) continue;
        const std::string r = refusalBefore(s, w.at);
        if (r.empty()) asked = true;
        else if (refused) refused->push_back(r + " " + w.text);
    }
    return asked;
}
std::string refusalLine(const std::string& phrase) {
    return "\"" + phrase + "\" is not understood: the text cannot leave a part out, so " + refusedPart(phrase) + " may still play";
}
bool hasRequestWord(const std::vector<RequestWord>& words, std::string_view w) {
    return std::any_of(words.begin(), words.end(), [&](const RequestWord& x) { return x.text == w; });
}
// The mood words, in the order the first match wins.
const std::vector<const char*>& moodWords() {
    static const std::vector<const char*> words = {"dark", "bright", "happy", "sad", "calm", "energetic", "melancholic", "uplifting",
                                                   "tense", "dreamy", "nostalgic", "epic"};
    return words;
}
}  // namespace

const std::vector<std::string>& noteValueWords() {
    static const std::vector<std::string> words = {"note", "hat", "hihat", "hi-hat", "bass line", "bassline", "arp", "arpeggio", "roll", "triplet"};
    return words;
}
const std::vector<std::string>& describingWords() {
    static const std::vector<std::string> words = {"straight", "swung", "dotted", "closed", "open", "steady", "running", "fast", "soft", "synth", "bass"};
    return words;
}

namespace {
bool meterDigit(const std::string& s, std::size_t i) { return i < s.size() && s[i] >= '0' && s[i] <= '9'; }
bool meterLetter(const std::string& s, std::size_t i) {
    return i < s.size() && (std::isalnum(static_cast<unsigned char>(s[i])) || static_cast<unsigned char>(s[i]) >= 0x80);
}
// A word of `list` (with an optional plural "s") at i of the lower-cased text, ending a word; the index after it.
std::optional<std::pair<std::string, std::size_t>> listWordAt(const std::string& s, std::size_t i, const std::vector<std::string>& list) {
    for (const auto& w : list) {
        if (s.compare(i, w.size(), w) != 0) continue;
        std::size_t e = i + w.size();
        if (e < s.size() && s[e] == 's' && !meterLetter(s, e + 1)) ++e;
        if (!meterLetter(s, e)) return std::make_pair(w, e);
    }
    return std::nullopt;
}
std::size_t meterGap(const std::string& s, std::size_t i, bool hyphen) {
    const std::size_t from = i;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
    if (hyphen && i == from && i < s.size() && s[i] == '-') ++i;
    return i;
}
// MG-3952 FR-001/FR-002: after a fraction ending at `end`, a note word follows (directly or after one describing word).
std::optional<std::string> noteWordAfter(const std::string& s, std::size_t end) {
    const std::size_t i = meterGap(s, end, true);
    if (i == end) return std::nullopt;
    if (auto n = listWordAt(s, i, noteValueWords())) return n->first;
    if (auto d = listWordAt(s, i, describingWords())) {
        const std::size_t j = meterGap(s, d->second, true);
        if (j > d->second)
            if (auto n = listWordAt(s, j, noteValueWords())) return n->first;
    }
    return std::nullopt;
}
constexpr const char* kMetreUnread = " in the text is not read as a metre";
constexpr const char* kMetreRefused = " is refused, so it gives no metre";
}  // namespace

bool metreNoteLine(const std::string& conflict) {
    return conflict.find(kMetreUnread) != std::string::npos || conflict.find(kMetreRefused) != std::string::npos;
}

StatedMeter statedMeterInPrompt(const std::string& prompt, RequestReading reading) {
    const std::string s = lower(prompt);
    const bool words = reading >= RequestReading::MetreWords;
    StatedMeter out;
    std::size_t i = 0;
    while (i < s.size()) {
        const std::size_t from = i;
        if (!meterDigit(s, from) || (from > 0 && (meterLetter(s, from - 1) || s[from - 1] == '/' || s[from - 1] == '.' || s[from - 1] == ','))) {
            ++i;
            continue;
        }
        std::size_t numEnd = from;
        while (meterDigit(s, numEnd)) ++numEnd;
        std::size_t slash = numEnd;
        while (slash < s.size() && s[slash] == ' ') ++slash;
        std::size_t denFrom = slash + 1;
        while (denFrom < s.size() && s[denFrom] == ' ') ++denFrom;
        std::size_t end = denFrom;
        while (meterDigit(s, end)) ++end;
        if (numEnd - from > 2 || slash >= s.size() || s[slash] != '/' || end == denFrom) {
            i = numEnd;
            continue;
        }
        i = end;
        const std::string den = s.substr(denFrom, end - denFrom);
        // no part of a longer word, number, date or fraction ("1/16th", "12/25/2026", "1/2.5")
        const bool joined = meterLetter(s, end) || (end < s.size() && s[end] == '/') || (end + 1 < s.size() && s[end] == '.' && meterDigit(s, end + 1));
        if (joined || !(den == "2" || den == "4" || den == "8" || den == "16")) continue;
        const int n = std::stoi(s.substr(from, numEnd - from));
        const int d = std::stoi(den);
        if (const auto word = noteWordAfter(s, end); word && (n == 1 || *word == "note")) continue;  // a note value
        if (words && n == 1 && !detail::oneBeatMetreAt(s, end)) continue;  // MG-5030: also "1/16 synth line", "1/8 delay"
        const std::string text = prompt.substr(from, end - from);
        if (n < 1 || n > 32) {
            out.conflicts.push_back("metre " + text + " in the text is not used: a metre has 1 to 32 beats");
            continue;
        }
        if (!out.meter) {
            out.meter = std::make_pair(n, d);
            out.text = text;
            out.source = "explicit";
        }
    }
    if (words) {  // MG-4310
        if (out.meter) return out;
        const auto said = detail::metreWords(prompt);
        out.meter = said.meter;
        out.text = said.text;
        out.source = !said.meter ? "" : said.genreWord ? "inherited" : "explicit";
        if (!said.meter && !said.unread.empty())
            out.conflicts.push_back("\"" + said.unread + "\"" + kMetreUnread + "; write it as a fraction, for example 7/8");
        else if (!said.meter && !said.refused.empty()) {
            out.refused = out.conflicts.empty();
            out.conflicts.push_back("\"" + said.refused + "\"" + kMetreRefused);
        }
        return out;
    }
    if (!out.meter && s.find("waltz") != std::string::npos) {
        out.meter = std::make_pair(3, 4);
        out.text = "waltz";
        out.source = "inherited";
    }
    return out;
}

const std::vector<std::pair<std::string, TrackRole>>& joinedInstrumentWords() {
    static const std::vector<std::pair<std::string, TrackRole>> words = {
        {"arpeggiated", TrackRole::Arpeggio}, {"arpeggiator", TrackRole::Arpeggio}, {"bassline", TrackRole::Bass}, {"subbass", TrackRole::Bass},
        {"synthbass", TrackRole::Bass}, {"basses", TrackRole::Bass}, {"drumbeat", TrackRole::Drums}, {"drumkit", TrackRole::Drums},
        {"drummer", TrackRole::Drums}, {"drumming", TrackRole::Drums}, {"guitarist", TrackRole::Guitar}};
    return words;
}

ConstraintSet compileNewPrompt(const std::string& prompt) {
    return compilePrompt(prompt, PromptKeyGrammar::Current, PromptTempoGrammar::Current, kNewestRequestReading);
}

ConstraintSet compilePrompt(const std::string& prompt, PromptKeyGrammar grammar, PromptTempoGrammar tempoGrammar, RequestReading reading) {
    ConstraintSet c;
    std::string s = lower(prompt);
    c.keyResolution = {false, "", "key not stated in the prompt"};
    if (s.empty()) { c.presetResolution = gen::resolvePromptPreset(s); return c; }
    // MG-634: the deterministic alias table (every preset id and name plus curated synonyms, whole words, earliest
    // then longest wins); on no match the genre stays unset and the resolution carries the fallback announcement.
    std::string genreText = s;
    if (reading >= RequestReading::MetreWords)  // MG-4310: "not a waltz" doesn't ask for a waltz
        if (const auto said = detail::metreWords(prompt); !said.refused.empty()) genreText.replace(said.refusedAt, said.refused.size(), said.refused.size(), ' ');
    c.presetResolution = gen::resolvePromptPreset(genreText);
    if (!c.presetResolution.fallback) c.genre = c.presetResolution.preset;
    if (c.genre) c.explicitChoices.push_back("genre=" + *c.genre);
    std::smatch m;
    // tempo (MG-064 tempo fix: grammar documented in ai.h; Round1 = the historical regex)
    std::vector<std::string> refusedTempi;  // MG-4134: "not 140 bpm" (reading 3)
    const auto tempi = tempoGrammar == PromptTempoGrammar::Round1 ? round1Tempi(prompt) : currentTempi(prompt, reading, &refusedTempi);
    for (const auto& r : refusedTempi) c.conflicts.push_back("\"" + r + "\" is refused, so it is not the tempo");
    for (const auto& t : tempi) {  // MG-4134: a correction is named, never silent; so is one not taken
        if (t.correctedFrom != 0) c.conflicts.push_back("tempo " + formatBpm(t.correctedFrom) + " corrected to " + formatBpm(t.bpm));
        for (const auto& u : t.unread)
            c.conflicts.push_back("\"" + u + "\" is not read as a new tempo, so the tempo stays " + formatBpm(t.bpm));
    }
    if (!tempi.empty()) {
        c.tempo = tempi.front().bpm;
        c.explicitChoices.push_back("tempo");
        c.tempoResolution = {true, tempi.front().text, tempi.front().range, tempi.front().quartersPerBeat};
        // MG-2550: a range plus an accelerando word is a gradual change from the lower to the upper bound.
        if (tempoGrammar == PromptTempoGrammar::Current && tempi.front().range && tempi.front().high > tempi.front().low &&
            tempi.front().quartersPerBeat == 1 && hasAccelerandoWord(s)) {
            c.tempoStart = tempi.front().low;
            c.tempoEnd = tempi.front().high;
        }
        if (tempoGrammar == PromptTempoGrammar::Current)
            for (std::size_t i = 1; i < tempi.size(); ++i)
                if (std::abs(tempi[i].bpm - tempi.front().bpm) > 1e-9) {
                    c.conflicts.push_back("several tempi stated; using the first (" + formatBpm(tempi.front().bpm) + " BPM)");
                    break;
                }
    }
    // keys (MG-064 fix: grammar documented in ai.h; Round1 = the historical regex)
    std::vector<KeySignature> keys;
    const auto stated = statedKeysInPrompt(prompt, grammar);
    for (const auto& k : stated) keys.push_back(k.key);
    if (!keys.empty()) {
        c.key = keys.front();
        c.explicitChoices.push_back("key");
        // quote the words that stated the key, with a directly preceding "in " ("in E", "in B-flat minor")
        const auto& k0 = stated.front();
        std::string quote = k0.text;
        if (k0.offset >= 3 && lower(prompt.substr(k0.offset - 3, 3)) == "in " && (k0.offset == 3 || !std::isalnum(static_cast<unsigned char>(prompt[k0.offset - 4]))))
            quote = prompt.substr(k0.offset - 3, 3) + quote;
        // MG-3381: the mode source is kept apart from the tonic; a bare tonic is major by default, never "stated major"
        const std::string how = k0.modeStated ? " (stated \"" + quote + "\")" : " (tonic stated \"" + quote + "\"; mode not stated, major by default)";
        c.keyResolution = {true, quote, "key " + describeKey(k0.key, isFlatSpelling(k0.text)) + how, k0.modeStated};
    }
    else c.keyResolution = {false, "", "key not stated in the prompt"};
    if (keys.size() > 1) c.conflicts.push_back("several keys requested; using the first (" + theory::spellPitchClass(keys[0].tonic, false) + " " + keys[0].scale + ")");
    if (std::regex_search(s, m, std::regex(R"((\d+(?:\.\d+)?)\s*(?:minutes|minute|mins|min)\b)"))) { c.durationSeconds = std::stod(m[1]) * 60.0; c.durationText = m[0]; }
    else if (std::regex_search(s, m, std::regex(R"((\d+)\s*(?:seconds|second|secs|sec)\b)"))) { c.durationSeconds = std::stod(m[1]); c.durationText = m[0]; }
    if (reading >= RequestReading::NoteValues) {  // MG-3952: note values are no metre; an impossible metre is named
        StatedMeter sm = statedMeterInPrompt(prompt, reading);
        c.meter = sm.meter;
        c.meterText = sm.text;
        c.meterSource = sm.source;
        for (auto& x : sm.conflicts) c.conflicts.push_back(std::move(x));
    }
    else if (std::regex_search(s, m, std::regex(R"(\b(\d{1,2})\s*/\s*(2|4|8|16)\b)"))) { c.meter = std::make_pair(std::stoi(m[1]), std::stoi(m[2])); c.meterText = m[0]; c.meterSource = "explicit"; }
    else if (s.find("waltz") != std::string::npos) { c.meter = std::make_pair(3, 4); c.meterText = "waltz"; c.meterSource = "inherited"; }
    if (grammar == PromptKeyGrammar::Current) {  // MG-3385: a length in number words, kept apart (readAsNewBrief takes it)
        static const std::vector<std::pair<const char*, int>> numbers = {
            {"one", 1}, {"two", 2}, {"three", 3}, {"four", 4}, {"five", 5}, {"six", 6}, {"seven", 7}, {"eight", 8}, {"nine", 9},
            {"ten", 10}, {"eleven", 11}, {"twelve", 12}, {"thirteen", 13}, {"fourteen", 14}, {"fifteen", 15}, {"sixteen", 16},
            {"seventeen", 17}, {"eighteen", 18}, {"nineteen", 19}, {"twenty", 20}, {"thirty", 30}, {"forty", 40}, {"fifty", 50},
            {"sixty", 60}, {"ninety", 90}};
        std::string alternatives;
        for (const auto& n : numbers) alternatives += (alternatives.empty() ? "" : "|") + std::string(n.first);
        if (std::regex_search(s, m, std::regex("\\b(" + alternatives + ")[ -](minutes|minute|seconds|second)\\b"))) {
            int value = 0;
            for (const auto& n : numbers)
                if (m[1] == n.first) value = n.second;
            c.proseDurationSeconds = value * (m[2].str().rfind("minute", 0) == 0 ? 60.0 : 1.0);
            c.proseDurationText = prompt.substr(static_cast<std::size_t>(m.position(0)), static_cast<std::size_t>(m.length(0)));
        }
    }
    // MG-3948: Earlier finds these words also inside other words (stored work); WholeWords reads whole words only.
    const bool whole = reading >= RequestReading::WholeWords;
    const std::vector<RequestWord> words = whole ? requestWordsOf(s) : std::vector<RequestWord>{};
    const auto said = [&](const char* w) { return whole ? hasRequestWord(words, w) : s.find(w) != std::string::npos; };
    if (reading >= RequestReading::NoteValues) {  // MG-4134: a refused part is not asked for, and the refusal is named
        std::vector<RefusedInstrument> refusedNames;  // "without violin": no request, so the plan adds no violin
        auto requests = instrumentRequestsInPrompt(prompt, refusedNames);
        if (grammar == PromptKeyGrammar::Current) c.instrumentRequests = std::move(requests);
        else refusedNames.clear();
        std::vector<std::pair<TrackRole, std::vector<std::string>>> refusedParts;
        for (const auto& [kw, role] : instrumentWords()) {
            std::vector<std::string> refused;
            if (instrumentAsked(s, words, refusedNames, kw, role, &refused)) {
                if (std::find(c.instruments.begin(), c.instruments.end(), role) == c.instruments.end()) c.instruments.push_back(role);
            } else if (!refused.empty()) {
                refusedParts.emplace_back(role, std::move(refused));
            }
        }
        for (const auto& [role, phrases] : refusedParts) {
            if (std::find(c.instruments.begin(), c.instruments.end(), role) != c.instruments.end()) continue;  // asked for elsewhere
            for (const auto& phrase : phrases)
                if (std::find(c.conflicts.begin(), c.conflicts.end(), refusalLine(phrase)) == c.conflicts.end()) c.conflicts.push_back(refusalLine(phrase));
        }
        for (const auto& n : refusedNames)
            if (!n.askedElsewhere && std::find(c.conflicts.begin(), c.conflicts.end(), refusalLine(n.phrase)) == c.conflicts.end())
                c.conflicts.push_back(refusalLine(n.phrase));
    } else {
        for (const auto& [kw, role] : instrumentWords())
            if (instrumentNamed(s, words, whole, kw, role) && std::find(c.instruments.begin(), c.instruments.end(), role) == c.instruments.end())
                c.instruments.push_back(role);
    }
    for (const char* mood : moodWords())
        if (said(mood)) { c.mood = mood; break; }
    if (said("experimental") || said("adventurous") || said("wild")) c.creativity = 0.85;
    if (said("conservative") || said("traditional")) c.creativity = 0.2;
    bool veryComplex = !whole && s.find("very complex") != std::string::npos;
    for (std::size_t i = 1; whole && i < words.size(); ++i)
        if (words[i - 1].text == "very" && words[i].text == "complex" && words[i].spaceBefore) veryComplex = true;
    if (veryComplex) c.complexity = 0.9;
    else if (said("complex")) c.complexity = 0.8;
    else if (said("simple")) c.complexity = 0.2;
    if (c.genre && c.tempo) {
        auto p = gen::findPreset(*c.genre);
        if (p && gen::tempoRangeDeviation(p.value(), *c.tempo) > gen::kSoftRangeWarnDeviation)  // soft range: note only beyond 10%
            c.conflicts.push_back("tempo " + std::to_string(static_cast<int>(*c.tempo)) + " BPM is unusual for " + *c.genre + " (" +
                                  std::to_string(static_cast<int>(p.value().tempoMin)) + "-" + std::to_string(static_cast<int>(p.value().tempoMax)) + "); explicit choice kept");
    }
    if (c.mood && *c.mood == "calm" && c.tempo && *c.tempo > 150) c.conflicts.push_back("calm mood requested with a fast tempo");
    if (c.tempo && (*c.tempo < 40 || *c.tempo > 200)) c.conflicts.push_back("tempo outside 40-200 BPM");
    if (grammar == PromptKeyGrammar::Current && reading < RequestReading::NoteValues) c.instrumentRequests = instrumentRequestsInPrompt(prompt);  // MG-3321
    return c;
}

// ---------------- MG-2207 ----------------
namespace {
struct PromptWord { std::size_t at = 0, size = 0; };

bool promptWordByte(const std::string& s, std::size_t i) {
    return i < s.size() && (std::isalnum(static_cast<unsigned char>(s[i])) || static_cast<unsigned char>(s[i]) >= 0x80);
}

std::vector<PromptWord> promptWords(const std::string& s) {
    std::vector<PromptWord> out;
    for (std::size_t i = 0; i < s.size();) {
        if (!promptWordByte(s, i)) { ++i; continue; }
        const std::size_t from = i;
        while (true) {
            if (promptWordByte(s, i)) { ++i; continue; }
            if (i < s.size() && std::string_view("-'./").find(s[i]) != std::string_view::npos && i > from && promptWordByte(s, i + 1)) { ++i; continue; }
            if (i < s.size() && s[i] == '#' && i > from && std::isalpha(static_cast<unsigned char>(s[i - 1]))) { ++i; continue; }
            break;
        }
        out.push_back({from, i - from});
    }
    return out;
}

// Words that ask for nothing by themselves: function words and words that only name a field or the song.
bool commonPromptWord(const std::string& w) {
    static const std::set<std::string> words = {
        "a", "about", "all", "also", "an", "and", "any", "are", "as", "at", "be", "beat", "beats", "bpm", "but", "by", "can",
        "compose", "composition", "create", "do", "for", "from", "generate", "genre", "give", "has", "have", "i", "in", "into",
        "is", "it", "its", "key", "length", "let", "like", "long", "make", "me", "meter", "metre", "min", "mins", "minute",
        "minutes", "mood", "music", "my", "of", "on", "or", "per", "piece", "please", "sec", "second", "seconds", "secs",
        "signature", "should", "so", "some", "song", "style", "tempo", "that", "the", "then", "this", "time", "to", "track",
        "tune", "very", "want", "was", "we", "with", "would", "write", "you"};
    return words.count(w) > 0;
}

std::string optText(const std::optional<double>& v) { return v ? formatBpm(*v) : std::string("-"); }

// Everything of a compile result that the planner or the announcements use; quoted matched text is left out, because
// blanking a neighbour may change a quote without changing the plan.
std::string promptReading(const ConstraintSet& c) {
    std::ostringstream o;
    o << "g=" << c.genre.value_or("-") << ";p=" << c.presetResolution.preset << "/" << c.presetResolution.fallback << "/"
      << c.presetResolution.unmatchedGenre;
    for (const auto& x : c.presetResolution.alsoMatched) o << "+" << x;
    for (const auto& x : c.presetResolution.otherUnmatched) o << "~" << x;
    o << ";t=" << optText(c.tempo) << "/" << optText(c.tempoStart) << "/" << optText(c.tempoEnd) << "/" << c.tempoResolution.stated << "/"
      << c.tempoResolution.range << "/" << c.tempoResolution.quartersPerBeat;
    o << ";k=" << (c.key ? describeKey(*c.key) : std::string("-")) << ";d=" << optText(c.durationSeconds);
    o << ";m=" << (c.meter ? std::to_string(c.meter->first) + "/" + std::to_string(c.meter->second) : std::string("-"));
    o << ";i=";
    for (auto r : c.instruments) o << static_cast<int>(r) << ",";
    o << ";pd=" << c.proseDurationText << ";ms=" << c.meterSource;  // MG-3385: a length in words is read
    o << ";ir=";  // MG-3321: an instrument name is read, so the MG-2207 notice does not list it
    for (const auto& r : c.instrumentRequests) o << r.instrument << "@" << static_cast<int>(r.role) << "/" << r.takenBy << ",";
    o << ";mood=" << c.mood.value_or("-") << ";cr=" << c.creativity << ";cx=" << c.complexity << ";c=";
    for (const auto& x : c.conflicts) o << x << "|";
    return o.str();
}
}  // namespace

std::vector<std::string> unsupportedPromptWords(const std::string& prompt, RequestReading reading) {
    const std::vector<PromptWord> words = promptWords(prompt);
    if (words.empty() || words.size() > kUnsupportedWordLimit) return {};
    const auto read = [&](const std::string& t) { return compilePrompt(t, PromptKeyGrammar::Current, PromptTempoGrammar::Current, reading); };
    const ConstraintSet whole = read(prompt);
    const std::string asWritten = promptReading(whole);
    const std::string nothing = promptReading(read(""));
    std::set<std::string> done;  // common, genre-phrase or already listed words (lower case)
    for (const auto& w : promptWords(whole.presetResolution.matchedPhrase)) done.insert(lower(whole.presetResolution.matchedPhrase.substr(w.at, w.size)));
    std::vector<std::string> out;
    for (const auto& w : words) {
        const std::string word = prompt.substr(w.at, w.size);
        const std::string key = lower(word);
        if (commonPromptWord(key) || done.count(key)) continue;
        std::string blanked = prompt;
        blanked.replace(w.at, w.size, w.size, 'x');
        if (promptReading(read(blanked)) != asWritten) continue;  // the word has an effect here
        if (promptReading(read(word)) != nothing) continue;        // the word is read on its own (also elsewhere)
        done.insert(key);
        out.push_back(word);
    }
    return out;
}

std::string unsupportedWordsNotice(const std::string& prompt, RequestReading reading) {
    if (promptWords(prompt).size() > kUnsupportedWordLimit) return "notice: prompt too long to check for unsupported words";
    const auto words = unsupportedPromptWords(prompt, reading);
    if (words.empty()) return "";
    std::string line = "notice: unsupported words ignored: ";
    for (std::size_t i = 0; i < words.size(); ++i) line += (i ? ", \"" : "\"") + words[i] + "\"";
    return line;
}

bool requestReadingsDiffer(const std::string& prompt, RequestReading a, RequestReading b) {
    const auto read = [&](RequestReading r) { return promptReading(compilePrompt(prompt, PromptKeyGrammar::Current, PromptTempoGrammar::Current, r)); };
    return a != b && read(a) != read(b);
}

RequestReading leastReadingLikeNewest(const std::string& prompt) {
    return requestReadingsDiffer(prompt, RequestReading::NoteValues, kNewestRequestReading) ? kNewestRequestReading : RequestReading::NoteValues;
}

std::vector<std::string> statedInstrumentWords(const std::string& prompt, RequestReading reading) {
    const std::string s = lower(prompt);
    const bool whole = reading >= RequestReading::WholeWords;
    const std::vector<RequestWord> words = whole ? requestWordsOf(s) : std::vector<RequestWord>{};
    std::vector<std::string> out;
    const bool refusing = reading >= RequestReading::NoteValues;  // MG-4134: a refused part is not stated
    std::set<TrackRole> asked;
    std::vector<RefusedInstrument> refusedNames;
    if (refusing) (void)instrumentRequestsInPrompt(prompt, refusedNames);
    if (refusing)
        for (const auto& [kw, role] : instrumentWords())
            if (instrumentAsked(s, words, refusedNames, kw, role, nullptr)) asked.insert(role);
    for (const auto& [kw, role] : instrumentWords())
        if (instrumentNamed(s, words, whole, kw, role) && (!refusing || asked.count(role))) out.push_back(kw);
    return out;
}

std::vector<std::string> requestNoteLines(const ConstraintSet& c) {
    std::vector<std::string> out;
    for (const auto& line : c.conflicts)
        if (line.find("\" is not understood: the text cannot leave a part out") != std::string::npos ||
            (line.rfind("tempo ", 0) == 0 && line.find(" corrected to ") != std::string::npos) ||
            line.find("\" is not read as a new tempo, so the tempo stays ") != std::string::npos ||
            line.find("\" is refused, so it is not the tempo") != std::string::npos ||
            metreNoteLine(line) ||  // MG-4310
            line.rfind("several tempi stated; using the first", 0) == 0)  // "120 bpm, no, let's do 126 bpm" (the reader's finding)
            out.push_back(line);
    return out;
}

std::vector<std::string> earlierReadingDifferences(const std::string& prompt) {
    std::vector<std::string> out;
    if (!requestReadingsDiffer(prompt, RequestReading::Earlier, kNewestRequestReading)) return out;
    const auto read = [&](RequestReading r) { return compilePrompt(prompt, PromptKeyGrammar::Current, PromptTempoGrammar::Current, r); };
    const ConstraintSet earlier = read(RequestReading::Earlier), newest = read(kNewestRequestReading);
    if (promptReading(read(RequestReading::WholeWords)) != promptReading(earlier))
        for (const auto& w : wordsReadInside(prompt)) out.push_back("\"" + w.word + "\" counts inside \"" + w.inside + "\"");
    if (earlier.meter && earlier.meterSource == "explicit" && earlier.meterText != newest.meterText)
        out.push_back("\"" + earlier.meterText + "\" is the metre");
    else if (earlier.meter && earlier.meterText != newest.meterText)  // MG-4310: a waltz beside words, or a refused one
        out.push_back("\"" + earlier.meterText + "\" is the metre");
    else if (!earlier.meter && newest.meter)
        out.push_back("\"" + newest.meterText + "\" is not read as the metre");
    // MG-4134: the tempo (spoken form, correction) and the refusals
    if (earlier.tempo != newest.tempo && earlier.tempoResolution.stated)
        out.push_back("\"" + earlier.tempoResolution.matched + "\" is " + formatBpm(*earlier.tempo) + " BPM");
    else if (earlier.tempo != newest.tempo)
        out.push_back("the tempo is not read from the text");
    const std::string refusal = "\" is not understood: the text cannot leave a part out";
    for (const auto& line : newest.conflicts)
        if (const auto at = line.find(refusal); at != std::string::npos && line.size() > 1) {
            const std::string phrase = line.substr(1, at - 1);
            out.push_back("\"" + phrase + "\" asks for " + refusedPart(phrase));
        }
    if (out.empty()) out.push_back("its words are read the earlier way");  // never a difference without a note
    return out;
}

std::vector<WordInside> wordsReadInside(const std::string& prompt) {
    const std::string s = lower(prompt);
    std::vector<std::pair<std::string, std::optional<TrackRole>>> keys;  // every word the earlier reading looks for
    for (const auto& [kw, role] : instrumentWords()) keys.push_back({kw, role});
    for (const char* w : moodWords()) keys.push_back({w, std::nullopt});
    for (const char* w : {"experimental", "adventurous", "wild", "conservative", "traditional", "complex", "simple"}) keys.push_back({w, std::nullopt});
    std::vector<WordInside> out;
    for (const RequestWord& w : requestWordsOf(s))
        for (const auto& [kw, role] : keys) {
            if (w.text.find(kw) == std::string::npos || w.text == kw) continue;
            if (role && namesInstrument(w.text, kw, *role)) continue;  // a plural or a joined form is read by both
            const bool seen = std::any_of(out.begin(), out.end(), [&](const WordInside& x) { return x.word == kw && x.inside == w.text; });
            if (!seen) out.push_back({kw, w.text});
        }
    return out;
}

// ---------------- MG-065 ----------------

const std::vector<std::pair<std::string, TrackRole>>& instrumentWords() {
    static const std::vector<std::pair<std::string, TrackRole>> words = {
        {"piano", TrackRole::Piano}, {"keys", TrackRole::Piano}, {"strings", TrackRole::Strings}, {"arpeggio", TrackRole::Arpeggio}, {"arp", TrackRole::Arpeggio},
        {"bass", TrackRole::Bass}, {"drum", TrackRole::Drums}, {"percussion", TrackRole::Drums}, {"pad", TrackRole::Pad}, {"lead", TrackRole::Lead},
        {"guitar", TrackRole::Guitar}, {"brass", TrackRole::Brass}, {"trumpet", TrackRole::Brass}, {"horn", TrackRole::Brass}, {"flute", TrackRole::Winds},
        {"woodwind", TrackRole::Winds}, {"chords", TrackRole::Chords}};
    return words;
}

std::vector<TrackPlan> partsForInstruments(const gen::GenrePreset& preset, const std::vector<TrackRole>& instruments) {
    std::vector<TrackPlan> parts;
    const std::set<TrackRole> wanted(instruments.begin(), instruments.end());
    for (const auto& rs : preset.roles)
        if (wanted.empty() || wanted.count(rs.role) || rs.role == TrackRole::Drums || rs.role == TrackRole::Bass || rs.role == TrackRole::Lead || rs.role == TrackRole::Pad)
            parts.push_back({rs.role, rs.strategy, rs.instrument, ""});
    for (TrackRole r : instruments)
        if (std::none_of(parts.begin(), parts.end(), [&](const TrackPlan& t) { return t.role == r; })) parts.push_back({r, defaultStrategyFor(r), "", "added from prompt"});
    return parts;
}

Result<SongPlan> planFromConstraints(const ConstraintSet& c, std::uint64_t seed) {
    std::string genre = c.genre.value_or("progressive_trance");
    auto presetR = gen::findPreset(genre);
    if (!presetR) return presetR.error();
    const auto& preset = presetR.value();
    SongPlan p;
    p.title = "Untitled";
    p.genre = genre;
    p.tempo = std::clamp(c.tempo.value_or(preset.tempoDefault), 40.0, 200.0);
    if (c.tempoStart && c.tempoEnd) {  // MG-2550: an accelerando range starts at its lower bound; equal clamped bounds stay steady
        const double start = std::clamp(*c.tempoStart, 40.0, 200.0), end = std::clamp(*c.tempoEnd, 40.0, 200.0);
        if (std::abs(end - start) > 1e-9) { p.tempo = start; p.tempoEnd = end; }
    }
    // MG-3384: a steady tempo written with another note value keeps its unit and the number as written.
    if (c.newBrief && !p.tempoEnd && c.tempo && c.tempoResolution.stated && std::abs(c.tempoResolution.quartersPerBeat - 1) > 1e-9 &&
        c.tempoResolution.quartersPerBeat > 0 && !c.tempoResolution.matched.empty())
        p.tempoBeat = TempoBeat{c.tempoResolution.quartersPerBeat, *c.tempo / c.tempoResolution.quartersPerBeat, c.tempoResolution.matched};
    p.key = c.key.value_or(preset.defaultKey);
    if (c.meter) { p.meterNumerator = c.meter->first; p.meterDenominator = c.meter->second; }
    if (c.newBrief) {  // MG-3385: where the metre and the length came from
        p.sources["meter"] = !c.meter ? "default" : c.meterSource == "inherited" ? "inherited" : "explicit";
        p.sources["length"] = c.durationSeconds ? "explicit" : c.genre ? "inherited" : "default";
    }
    p.mood = c.mood.value_or("");
    auto form = gen::formTemplate(preset.form).value();
    int templateBars = 0;
    for (auto& f : form) templateBars += f.bars;
    int target = templateBars;
    if (c.durationSeconds) {
        double beatsPerBar = p.meterNumerator * 4.0 / p.meterDenominator;
        target = std::max(static_cast<int>(form.size()), static_cast<int>(std::lround(*c.durationSeconds * p.tempo / 60.0 / beatsPerBar)));
    }
    int assigned = 0;
    for (std::size_t i = 0; i < form.size(); ++i) {
        int bars = i + 1 == form.size() ? target - assigned : std::max(1, static_cast<int>(std::lround(double(form[i].bars) * target / templateBars)));
        if (i + 1 < form.size() && assigned + bars > target - static_cast<int>(form.size() - i - 1)) bars = std::max(1, target - assigned - static_cast<int>(form.size() - i - 1));
        assigned += bars;
        p.sections.push_back({form[i].label, form[i].type, std::max(1, bars), form[i].energy, ""});
    }
    p.tracks = partsForInstruments(preset, c.instruments);
    for (const auto& r : c.instrumentRequests) {  // MG-3321: a catalogued instrument name gives its part that instrument
        if (!c.newBrief || r.instrument.empty() || !r.takenBy.empty()) continue;  // a replayed brief plans as before
        auto t = std::find_if(p.tracks.begin(), p.tracks.end(), [&](const TrackPlan& x) { return x.role == r.role; });
        if (t == p.tracks.end()) {
            p.tracks.push_back({r.role, defaultStrategyFor(r.role), "", "added from prompt"});
            t = p.tracks.end() - 1;
        }
        t->instrument = r.instrument;
        p.instrumentsApplied = true;
    }
    p.themes = {"main theme: seed-derived 6-note motif recurring in high-energy sections (seed " + std::to_string(seed) + ")"};
    if (c.creativity > 0.7) p.themes.push_back("adventurous variation: wider transformations");
    p.provenance = "algorithmic";
    return p;
}

void readAsNewBrief(ConstraintSet& c) {
    c.newBrief = true;
    if (!c.durationSeconds && c.proseDurationSeconds) {
        c.durationSeconds = c.proseDurationSeconds;
        c.durationText = c.proseDurationText;
    }
}

std::string sourcesLine(const std::vector<SourceItem>& items) {
    std::string out = "prompt sources:";
    const std::pair<const char*, const char*> columns[] = {{"requested", "explicit"}, {"inherited", "inherited"}, {"defaulted", "default"}};
    bool first = true;
    for (const auto& [column, source] : columns) {
        std::string listed;
        for (const auto& it : items)
            if (it.source == source) listed += (listed.empty() ? "" : ", ") + it.control + " " + it.value + (it.option.empty() ? "" : " (" + it.option + ")");
        out += std::string(first ? " " : "; ") + column + " " + (listed.empty() ? "none" : listed);
        first = false;
    }
    return out;
}

gen::ComposeRequest requestFromPlan(const SongPlan& p, std::uint64_t seed) {
    gen::ComposeRequest r;
    r.title = p.title;
    r.preset = p.genre;
    r.tempo = p.tempo;
    r.tempoEnd = p.tempoEnd;  // MG-2550
    r.key = p.key;
    r.meterNumerator = p.meterNumerator;
    r.meterDenominator = p.meterDenominator;
    for (const auto& s : p.sections) r.sections.push_back({s.label, s.type, s.bars, s.energy, s.tension});
    for (const auto& t : p.tracks) {
        r.roles.push_back(t.role);
        if (gen::GeneratorRegistry::builtin().contains(t.engine)) r.strategyOverride[t.role] = t.engine;
        // MG-621 amendment 2026-12-03 (second): an AI- or planner-written lead runs with the chord snap when its engine
        // declares it (composeSong ignores the value otherwise); the engine default stays 0.
        if (t.role == TrackRole::Lead) r.roleParams[TrackRole::Lead]["chord_snap"] = 1.0;
        if (p.instrumentsApplied && !t.instrument.empty()) r.instrumentOverride[t.role] = t.instrument;  // MG-3321
    }
    r.seed = seed;
    return r;
}

void applyWizardDials(gen::ComposeRequest& r, double complexity, double creativity) {
    complexity = std::clamp(complexity, 0.0, 1.0);
    creativity = std::clamp(creativity, 0.0, 1.0);
    if (complexity != 0.5)
        for (auto& s : r.sections) s.energy = std::clamp(s.energy + (complexity - 0.5) * 0.6, 0.0, 1.0);
    if (creativity <= 0.3) {
        r.shareLabelMaterial = true;
        r.reuseTheme = true;
    }
    if (creativity >= 0.7) {
        const auto lead = r.roleParams.find(TrackRole::Lead);
        if (lead != r.roleParams.end() && lead->second.count("chord_snap")) lead->second["chord_snap"] = 0.0;
    }
}

WizardDialSteps wizardDialSteps(const gen::ComposeRequest& beforeDials) {
    WizardDialSteps steps;
    if (beforeDials.sections.empty()) return steps;
    steps.hasSections = true;
    const auto [lowest, highest] = std::minmax_element(beforeDials.sections.begin(), beforeDials.sections.end(),
                                                       [](const auto& a, const auto& b) { return a.energy < b.energy; });
    // Outward to the next step: the last stop is the first one at which every section has reached its limit.
    constexpr double kStep = WizardDialSteps::complexityStep, kTiny = 1e-9;
    const double low = 50 - highest->energy / 0.6 * 100, high = 50 + (1 - lowest->energy) / 0.6 * 100;
    steps.complexityLow = static_cast<int>(std::max(0.0, std::floor(low / kStep + kTiny) * kStep));
    steps.complexityHigh = static_cast<int>(std::min(100.0, std::ceil(high / kStep - kTiny) * kStep));
    return steps;
}

int snapCreativity(int value) {
    const auto& stops = WizardDialSteps::creativityStops;
    return value <= stops[0] ? stops[0] : value >= stops[2] ? stops[2] : stops[1];
}

int snapComplexity(int value, const WizardDialSteps& steps) {
    constexpr int kStep = WizardDialSteps::complexityStep;
    return std::clamp((std::clamp(value, 0, 100) + kStep / 2) / kStep * kStep, steps.complexityLow, steps.complexityHigh);
}

std::vector<std::string> checkWizardDialState(const WizardDialSteps& steps, int complexity, int creativity, int shownLow, int shownHigh) {
    std::vector<std::string> wrong;
    if (snapCreativity(creativity) != creativity) wrong.push_back("creativity " + std::to_string(creativity) + " is not a stop");
    if (complexity % WizardDialSteps::complexityStep != 0) wrong.push_back("complexity " + std::to_string(complexity) + " is not a step");
    if (complexity < steps.complexityLow || complexity > steps.complexityHigh)
        wrong.push_back("complexity " + std::to_string(complexity) + " is outside the range");
    if (shownLow != steps.complexityLow || shownHigh != steps.complexityHigh)
        wrong.push_back("the shown range is not " + std::to_string(steps.complexityLow) + " to " + std::to_string(steps.complexityHigh));
    return wrong;
}

std::vector<PhraseRequest> phraseRequests(const SongPlan& p) {
    std::vector<PhraseRequest> out;
    for (std::size_t ti = 0; ti < p.tracks.size(); ++ti) {
        int bar = 0;
        for (std::size_t si = 0; si < p.sections.size(); ++si) {
            const auto& s = p.sections[si];
            out.push_back({static_cast<int>(ti), static_cast<int>(si), bar, s.bars, p.tracks[ti].role,
                           roleName(p.tracks[ti].role) + " for " + s.type + " at energy " + std::to_string(s.energy).substr(0, 4)});
            bar += s.bars;
        }
    }
    return out;
}

// ---------------- MG-066 ----------------
Result<PhraseValidation> parsePhraseJson(const std::string& text, const PhraseRequest& req, const TimeMap& tm, int low, int high) {
    using R = Result<PhraseValidation>;
    auto obj = firstJsonObject(text);
    if (!obj) return R::fail("phrase.no_json", "response contains no JSON object");
    Json::Limits lim; lim.maxBytes = 512 * 1024; lim.maxDepth = 8;
    auto j = Json::parse(*obj, lim);
    if (!j) return R::fail("phrase.bad_json", j.error().message);
    if (!j.value()["notes"].isArray()) return R::fail("phrase.schema", "missing notes array");
    const auto& notes = j.value()["notes"].asArray();
    if (notes.size() > 4096) return R::fail("phrase.too_many", "too many notes");
    PhraseValidation v;
    Tick base = tm.barToTick(req.startBar), len = tm.barToTick(req.startBar + req.bars) - base;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        const auto& n = notes[i];
        std::string why;
        if (!n["start"].isInt() || !n["duration"].isInt() || !n["pitch"].isInt() || !n["velocity"].isInt()) why = "non-integer field";
        else if (n["start"].asInt() < 0 || n["duration"].asInt() <= 0 || n["start"].asInt() + n["duration"].asInt() > len) why = "outside phrase";
        else if (n["pitch"].asInt() < std::max(0, low) || n["pitch"].asInt() > std::min(127, high)) why = "pitch out of range";
        else if (n["velocity"].asInt() < 1 || n["velocity"].asInt() > 127) why = "velocity out of range";
        if (!why.empty()) { v.rejected.push_back("note " + std::to_string(i) + ": " + why); continue; }
        v.notes.push_back({0, base + n["start"].asInt(), n["duration"].asInt(), static_cast<int>(n["pitch"].asInt()), static_cast<int>(n["velocity"].asInt())});
    }
    return v;
}

Result<PhraseOutcome> generatePhraseWithModel(PlanProvider& p, Composition& c, StableId trackId, const PhraseRequest& req,
                                              const std::string& fallbackStrategy, int maxAttempts) {
    using R = Result<PhraseOutcome>;
    Track* t = c.findTrack(trackId);
    if (!t) return R::fail("phrase.no_track", "unknown track");
    if (t->locked) return R::fail("phrase.locked", "track is locked; regeneration refused");
    // Hard limits are the instrument's playable range (orchestration lanes are only arrangement guidance).
    const auto& inst = theory::roleRangeInSong(c, t->role, t->program);  // MG-3547
    int low = inst.low, high = inst.high;
    Tick a = c.timeMap.barToTick(req.startBar), b = c.timeMap.barToTick(req.startBar + req.bars);
    const OwnedBars bars = ownedBars(c, a, b);  // MG-5404: the early first note of the next bar stays
    auto replaceRegion = [&](std::vector<Note> fresh) {
        std::vector<Note> kept;
        for (const auto& n : t->notes) if (n.locked || !bars.contains(n)) kept.push_back(n);
        fitBesideKept(fresh, kept, bars);
        for (auto n : fresh) { n.id = c.allocateId(); kept.push_back(n); }
        t->notes = std::move(kept);
        t->sortEvents();
    };
    PhraseOutcome out;
    std::string chords;
    for (const auto& ch : c.chords) if (ch.start >= a && ch.start < b) chords += plainValue(ch.symbol) + (ch.estimated ? " (estimated) " : " ");  // MG-1602
    const KeySignature key = edit::keyInBar(c, req.startBar);  // MG-1663
    std::string user = "Write a " + req.instruction + ". Bars: " + std::to_string(req.bars) + ", PPQ " + std::to_string(c.timeMap.ppq()) +
                       ", key " + theory::spellPitchClass(key.tonic, false) + " " + plainValue(key.scale) + ", chords: " + chords +
                       ". Pitch range " + std::to_string(low) + "-" + std::to_string(high) +
                       ". Reply only {\"notes\":[{\"start\":ticks from phrase start,\"duration\":ticks,\"pitch\":int,\"velocity\":int}]}.";
    for (int i = 1; i <= std::max(1, maxAttempts); ++i) {
        auto resp = p.complete("You write short original MIDI phrases as JSON. No prose.", user);
        if (!resp.ok) { out.log.push_back("attempt " + std::to_string(i) + ": provider error " + resp.error); continue; }
        auto parsed = parsePhraseJson(resp.text, req, c.timeMap, low, high);
        if (!parsed || parsed.value().notes.empty()) {
            out.log.push_back("attempt " + std::to_string(i) + ": " + (parsed ? "no valid notes" : parsed.error().message));
            continue;
        }
        replaceRegion(parsed.value().notes);
        out.usedModel = true;
        out.engine = p.isMock() ? "mock" : "llm:" + resp.model;
        out.source = p.isMock() ? "mock" : "model";  // MG-2302: mocks never count as model validation
        out.modelValidation = !p.isMock();
        out.validationNote = p.isMock() ? "mock result: not model validation" : "";
        for (const auto& r : parsed.value().rejected) out.log.push_back("rejected " + r);
        return out;
    }
    gen::StrategyInput in;
    in.ctx = gen::contextFromComposition(c, req.startBar);
    in.role = t->role;
    in.startBar = req.startBar;
    in.bars = req.bars;
    in.low = low;
    in.high = high;
    auto notes = gen::GeneratorRegistry::builtin().run(fallbackStrategy, in, RandomStream(c.seed).substream("phrase-fallback"));
    if (!notes) return notes.error();
    replaceRegion(notes.value());
    out.engine = fallbackStrategy;
    out.log.push_back("model output unusable; deterministic fallback " + fallbackStrategy);
    out.source = "fallback";  // MG-2302
    out.validationNote = "fallback: not model validation";
    return out;
}

// ---------------- MG-067 ----------------
Result<CriticReport> parseCriticJson(const std::string& text, const Composition& c, const std::string& source) {
    using R = Result<CriticReport>;
    auto obj = firstJsonObject(text);
    if (!obj) return R::fail("critic.no_json", "critic reply contains no JSON object");
    auto j = Json::parse(*obj);
    if (!j) return R::fail("critic.bad_json", j.error().message);
    if (!j.value()["issues"].isArray()) return R::fail("critic.schema", "missing issues array");
    static const std::set<std::string> cats = {"melody", "harmony", "rhythm", "arrangement", "dynamics", "form", "texture", "other"};
    CriticReport rep;
    rep.source = source;
    int total = c.totalBars();
    for (const auto& i : j.value()["issues"].asArray()) {
        CriticIssue ci;
        ci.section = i["section"].asString();
        ci.startBar = static_cast<int>(i["startBar"].asInt(-1));
        ci.bars = static_cast<int>(i["bars"].asInt(0));
        ci.category = i["category"].asString();
        ci.severity = i["severity"].asDouble(-1);
        ci.explanation = i["explanation"].asString().substr(0, 1000);
        ci.proposal = i["proposal"].asString().substr(0, 1000);
        if (!cats.count(ci.category) || !(ci.severity >= 0 && ci.severity <= 1) || ci.bars < 1 || ci.explanation.empty())
            return R::fail("critic.schema", "invalid critic issue (category/severity/bars/explanation)");
        if (ci.startBar < 0 || ci.startBar >= total) continue;  // localized outside the song: dropped
        rep.issues.push_back(ci);
        if (rep.issues.size() >= 100) break;
    }
    return rep;
}

std::string summarizeForCritic(const Composition& c) {
    const auto plain = [](const std::string& name) { return nameForProvider(name, PrivacyPolicy{}); };  // MG-3551
    std::ostringstream os;
    os << "title: (title withheld)\ntempo: " << c.timeMap.bpmAt(0) << " BPM\nkey: " << theory::spellPitchClass(c.key.tonic, false) << " " << plainValue(c.key.scale) << "\nsections:\n";
    for (const auto& s : c.sections) {
        os << "- " << plain(s.label) << " (" << plain(s.type) << ") bars " << s.startBar << "-" << s.startBar + s.bars << " energy " << s.energy << " chords:";
        Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
        int n = 0;
        for (const auto& ch : c.chords) if (ch.start >= a && ch.start < b && n++ < 16) os << " " << plainValue(ch.roman);
        os << "\n";
    }
    os << "tracks:\n";
    std::map<TrackRole, int> perRole;  // MG-179: tracks are labeled "<role> <n>", never by their (user-chosen) names
    for (const auto& t : c.tracks) {
        int lo = 127, hi = 0;
        for (const auto& n : t.notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        os << "- " << roleName(t.role) << " " << ++perRole[t.role] << " [" << roleName(t.role) << "] notes " << t.notes.size() << " range " << lo << "-" << hi << " density/section:";
        for (const auto& s : c.sections) os << " " << static_cast<int>(gen::sectionDensity(c, t, s) * 10) / 10.0;
        os << "\n";
    }
    std::string out = os.str();
    if (out.size() > 19000) out.resize(19000);
    return out;
}

// ---------------- MG-076 ----------------
bool OfflineAvailability::available(EngineKind kind, const std::string& engine) const {
    if (kind == EngineKind::Neural || kind == EngineKind::LLM) return false;
    return gen::GeneratorRegistry::builtin().contains(engine);
}

Result<std::vector<RouteDecision>> routeEngines(const std::vector<EngineChoice>& choices, const EngineAvailability& avail) {
    std::vector<RouteDecision> out;
    const auto& reg = gen::GeneratorRegistry::builtin();
    for (const auto& c : choices) {
        if (avail.available(c.kind, c.engine)) { out.push_back({c.role, c.engine, c.engine, c.kind, false, "available"}); continue; }
        if (c.fallback.empty() || !reg.contains(c.fallback))
            return Result<std::vector<RouteDecision>>::fail("router.no_fallback", "engine '" + c.engine + "' unavailable and no valid deterministic fallback for " + roleName(c.role));
        // MG-138: specialized neural engines were removed in round 2; legacy requests use their deterministic fallback.
        const bool legacyNeural = c.kind == EngineKind::Neural || c.engine.rfind("neural:", 0) == 0;
        out.push_back({c.role, c.engine, c.fallback, EngineKind::Procedural, true,
                       legacyNeural ? "legacy neural engine removed (round 2)" : "engine unavailable offline"});
    }
    return out;
}

Result<Composition> composeRouted(const gen::ComposeRequest& base, const std::vector<EngineChoice>& choices, const EngineAvailability& avail,
                                  std::vector<RouteDecision>* decisions, std::vector<gen::EngineSwap>* engineSwaps) {
    auto routes = routeEngines(choices, avail);
    if (!routes) return routes.error();
    gen::ComposeRequest r = base;
    for (const auto& d : routes.value()) {
        if (d.actualKind == EngineKind::Neural || d.actualKind == EngineKind::LLM)
            return Result<Composition>::fail("router.unsupported", "neural/LLM engines run through the optional worker host, not the core composer");
        r.strategyOverride[d.role] = d.actual;
    }
    gen::ComposeReport report;
    auto c = gen::composeSong(r, &report);
    if (!c) return c;
    if (engineSwaps) *engineSwaps = gen::engineSwaps(report);
    for (const auto& d : routes.value())
        c.value().metadata["route." + roleName(d.role)] = d.requested + " -> " + d.actual + (d.fellBack ? " (fallback: " + d.reason + ")" : "");
    if (decisions) *decisions = routes.value();
    return c;
}

}  // namespace mg::ai
