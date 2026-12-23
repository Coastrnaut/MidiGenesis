// See orchestration/song_spec.h.
#include "midigenesis/orchestration/song_spec.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>

#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/theory/theory.h"

namespace mg::orch {
namespace {

using Findings = std::vector<SpecFinding>;

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::string number(double v) {
    std::string s = std::to_string(v);
    s.erase(s.find_last_not_of('0') + 1);
    if (s.back() == '.') s.pop_back();
    return s;
}

// Links, paths and code have no place in a text that goes into a prompt or a plan.
bool plainPlan(std::string_view s) {
    for (const char* bad : {"://", "www.", "\\", "../", "```"})
        if (s.find(bad) != std::string_view::npos) return false;
    return true;
}
bool plainText(const std::string& s) { return plainPlan(s) && s.find_first_of("{}<>\n\r") == std::string::npos; }

bool isDrums(const std::string& role) { return lower(role) == "drums" || lower(role) == "percussion"; }
bool isTheme(const std::string& engine) { return upper(engine) == "THEME"; }

// ---- reading ----
class Reader {
public:
    Findings findings;

    void problem(const std::string& where, const std::string& found, const std::string& required) { findings.push_back({"spec.format", where, found, required}); }

    bool object(const Json& j, const std::string& where, const std::vector<std::string>& required, const std::vector<std::string>& optional = {}) {
        if (!j.isObject()) {
            problem(where, "no object", "a JSON object");
            return false;
        }
        const auto in = [](const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); };
        for (const auto& [key, value] : j.asObject())
            if (!in(required, key) && !in(optional, key)) problem(where + "." + key.substr(0, 40), "an unknown field", "only the fields of " + std::string(kSongSpecSchema));
        bool whole = true;
        for (const std::string& key : required)
            if (!j.contains(key)) {
                problem(where + "." + key, "missing", "this field");
                whole = false;
            }
        return whole;
    }
    std::string text(const Json& j, const std::string& where, std::size_t least, std::size_t most) {
        const std::string s = j.asString();
        if (!j.isString() || s.size() < least || s.size() > most)
            problem(where, j.isString() ? std::to_string(s.size()) + " characters" : "no text", "a text of " + std::to_string(least) + " to " + std::to_string(most) + " characters");
        else if (!plainText(s)) findings.push_back({"spec.text", where, "a link, path or code", "plain words"});
        return s;
    }
    int whole(const Json& j, const std::string& where, int least, int most) {
        const std::int64_t v = j.asInt();
        if (j.isInt() && v >= least && v <= most) return static_cast<int>(v);
        problem(where, j.isInt() ? std::to_string(v) : "no whole number", std::to_string(least) + " to " + std::to_string(most));
        return least;
    }
    double share(const Json& j, const std::string& where) {
        const double v = j.asDouble();
        if (!j.isNumber() || !(v >= 0.0 && v <= 1.0)) problem(where, j.isNumber() ? number(v) : "no number", "0 to 1");
        return v;
    }
    const JsonArray& list(const Json& j, const std::string& where, std::size_t least, std::size_t most) {
        static const JsonArray none;
        if (j.isArray() && j.size() >= least && j.size() <= most) return j.asArray();
        problem(where, j.isArray() ? std::to_string(j.size()) + " entries" : "no list", std::to_string(least) + " to " + std::to_string(most) + " entries");
        return none;
    }
};

std::string place(const char* list, std::size_t i, const char* field = "") { return std::string(list) + "[" + std::to_string(i) + "]" + field; }

void readForm(Reader& in, const Json& j, SongSpec& s) {
    const JsonArray& form = in.list(j, "form", 1, 32);
    for (std::size_t i = 0; i < form.size(); ++i) {
        const std::string at = place("form", i);
        if (!in.object(form[i], at, {"name", "type", "bars", "energy"}, {"texture_change"})) continue;
        SpecSection x;
        x.name = in.text(form[i]["name"], at + ".name", 1, 64);
        x.type = in.text(form[i]["type"], at + ".type", 1, 32);
        x.bars = in.whole(form[i]["bars"], at + ".bars", 1, 64);
        x.energy = in.share(form[i]["energy"], at + ".energy");
        if (form[i].contains("texture_change")) x.textureChange = in.text(form[i]["texture_change"], at + ".texture_change", 0, 100);
        if (std::any_of(s.form.begin(), s.form.end(), [&](const SpecSection& q) { return q.name == x.name; })) in.problem(at + ".name", "the name " + x.name + " twice", "a name of its own");
        s.form.push_back(std::move(x));
    }
}

void readParts(Reader& in, const Json& j, SongSpec& s) {
    const JsonArray& parts = in.list(j, "parts", 1, 16);
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const std::string at = place("parts", i);
        if (!in.object(parts[i], at, {"part", "role", "engine"}, {"register", "program"})) continue;
        SpecPart p;
        p.name = in.text(parts[i]["part"], at + ".part", 1, 64);
        p.role = in.text(parts[i]["role"], at + ".role", 1, 32);
        p.engine = in.text(parts[i]["engine"], at + ".engine", 1, 64);
        if (parts[i].contains("program")) p.program = in.whole(parts[i]["program"], at + ".program", 0, 127);
        if (parts[i].contains("register")) {
            const std::string r = in.text(parts[i]["register"], at + ".register", 1, 16);
            const std::size_t dots = r.find("..");
            p.low = r.substr(0, dots);
            p.high = dots == std::string::npos ? "" : r.substr(dots + 2);
            const auto low = mgl::pitchToMidi(p.low), high = mgl::pitchToMidi(p.high);
            if (!low.ok() || !high.ok() || low.value() >= high.value()) in.problem(at + ".register", r, "two pitches from low to high, for example C3..C5");
        } else if (!isDrums(p.role)) {
            in.problem(at + ".register", "missing", "a register for every part except drums and percussion");
        }
        if (std::any_of(s.parts.begin(), s.parts.end(), [&](const SpecPart& q) { return q.name == p.name; })) in.problem(at + ".part", "the name " + p.name + " twice", "a name of its own");
        s.parts.push_back(std::move(p));
    }
}

// ---- the harmony of a spec as the plan language reads it ----
using Loop = std::vector<std::vector<std::string>>;
void flatten(const std::vector<mgl::HarmonyBar>& bars, Loop& out) {
    for (const auto& b : bars) {
        if (!b.isGroup()) {
            out.push_back(b.chords);
            continue;
        }
        for (int i = 0; i < b.repeat && out.size() < 256; ++i) flatten(b.group, out);
    }
}
Loop loopOf(const mgl::HarmonyStmt& h) {
    Loop out;
    flatten(h.bars, out);
    return out;
}
struct SmallPlan {
    std::optional<mgl::Document> doc;
    std::string error;
};
SmallPlan smallPlan(const SongSpec& s, const std::string& loop) {
    const mgl::PlanCheck c = mgl::checkPlan("MGL 1\nKEY " + s.key + "\nMETER " + s.meter + "\nSECTION A 4 BARS\nHARMONY main { " + loop + " }\n");
    SmallPlan p;
    for (const auto& d : c.diagnostics)
        if (d.severity == mgl::Severity::Error && p.error.empty()) p.error = "[" + d.code + "] " + d.message;
    if (p.error.empty()) p.doc = c.document;
    return p;
}

const SpecHarmony* harmonyFor(const SongSpec& s, const std::string& type) {
    for (const auto& h : s.harmony)
        if (upper(h.sectionType) == upper(type)) return &h;
    return nullptr;
}

std::optional<gen::EngineLimits> limitsOf(const std::string& engine) {
    const auto& reg = gen::GeneratorRegistry::builtin();
    const auto info = reg.info(engine);
    if (!info.ok()) return std::nullopt;
    const gen::EngineLimits l = gen::measureEngineLimits(reg, info.value());
    if (l.minBars <= 0 || l.minSpan < 0) return std::nullopt;
    return l;
}

void checkSpecForm(const SongSpec& s, Findings& out) {
    int total = 0;
    std::optional<double> verse, chorus;  // the loudest verse and the quietest chorus
    std::set<std::string> types;
    for (std::size_t i = 0; i < s.form.size(); ++i) {
        const SpecSection& x = s.form[i];
        const std::string type = upper(x.type);
        const bool edge = type == "INTRO" || type == "OUTRO";
        total += x.bars;
        if (x.bars % 4 != 0 || x.bars > 16 || (x.bars < 8 && !(edge && x.bars == 4)))
            out.push_back({"spec.section_length", place("form", i, ".bars"), x.name + " has " + std::to_string(x.bars) + " bars", edge ? "4, 8, 12 or 16 bars" : "8, 12 or 16 bars"});
        if (type == "VERSE") verse = std::max(verse.value_or(0.0), x.energy);
        if (type == "CHORUS") chorus = std::min(chorus.value_or(1.0), x.energy);
        if (type != "INTRO" && x.textureChange.empty())
            out.push_back({"spec.contrast", place("form", i, ".texture_change"), x.name + " names no change", "say which part changes in this section"});
        if (types.insert(type).second && !harmonyFor(s, type)) out.push_back({"spec.harmony", "harmony", "no loop for the section type " + type, "one 4-bar loop for each section type"});
    }
    if (total < 32 || total > 160) out.push_back({"spec.length", "form", std::to_string(total) + " bars", "32 to 160 bars in all"});
    if (verse && chorus && *chorus <= *verse)
        out.push_back({"spec.energy", "form", "a chorus with energy " + number(*chorus) + " and a verse with " + number(*verse), "every chorus above every verse"});
    for (std::size_t i = 0; i < s.harmony.size(); ++i) {
        const SmallPlan p = smallPlan(s, s.harmony[i].loop);
        if (!p.doc) out.push_back({"spec.harmony", place("harmony", i, ".loop"), p.error, "chords that the plan language reads, in the key of the spec"});
        else if (const std::size_t bars = loopOf(p.doc->harmonies.front()).size(); bars != 4) out.push_back({"spec.loop", place("harmony", i, ".loop"), std::to_string(bars) + " bars", "4 bars"});
    }
}

void checkSpecPart(const SongSpec& s, std::size_t i, bool engineLimits, Findings& out) {
    const SpecPart& p = s.parts[i];
    const std::string atEngine = place("parts", i, ".engine"), atRegister = place("parts", i, ".register");
    const auto role = roleFromName(lower(p.role));
    if (!role.ok()) {
        out.push_back({"spec.engine", place("parts", i, ".role"), "the unknown role " + p.role, "a role of the plan language"});
        return;
    }
    const bool pitched = !isDrums(p.role) && !p.low.empty();
    int span = 0;
    if (pitched) {
        const int low = mgl::pitchToMidi(p.low).value(), high = mgl::pitchToMidi(p.high).value();
        span = high - low;
        const auto& range = p.program ? *theory::instrumentForTrack(role.value(), *p.program).profile : theory::defaultInstrumentFor(role.value());
        if (low < range.low || high > range.high)
            out.push_back({"spec.register", atRegister, p.low + ".." + p.high, "inside " + theory::midiPitchName(range.low) + ".." + theory::midiPitchName(range.high) + ", the range of " + p.role});
    }
    if (isTheme(p.engine)) return;
    const auto info = gen::GeneratorRegistry::builtin().info(p.engine);
    const auto& avoid = planAvoidEngines();
    if (!info.ok()) {
        out.push_back({"spec.engine", atEngine, "the unknown engine " + p.engine, "an engine of the catalogue"});
        return;
    }
    if (std::find(avoid.begin(), avoid.end(), p.engine) != avoid.end()) {
        out.push_back({"spec.engine", atEngine, p.engine + ", which is on the avoid list", "another engine for this role"});
        return;
    }
    const auto& roles = info.value().roles;
    if (std::find(roles.begin(), roles.end(), role.value()) == roles.end()) {
        out.push_back({"spec.engine", atEngine, p.engine + ", which is not made for " + p.role, "an engine for this role"});
        return;
    }
    const auto l = engineLimits ? limitsOf(p.engine) : std::nullopt;
    if (!l) return;
    if (pitched && span < l->minSpan)
        out.push_back({"spec.engine_limit", atRegister, p.low + ".." + p.high + " (" + std::to_string(span) + " semitones)", p.engine + " needs at least " + std::to_string(l->minSpan) + " semitones"});
    for (const SpecSection& x : s.form)
        if (x.bars < l->minBars) out.push_back({"spec.engine_limit", atEngine, x.name + " has " + std::to_string(x.bars) + " bars", p.engine + " needs at least " + std::to_string(l->minBars) + " bars"});
}

// ---- the plan rules, in their order ----
void checkFollow(const SongSpec& s, const mgl::Document& d, Findings& out) {
    const auto differs = [&](const std::string& where, const std::string& found, const std::string& required) {
        if (found != required) out.push_back({"plan.spec.follow", where, found, required});
    };
    const auto keyText = [](const std::optional<mgl::KeySpec>& k) { return k ? k->tonic + "_" + upper(k->mode) : std::string("no key"); };
    const auto meterText = [](const mgl::MeterStmt& m) { return std::to_string(m.numerator) + "/" + std::to_string(m.denominator); };
    const SmallPlan small = smallPlan(s, s.harmony.empty() ? "I" : s.harmony.front().loop);
    differs("COMPOSITION", d.title.value_or("no title"), s.title);
    differs("KEY", keyText(d.key), small.doc ? keyText(small.doc->key) : s.key);
    differs("TEMPO", d.tempos.size() == 1 ? number(d.tempos.front().bpm) : std::to_string(d.tempos.size()) + " tempos", std::to_string(s.tempo));
    differs("METER", d.meters.empty() ? "4/4" : d.meters.size() > 1 ? "more than one meter" : meterText(d.meters.front()), s.meter);
    differs("SECTIONS", std::to_string(d.sections.size()) + " sections", std::to_string(s.form.size()) + " sections");
    for (std::size_t i = 0; i < std::min(d.sections.size(), s.form.size()); ++i) {
        const mgl::SectionStmt& x = d.sections[i];
        const SpecSection& want = s.form[i];
        const std::string at = "SECTION " + std::to_string(i + 1);
        differs(at, x.name, want.name);
        differs(at + " TYPE", upper(x.type.value_or("no type")), upper(want.type));
        differs(at + " BARS", std::to_string(x.bars), std::to_string(want.bars));
        if (!x.energy || std::abs(*x.energy - want.energy) > 0.05 + 1e-9) differs(at + " ENERGY", x.energy ? number(*x.energy) : "no energy", number(want.energy));
    }
}

void checkHarmonies(const SongSpec& s, const mgl::Document& d, Findings& out) {
    std::map<std::string, std::string> used;  // section type -> harmony name
    for (const auto& x : d.sections) {
        const std::string type = upper(x.type.value_or("")), name = x.harmony.value_or("main");
        const auto [it, first] = used.emplace(type, name);
        if (!first) {
            if (it->second != name) out.push_back({"plan.spec.harmony", "SECTION " + x.name, "HARMONY " + name, "HARMONY " + it->second + ", as the other sections of type " + type});
            continue;
        }
        const auto h = std::find_if(d.harmonies.begin(), d.harmonies.end(), [&](const mgl::HarmonyStmt& y) { return y.name == name; });
        const SpecHarmony* want = harmonyFor(s, type);
        if (h == d.harmonies.end()) out.push_back({"plan.spec.harmony", "SECTION " + x.name, "no harmony", want ? "a HARMONY with " + want->loop : "a HARMONY"});
        else if (want) {
            const SmallPlan p = smallPlan(s, want->loop);
            if (p.doc && loopOf(*h) != loopOf(p.doc->harmonies.front())) out.push_back({"plan.spec.harmony", "HARMONY " + name, "other chords or another length", want->loop});
        }
    }
}

void checkParts(const SongSpec& s, const mgl::Document& d, Findings& out) {
    std::set<std::string> engines;
    for (const auto& p : s.parts) engines.insert(p.engine);
    for (const auto& p : s.parts)
        if (std::none_of(d.tracks.begin(), d.tracks.end(), [&](const mgl::TrackStmt& t) { return t.name == p.name; }))
            out.push_back({"plan.spec.part", "TRACK " + p.name, "missing", "every part of the spec"});
    for (const auto& t : d.tracks) {
        const std::string at = "TRACK " + t.name;
        const auto p = std::find_if(s.parts.begin(), s.parts.end(), [&](const SpecPart& x) { return x.name == t.name; });
        if (p == s.parts.end()) {
            out.push_back({"plan.spec.part", at, "a track that the spec does not have", "only the parts of the spec"});
            continue;
        }
        const auto differs = [&](const char* rule, const std::string& found, const std::string& required) {
            if (found != required) out.push_back({rule, at, found, required});
        };
        differs("plan.spec.part", "ROLE " + upper(t.role.value_or("missing")), "ROLE " + upper(p->role));
        if (!isDrums(p->role)) differs("plan.spec.part", "REGISTER " + t.registerLow.value_or("missing") + ".." + t.registerHigh.value_or("missing"), "REGISTER " + p->low + ".." + p->high);
        if (p->program) differs("plan.spec.part", t.program ? "PROGRAM " + std::to_string(*t.program) : "no PROGRAM", "PROGRAM " + std::to_string(*p->program));
        differs(lower(p->role) == "lead" ? "plan.spec.melody" : "plan.spec.part", t.engine ? "ENGINE " + *t.engine : t.theme ? "THEME" : "no engine and no theme",
                isTheme(p->engine) ? "THEME" : "ENGINE " + p->engine);
        for (const auto& o : t.overrides)
            if (o.engine && !engines.count(*o.engine)) out.push_back({"plan.spec.part", at + " in " + o.section, "ENGINE " + *o.engine, "only engines of the spec"});
    }
}

void checkContrast(const mgl::Document& d, Findings& out) {
    std::set<std::string> types;
    for (const auto& x : d.sections) types.insert(upper(x.type.value_or("")));
    if (types.size() > 1 && std::all_of(d.tracks.begin(), d.tracks.end(), [](const mgl::TrackStmt& t) { return t.overrides.empty(); }))
        out.push_back({"plan.spec.contrast", "TRACKS", "no track changes in any section", "IN <SECTION> { ENGINE ...; DENSITY ...; MUTE } for the texture changes of the spec"});
    for (const auto& x : d.sections) {
        if (upper(x.type.value_or("")) != "INTRO") continue;
        for (const auto& t : d.tracks) {
            if (!isDrums(t.role.value_or(""))) continue;
            const bool plays = t.sections.empty() || std::find(t.sections.begin(), t.sections.end(), x.name) != t.sections.end();
            const bool mute = std::any_of(t.overrides.begin(), t.overrides.end(), [&](const mgl::SectionOverride& o) { return o.section == x.name && o.mute; });
            if (plays && !mute) out.push_back({"plan.spec.contrast", "TRACK " + t.name, "plays in " + x.name, "IN " + x.name + " { MUTE }"});
        }
    }
}

// MG-3950: what the second version of the prompt still forbids, because it changes no note.
void checkFollowStatements(const mgl::Document& d, Findings& out) {
    for (const auto& t : d.tracks) {
        if (!t.follow) continue;
        const bool engine = t.engine || std::any_of(t.overrides.begin(), t.overrides.end(), [](const mgl::SectionOverride& o) { return o.engine.has_value(); });
        if (t.follow->kind == mgl::FollowKind::Track) out.push_back({"plan.spec.statement", "TRACK " + t.name, "FOLLOW TRACK", "FOLLOW HARMONY on a THEME track, or no FOLLOW"});
        else if (engine) out.push_back({"plan.spec.statement", "TRACK " + t.name, "FOLLOW on an ENGINE part", "no FOLLOW; an ENGINE plays the harmony of its section"});
    }
}

void checkStatements(const mgl::Document& d, Findings& out) {
    const auto used = [&](const std::string& where, const std::string& what) { out.push_back({"plan.spec.statement", where, what, "none of FOLLOW, VARIATION, DEVELOPMENT and ENERGY ... TO"}); };
    for (const auto& x : d.sections)
        if (x.energyTo) used("SECTION " + x.name, "ENERGY ... TO");
    for (const auto& t : d.themes)
        if (t.development) used("THEME " + t.name, "DEVELOPMENT");
    for (const auto& t : d.tracks) {
        if (t.follow) used("TRACK " + t.name, "FOLLOW");
        if (t.variation || std::any_of(t.overrides.begin(), t.overrides.end(), [](const mgl::SectionOverride& o) { return o.variation.has_value(); })) used("TRACK " + t.name, "VARIATION");
    }
}

std::string render(const char* id, const std::map<std::string, std::string>& values, int version = 1) {
    const auto r = renderPromptById(id, version, values);
    return r.ok() ? r.value() : std::string();
}

}  // namespace

SongSpecReading readSongSpec(std::string_view json) {
    SongSpecReading out;
    Json::Limits limits;
    limits.maxBytes = 64u * 1024u;
    limits.maxDepth = 8;
    limits.maxElements = 4096;
    const auto parsed = Json::parse(json, limits);
    if (!parsed.ok()) {
        out.findings.push_back({"spec.format", "", parsed.error().message, "one JSON object"});
        return out;
    }
    const Json& j = parsed.value();
    Reader in;
    SongSpec s;
    s.source = j;
    if (in.object(j, "spec", {"schema", "title", "preset", "mood", "tempo", "key", "meter", "form", "harmony", "hook_words", "parts"})) {
        if (j["schema"].asString() != kSongSpecSchema) in.problem("schema", "another schema", kSongSpecSchema);
        s.title = in.text(j["title"], "title", 1, 64);
        s.preset = in.text(j["preset"], "preset", 1, 64);
        for (const Json& m : in.list(j["mood"], "mood", 1, 4)) s.mood.push_back(in.text(m, "mood", 1, 40));
        s.tempo = in.whole(j["tempo"], "tempo", 40, 240);
        s.key = in.text(j["key"], "key", 1, 32);
        s.meter = in.text(j["meter"], "meter", 1, 8);
        if (s.meter != "4/4" && s.meter != "3/4" && s.meter != "6/8") in.problem("meter", s.meter, "4/4, 3/4 or 6/8");
        s.hookWords = in.text(j["hook_words"], "hook_words", 0, 200);
        readForm(in, j["form"], s);
        const JsonArray& harmony = in.list(j["harmony"], "harmony", 1, 16);
        for (std::size_t i = 0; i < harmony.size(); ++i) {
            const std::string at = place("harmony", i);
            if (!in.object(harmony[i], at, {"section_type", "loop", "bars"})) continue;
            SpecHarmony h;
            h.sectionType = in.text(harmony[i]["section_type"], at + ".section_type", 1, 32);
            h.loop = in.text(harmony[i]["loop"], at + ".loop", 1, 200);
            h.bars = in.whole(harmony[i]["bars"], at + ".bars", 4, 4);
            s.harmony.push_back(std::move(h));
        }
        readParts(in, j["parts"], s);
    }
    out.findings = std::move(in.findings);
    if (out.findings.empty()) out.spec = std::move(s);
    return out;
}

std::vector<SpecFinding> checkSongSpec(const SongSpec& spec, bool engineLimits) {
    Findings out;
    checkSpecForm(spec, out);
    for (std::size_t i = 0; i < spec.parts.size(); ++i) checkSpecPart(spec, i, engineLimits, out);
    return out;
}

std::string specEngineLimits(const SongSpec& spec) {
    std::string out;
    std::set<std::string> named;
    for (const SpecPart& p : spec.parts) {
        if (isTheme(p.engine) || !named.insert(p.engine).second) continue;
        const auto l = limitsOf(p.engine);
        out += (out.empty() ? "- " : "\n- ") + p.engine + ": ";
        if (l) out += "at least " + std::to_string(l->minBars) + (l->minBars == 1 ? " bar" : " bars") + ", register at least " + std::to_string(l->minSpan) + " semitones";
        else out += "not measured";
    }
    return out.empty() ? "- no engine" : out;
}

const std::vector<std::string>& planSpecRules() {
    static const std::vector<std::string> rules = {"plan.spec.follow",   "plan.spec.harmony",   "plan.spec.part", "plan.spec.melody",
                                                   "plan.spec.contrast", "plan.spec.statement", "plan.spec.text"};
    return rules;
}

std::vector<SpecFinding> checkPlanAgainstSpec(const SongSpec& s, std::string_view plan, int promptVersion) {
    Findings out;
    const mgl::PlanCheck c = mgl::checkPlan(plan);
    for (const auto& d : c.diagnostics)
        if (d.severity == mgl::Severity::Error) out.push_back({"plan.spec.invalid", d.path, "[" + d.code + "] " + d.message, d.hint});
    if (c.document) {
        const mgl::Document& d = *c.document;
        checkFollow(s, d, out);
        checkHarmonies(s, d, out);
        checkParts(s, d, out);
        for (const auto& f : mgl::lintPlan(d).findings)
            if (f.rule == "lint.theme.loop_length") out.push_back({"plan.spec.melody", "THEME " + f.theme, f.message, "a theme as long as its harmony loop, or a whole multiple"});
        checkContrast(d, out);
        if (promptVersion == 1) checkStatements(d, out);
        else checkFollowStatements(d, out);
    }
    if (!plainPlan(plan)) out.push_back({"plan.spec.text", "", "a link, path or code", "plan statements only"});
    return out;
}

PromptTexts songSpecPrompt(std::string_view brief) {
    std::string avoid;
    for (const auto& e : planAvoidEngines()) avoid += (avoid.empty() ? "" : ", ") + e;
    return {render("song.spec.system", {}), render("song.spec.user", {{"BRIEF", std::string(brief)}, {"ROLE_RANGES", planRoleRangesText()}, {"AVOID", avoid}})};
}

PromptTexts planFromSpecPrompt(const SongSpec& spec, int promptVersion) {
    return {render("plan.from_spec.system", {{"MODEL_REFERENCE", mgl::modelReferenceLintClean()}}, promptVersion),
            render("plan.from_spec.user", {{"SPEC_JSON", spec.source.dump(2)}, {"ENGINE_LIMITS", specEngineLimits(spec)}})};
}

std::string specRepairPrompt(const std::vector<SpecFinding>& findings, bool toPlan) {
    std::string lines;
    for (const auto& f : findings) lines += (lines.empty() ? "" : "\n") + formatSpecFinding(f);
    return render(toPlan ? "plan.from_spec.repair" : "song.spec.repair", {{"FAILED_CHECKS", lines}});
}

std::string formatSpecFinding(const SpecFinding& f) { return f.rule + " | " + (f.where.empty() ? "-" : f.where) + " | " + f.found + " | " + f.required; }

Json specFindingsJson(const std::vector<SpecFinding>& findings) {
    Json out = Json::array();
    for (const auto& f : findings) {
        Json j = Json::object();
        j["rule"] = f.rule;
        j["where"] = f.where;
        j["found"] = f.found;
        j["required"] = f.required;
        out.push(j);
    }
    return out;
}

}  // namespace mg::orch
