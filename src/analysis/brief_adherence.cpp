// Brief adherence (research mismatch item 11a): product route to MG-084 promptAdherence and MG-271
// evaluateStructureAdherence. See brief_adherence.h. Read-only, deterministic, offline, Qt-free.
#include "midigenesis/analysis/brief_adherence.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <optional>
#include <string>
#include <utility>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

using R = Result<AdherenceBrief>;

Error bad(const std::string& code, const std::string& message) { return Error{"adherence.brief." + code, message}; }

std::string lower(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

// "D minor", "D:minor", "D_MINOR", "d" (major).
Result<KeySignature> keyFromText(const std::string& text, const std::string& field) {
    std::string t = text;
    std::size_t cut = t.find_first_of(" :_");
    std::string tonic = t.substr(0, cut);
    std::string scale = cut == std::string::npos ? std::string("major") : lower(t.substr(cut + 1));
    while (!scale.empty() && (scale.front() == ' ' || scale.front() == ':' || scale.front() == '_')) scale.erase(scale.begin());
    if (!tonic.empty()) tonic[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(tonic[0])));
    auto pc = theory::pitchClassFromName(tonic);
    if (!pc.ok() || scale.empty()) return bad("value", field + " '" + text + "' is not a key such as \"D minor\"");
    return KeySignature{pc.value(), scale};
}

Result<std::pair<int, int>> meterFromText(const std::string& text, const std::string& field) {
    const auto slash = text.find('/');
    auto digits = [](const std::string& s) { return !s.empty() && s.size() <= 2 && s.find_first_not_of("0123456789") == std::string::npos; };
    if (slash == std::string::npos || !digits(text.substr(0, slash)) || !digits(text.substr(slash + 1)))
        return bad("value", field + " '" + text + "' is not a meter such as \"3/4\"");
    const int n = std::stoi(text.substr(0, slash)), d = std::stoi(text.substr(slash + 1));
    if (n < 1 || n > 32 || (d != 1 && d != 2 && d != 4 && d != 8 && d != 16 && d != 32))
        return bad("value", field + " '" + text + "' is not a supported meter");
    return std::pair<int, int>{n, d};
}

Result<std::vector<TrackRole>> rolesFrom(const Json& j, const std::string& field) {
    if (!j.isArray()) return bad("type", field + " must be an array of role names");
    std::vector<TrackRole> out;
    for (const auto& r : j.asArray()) {
        if (!r.isString()) return bad("type", field + " must be an array of role names");
        auto role = roleFromName(r.asString());
        if (!role.ok()) return bad("value", field + ": unknown role '" + r.asString() + "'");
        out.push_back(role.value());
    }
    return out;
}

Result<double> numberFrom(const Json& j, const std::string& field) {
    if (!j.isNumber() || !std::isfinite(j.asDouble())) return bad("type", field + " must be a number");
    return j.asDouble();
}

Result<std::string> stringFrom(const Json& j, const std::string& field, std::size_t maxBytes = 256) {
    if (!j.isString()) return bad("type", field + " must be a string");
    if (j.asString().empty() || j.asString().size() > maxBytes) return bad("value", field + " must hold 1.." + std::to_string(maxBytes) + " bytes");
    return j.asString();
}

Result<SectionRequest> sectionFrom(const Json& j, std::size_t index) {
    const std::string at = "sections[" + std::to_string(index) + "]";
    if (!j.isObject()) return bad("type", at + " must be an object");
    static const std::set<std::string, std::less<>> known = {"label", "bars", "energy", "required_roles", "excluded_roles", "motif_return", "key", "silent"};
    for (const auto& [k, v] : j.asObject())
        if (!known.count(k)) return bad("field", at + ": unknown field '" + k + "'");
    SectionRequest s;
    if (j.contains("label")) {
        auto l = stringFrom(j["label"], at + ".label", 64);
        if (!l.ok()) return l.error();
        s.label = l.value();
    }
    if (j.contains("bars")) {
        if (!j["bars"].isInt()) return bad("type", at + ".bars must be an integer");
        s.bars = static_cast<int>(j["bars"].asInt());
    }
    if (j.contains("energy")) {
        auto e = numberFrom(j["energy"], at + ".energy");
        if (!e.ok()) return e.error();
        s.energy = e.value();
    }
    for (const char* f : {"required_roles", "excluded_roles"}) {
        if (!j.contains(f)) continue;
        auto roles = rolesFrom(j[f], at + "." + f);
        if (!roles.ok()) return roles.error();
        (std::string(f) == "required_roles" ? s.requiredRoles : s.excludedRoles) = roles.value();
    }
    if (j.contains("motif_return")) {
        auto m = stringFrom(j["motif_return"], at + ".motif_return", 64);
        if (!m.ok()) return m.error();
        s.motifReturn = m.value();
    }
    if (j.contains("key")) {
        auto ks = stringFrom(j["key"], at + ".key", 32);
        if (!ks.ok()) return ks.error();
        auto k = keyFromText(ks.value(), at + ".key");
        if (!k.ok()) return k.error();
        s.key = k.value();
    }
    if (j.contains("silent")) {  // MG-1054
        if (!j["silent"].isBool()) return bad("type", at + ".silent must be a boolean");
        s.silent = j["silent"].asBool();
    }
    return s;
}

// MG-1054 role_ranges: [{role, low, high}], every key required, MIDI 0..127, low <= high.
Result<std::vector<RoleRange>> roleRangesFrom(const Json& j) {
    if (!j.isArray()) return bad("type", "role_ranges must be an array of {role, low, high} objects");
    std::vector<RoleRange> out;
    for (std::size_t i = 0; i < j.asArray().size(); ++i) {
        const Json& e = j.asArray()[i];
        const std::string at = "role_ranges[" + std::to_string(i) + "]";
        if (!e.isObject()) return bad("type", at + " must be an object {role, low, high}");
        for (const auto& [k, v] : e.asObject())
            if (k != "role" && k != "low" && k != "high") return bad("value", at + ": unknown key '" + k + "'");
        if (!e.contains("role") || !e.contains("low") || !e.contains("high")) return bad("value", at + " needs role, low and high");
        if (!e["role"].isString()) return bad("type", at + ".role must be a role name");
        auto role = roleFromName(e["role"].asString());
        if (!role.ok()) return bad("value", at + ": unknown role '" + e["role"].asString() + "'");
        if (!e["low"].isInt() || !e["high"].isInt()) return bad("type", at + ".low and .high must be integers");
        const std::int64_t lo = e["low"].asInt(), hi = e["high"].asInt();
        if (lo < 0 || lo > 127 || hi < 0 || hi > 127) return bad("value", at + ": low and high must lie in 0..127");
        if (lo > hi) return bad("value", at + ": low must not exceed high");
        out.push_back(RoleRange{role.value(), static_cast<int>(lo), static_cast<int>(hi)});
    }
    return out;
}

Json regionJson(const AdherenceRegion& r) {
    JsonArray ids;
    for (auto id : r.noteIds) ids.emplace_back(static_cast<std::int64_t>(id));
    return Json(JsonObject{{"section_index", Json(r.sectionIndex)}, {"section", Json(r.section)}, {"start_bar", Json(r.startBar)},
                           {"end_bar", Json(r.endBar)}, {"start_tick", Json(static_cast<std::int64_t>(r.startTick))},
                           {"end_tick", Json(static_cast<std::int64_t>(r.endTick))}, {"track", Json(r.track)}, {"note_ids", Json(std::move(ids))}});
}

}  // namespace

Result<AdherenceBrief> adherenceBriefFromJson(const Json& j) {
    if (!j.isObject()) return bad("type", "the brief must be a JSON object");
    static const std::set<std::string, std::less<>> known = {"schema", "prompt", "tempo", "key", "meter", "duration_seconds", "genre", "instruments", "plan",
                                                             "sections", "required_roles", "excluded_roles", "excluded_pitch_classes", "energy_tolerance",
                                                             "role_ranges", "chromaticism"};
    for (const auto& [k, v] : j.asObject())
        if (!known.count(k)) return bad("field", "unknown brief field '" + k + "'");
    if (j.contains("schema") && j["schema"].asString() != kBriefSchema)
        return bad("schema", std::string("the brief schema must be ") + kBriefSchema);
    AdherenceBrief b;
    b.source = "json";
    ai::ConstraintSet q;
    bool anyPrompt = false;
    if (j.contains("prompt")) {
        auto p = stringFrom(j["prompt"], "prompt", kMaxBriefPromptBytes);
        if (!p.ok()) return p.error();
        q = ai::compilePrompt(p.value());  // deterministic and offline
        anyPrompt = true;
    }
    StructureRequest sr;
    bool anyStructure = false;
    if (j.contains("plan")) {
        auto plan = ai::planFromJson(j["plan"]);
        if (!plan.ok()) return bad("plan", "the plan does not validate: [" + plan.error().code + "] " + plan.error().message);
        const auto& p = plan.value();
        q.tempo = p.tempo;
        q.key = p.key;
        q.meter = std::pair<int, int>{p.meterNumerator, p.meterDenominator};
        if (!p.genre.empty()) q.genre = p.genre;
        anyPrompt = true;
        sr = structureRequestFromPlan(p);
        anyStructure = true;
    }
    if (j.contains("tempo")) {
        auto t = numberFrom(j["tempo"], "tempo");
        if (!t.ok()) return t.error();
        if (t.value() < 20 || t.value() > 400) return bad("value", "tempo must lie in 20..400 BPM");
        q.tempo = t.value();
        anyPrompt = true;
    }
    if (j.contains("key")) {
        auto ks = stringFrom(j["key"], "key", 32);
        if (!ks.ok()) return ks.error();
        auto k = keyFromText(ks.value(), "key");
        if (!k.ok()) return k.error();
        q.key = k.value();
        anyPrompt = true;
    }
    if (j.contains("meter")) {
        auto ms = stringFrom(j["meter"], "meter", 8);
        if (!ms.ok()) return ms.error();
        auto m = meterFromText(ms.value(), "meter");
        if (!m.ok()) return m.error();
        q.meter = m.value();
        anyPrompt = true;
    }
    if (j.contains("duration_seconds")) {
        auto d = numberFrom(j["duration_seconds"], "duration_seconds");
        if (!d.ok()) return d.error();
        if (d.value() <= 0 || d.value() > 7200) return bad("value", "duration_seconds must lie in (0, 7200]");
        q.durationSeconds = d.value();
        anyPrompt = true;
    }
    if (j.contains("genre")) {
        auto g = stringFrom(j["genre"], "genre", 64);
        if (!g.ok()) return g.error();
        q.genre = g.value();
        anyPrompt = true;
    }
    if (j.contains("instruments")) {
        auto roles = rolesFrom(j["instruments"], "instruments");
        if (!roles.ok()) return roles.error();
        q.instruments = roles.value();
        anyPrompt = true;
    }
    if (j.contains("sections")) {
        if (!j["sections"].isArray()) return bad("type", "sections must be an array");
        sr.sections.clear();
        for (std::size_t i = 0; i < j["sections"].asArray().size(); ++i) {
            auto s = sectionFrom(j["sections"].asArray()[i], i);
            if (!s.ok()) return s.error();
            sr.sections.push_back(s.value());
        }
        anyStructure = true;
    }
    for (const char* f : {"required_roles", "excluded_roles"}) {
        if (!j.contains(f)) continue;
        auto roles = rolesFrom(j[f], f);
        if (!roles.ok()) return roles.error();
        (std::string(f) == "required_roles" ? sr.requiredRoles : sr.excludedRoles) = roles.value();
        anyStructure = true;
    }
    if (j.contains("excluded_pitch_classes")) {
        if (!j["excluded_pitch_classes"].isArray()) return bad("type", "excluded_pitch_classes must be an array of integers");
        sr.excludedPitchClasses.clear();
        for (const auto& v : j["excluded_pitch_classes"].asArray()) {
            if (!v.isInt()) return bad("type", "excluded_pitch_classes must be an array of integers");
            sr.excludedPitchClasses.push_back(static_cast<int>(v.asInt()));
        }
        anyStructure = true;
    }
    if (j.contains("energy_tolerance")) {
        auto t = numberFrom(j["energy_tolerance"], "energy_tolerance");
        if (!t.ok()) return t.error();
        sr.energyTolerance = t.value();
        anyStructure = true;
    }
    if (j.contains("role_ranges")) {  // MG-1054
        auto rr = roleRangesFrom(j["role_ranges"]);
        if (!rr.ok()) return rr.error();
        b.roleRanges = rr.value();
    }
    if (j.contains("chromaticism")) {  // MG-1054
        if (!j["chromaticism"].isString()) return bad("type", "chromaticism must be a string");
        const std::string ch = j["chromaticism"].asString();
        if (ch != "none" && ch != "passing" && ch != "free") return bad("value", "chromaticism must be none, passing or free");
        b.chromaticism = ch;
    }
    if (anyPrompt) b.prompt = q;
    if (anyStructure) b.structure = sr;
    if (b.empty()) return bad("empty", "the brief states nothing to check");
    return b;
}

Result<AdherenceBrief> adherenceBriefFromMgl(std::string_view text) {
    if (text.size() > kMaxBriefMglBytes) return bad("mgl", "the MGL brief is larger than 256 KiB");
    const mgl::PlanLoad load = mgl::loadPlanSource(text);
    if (!load.document) {
        std::string first = "the MGL brief does not load";
        for (const auto& d : load.diagnostics)
            if (d.severity == mgl::Severity::Error) {
                first += ": " + mgl::formatDiagnostic(d);
                break;
            }
        return bad("mgl", first);
    }
    const mgl::Document& doc = *load.document;
    AdherenceBrief b;
    b.source = "mgl";
    ai::ConstraintSet q;
    bool anyPrompt = false;
    if (doc.key) {
        auto k = keyFromText(doc.key->tonic + " " + doc.key->mode, "KEY");
        if (k.ok()) {
            q.key = k.value();
            anyPrompt = true;
        }
    }
    if (!doc.tempos.empty()) {
        q.tempo = doc.tempos.front().bpm;
        anyPrompt = true;
    }
    if (!doc.meters.empty()) {
        q.meter = std::pair<int, int>{doc.meters.front().numerator, doc.meters.front().denominator};
        anyPrompt = true;
    }
    StructureRequest sr;
    for (const auto& s : doc.sections) {
        SectionRequest r;
        r.label = s.name;
        r.bars = s.bars;
        if (s.energy) r.energy = *s.energy;
        sr.sections.push_back(std::move(r));
    }
    for (const auto& t : doc.tracks) {
        if (!t.role) continue;
        auto role = roleFromName(lower(*t.role));
        if (role.ok() && std::find(sr.requiredRoles.begin(), sr.requiredRoles.end(), role.value()) == sr.requiredRoles.end())
            sr.requiredRoles.push_back(role.value());
    }
    if (anyPrompt) b.prompt = q;
    if (!sr.sections.empty() || !sr.requiredRoles.empty()) b.structure = sr;
    if (b.empty()) return bad("empty", "the MGL brief states no key, tempo, meter, section or role to check");
    return b;
}

Result<AdherenceBrief> adherenceBriefFromText(std::string_view text) {
    std::size_t i = 0;
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF && static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF)
        i = 3;
    while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) ++i;
    if (i < text.size() && text[i] == '{') {
        auto j = Json::parse(text.substr(i), Json::Limits{kMaxBriefMglBytes, 64, 100000});
        if (!j.ok()) return bad("type", "the brief is not valid JSON: " + j.error().message);
        if (j.value().contains("mgl_version")) return adherenceBriefFromMgl(text);  // an MGL JSON document
        return adherenceBriefFromJson(j.value());
    }
    return adherenceBriefFromMgl(text);
}

Result<Json> briefAdherenceJson(const AdherenceBrief& brief, const Composition& c) {
    if (brief.empty()) return Error{"adherence.brief.empty", "the brief states nothing to check"};
    Json out = Json::object();
    out["schema"] = Json(kAdherenceSchema);
    out["source"] = Json(brief.source);
    if (brief.prompt) {
        const auto rep = promptAdherence(*brief.prompt, c);
        JsonArray items;
        for (const auto& i : rep.items)
            items.emplace_back(JsonObject{{"constraint", Json(i.constraint)}, {"requested", Json(i.requested)}, {"actual", Json(i.actual)},
                                          {"hard", Json(i.hard)}, {"satisfied", Json(i.satisfied)}});
        out["prompt"] = Json(JsonObject{{"score", Json(rep.score)}, {"hard_violations", Json(rep.hardViolations)}, {"items", Json(std::move(items))}});
    }
    if (brief.structure) {
        auto rep = evaluateStructureAdherence(*brief.structure, c);
        if (!rep.ok()) return rep.error();
        JsonArray items;
        for (const auto& i : rep.value().items)
            items.emplace_back(JsonObject{{"constraint", Json(i.constraint)}, {"hard", Json(i.hard)}, {"satisfied", Json(i.satisfied)},
                                          {"requested", Json(i.requested)}, {"actual", Json(i.actual)}, {"region", regionJson(i.region)}});
        out["structure"] = Json(JsonObject{{"score", Json(rep.value().score)}, {"hard_violations", Json(rep.value().hardViolations)},
                                           {"soft_violations", Json(rep.value().softViolations)}, {"items", Json(std::move(items))}});
    }
    out["note"] = Json(
        "Adherence compares the brief with the composition item by item (hard items weigh 2, soft items 1); the key item compares "
        "the requested key with the declared key and shows the notes-only estimate. Not a judgement of musical quality.");
    return out;
}

// ---------------- MG-668 (R6-007) adherence instrument ----------------
namespace {

std::string keyText(const KeySignature& k) { return theory::spellPitchClass(k.tonic, theory::keyPrefersFlats(k.tonic, k.scale)) + " " + k.scale; }

std::string modeFamily(const std::string& s) {
    if (s == "minor" || s == "aeolian" || s == "harmonic_minor" || s == "melodic_minor") return "minor";
    if (s == "major" || s == "ionian") return "major";
    return s;
}

// Signed shortest tonic distance in semitones, -5..6.
int tonicDistance(int requested, int actual) {
    int d = ((actual - requested) % 12 + 12) % 12;
    return d > 6 ? d - 12 : d;
}

double round6(double v) { return std::round(v * 1e6) / 1e6; }

std::string numText(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.6g", v);
    return buf;
}

std::string meterText(const std::pair<int, int>& m) { return std::to_string(m.first) + "/" + std::to_string(m.second); }
double quartersPerBar(const std::pair<int, int>& m) { return 4.0 * m.first / m.second; }

std::string foldLabel(std::string s) {
    for (auto& ch : s) ch = ch == '_' ? ' ' : static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

// One field verdict. pass/margin null when not given or not estimable.
Json fieldJson(bool given, const std::string& requested, const std::string& actual, std::optional<bool> pass, std::optional<double> margin,
               const char* unit, const char* tolerance) {
    Json f = Json::object();
    f["given"] = Json(given);
    f["requested"] = given ? Json(requested) : Json();
    f["actual"] = Json(actual);
    f["pass"] = pass ? Json(*pass) : Json();
    f["margin"] = margin ? Json(round6(*margin)) : Json();
    f["unit"] = Json(unit);
    f["tolerance"] = Json(tolerance);
    return f;
}

Json notGiven(const std::string& actual, const char* unit, const char* tolerance) {
    return fieldJson(false, "", actual, std::nullopt, std::nullopt, unit, tolerance);
}

// Bars of a composition: the bar of its end, rounded up inside a bar.
int compositionBars(const Composition& c) {
    const Tick end = c.endTick();
    if (end <= 0) return 0;
    const auto pos = c.timeMap.tickToBar(end);
    return pos.bar + (pos.tickInBar > 0 ? 1 : 0);
}

std::vector<int> scaleSet(const KeySignature& k) {
    auto s = theory::findScale(k.scale);
    if (!s.ok()) return {};
    auto pcs = theory::scalePitchClasses(k.tonic, s.value());
    std::sort(pcs.begin(), pcs.end());
    return pcs;
}

std::vector<int> pcSet(std::vector<int> v) {
    for (auto& x : v) x = ((x % 12) + 12) % 12;
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}

std::string chordText(const ChordEvent& ch) {
    std::string s = ch.symbol.empty() ? theory::spellPitchClass(ch.root, false) : ch.symbol;
    s += " [";
    for (std::size_t i = 0; i < ch.pitchClasses.size(); ++i) s += (i ? " " : "") + std::to_string(ch.pitchClasses[i]);
    return s + "]";
}

// The last chord (by start, stable) sounding at tick t.
const ChordEvent* chordAt(const std::vector<ChordEvent>& chords, Tick t) {
    const ChordEvent* best = nullptr;
    for (const auto& ch : chords)
        if (ch.start <= t && t < ch.start + std::max<Tick>(ch.duration, 1) && (!best || ch.start >= best->start)) best = &ch;
    return best;
}

Json sectionDetail(std::size_t index, const SectionTarget* req, const Section* act, bool pass) {
    Json d = Json::object();
    d["index"] = Json(static_cast<std::int64_t>(index));
    d["requested_label"] = req ? Json(req->label) : Json();
    d["requested_bars"] = req ? Json(req->bars) : Json();
    d["actual_label"] = act ? Json(act->label) : Json();
    d["actual_bars"] = act ? Json(act->bars) : Json();
    d["label_match"] = (req && act) ? Json(foldLabel(req->label) == foldLabel(act->label)) : Json(false);
    d["pass"] = Json(pass);
    return d;
}

// Plan vs brief: declared values on both sides.
Json planVsBrief(const AdherenceTargets& b, const InstrumentPlan& plan) {
    const AdherenceTargets& p = plan.targets;
    Json out = Json::object();
    auto stated = [&](const char* field, Json& f) {
        for (const auto& [k, v] : b.statedInText)
            if (k == field) f["stated_in_text"] = Json(v);
    };
    const std::string pTempo = p.tempo ? numText(*p.tempo) : "none";
    if (b.tempo && p.tempo) {
        const double m = *p.tempo - *b.tempo;
        out["tempo"] = fieldJson(true, numText(*b.tempo), pTempo, std::abs(m) <= 0.5, m, "bpm", "abs(margin) <= 0.5 BPM");
    } else if (b.tempo) {
        out["tempo"] = fieldJson(true, numText(*b.tempo), pTempo, false, std::nullopt, "bpm", "abs(margin) <= 0.5 BPM");
    } else {
        out["tempo"] = notGiven(pTempo, "bpm", "abs(margin) <= 0.5 BPM");
    }
    stated("tempo", out["tempo"]);
    const std::string pMetre = p.metre ? meterText(*p.metre) : "none";
    if (b.metre) {
        std::optional<double> m;
        if (p.metre) m = quartersPerBar(*p.metre) - quartersPerBar(*b.metre);
        out["metre"] = fieldJson(true, meterText(*b.metre), pMetre, p.metre && *p.metre == *b.metre, m, "quarters_per_bar", "exact");
    } else {
        out["metre"] = notGiven(pMetre, "quarters_per_bar", "exact");
    }
    stated("metre", out["metre"]);
    const std::string pKey = p.key ? keyText(*p.key) : "none";
    if (b.key) {
        std::optional<double> m;
        bool ok = false;
        if (p.key) {
            m = tonicDistance(b.key->tonic, p.key->tonic);
            ok = p.key->tonic == b.key->tonic && modeFamily(p.key->scale) == modeFamily(b.key->scale);
        }
        out["key"] = fieldJson(true, keyText(*b.key), pKey, ok, m, "semitones", "declared tonic and mode family equal");
    } else {
        out["key"] = notGiven(pKey, "semitones", "declared tonic and mode family equal");
    }
    stated("key", out["key"]);
    const int planBars = p.lengthBars.value_or(compositionBars(plan.realised));
    if (b.lengthBars) {
        const double m = planBars - *b.lengthBars;
        out["length"] = fieldJson(true, std::to_string(*b.lengthBars), std::to_string(planBars), std::abs(m) <= 1.0, m, "bars", "abs(margin) <= 1 bar");
    } else if (b.lengthSeconds) {
        const Composition& r = plan.realised;
        const double secs = r.timeMap.tickToSeconds(r.timeMap.barToTick(planBars));
        const double barSecs = r.timeMap.tickToSeconds(r.timeMap.ticksPerBar(0));
        const double m = secs - *b.lengthSeconds;
        out["length"] = fieldJson(true, numText(*b.lengthSeconds), numText(round6(secs)), std::abs(m) <= barSecs + 1e-6, m, "seconds",
                                  "abs(margin) <= one bar");
    } else {
        out["length"] = notGiven(std::to_string(planBars), "bars", "abs(margin) <= 1 bar");
    }
    stated("length", out["length"]);
    const std::size_t pCount = p.sections ? p.sections->size() : 0;
    if (b.sections) {
        const auto& req = *b.sections;
        JsonArray detail;
        bool all = pCount == req.size();
        for (std::size_t i = 0; i < std::max(req.size(), pCount); ++i) {
            const SectionTarget* r = i < req.size() ? &req[i] : nullptr;
            Section a;
            const Section* ap = nullptr;
            if (i < pCount) {
                a.label = (*p.sections)[i].label;
                a.bars = (*p.sections)[i].bars;
                ap = &a;
            }
            const bool ok = r && ap && r->bars == ap->bars;
            all = all && ok;
            detail.push_back(sectionDetail(i, r, ap, ok));
        }
        Json f = fieldJson(true, std::to_string(req.size()), std::to_string(pCount), all, static_cast<double>(pCount) - static_cast<double>(req.size()),
                           "sections", "count and bars per section equal");
        f["detail"] = Json(std::move(detail));
        out["sections"] = std::move(f);
    } else {
        out["sections"] = notGiven(std::to_string(pCount), "sections", "count and bars per section equal");
    }
    stated("sections", out["sections"]);
    return out;
}

const AdherenceItem* promptItem(const AdherenceReport& r, const char* name) {
    for (const auto& i : r.items)
        if (i.constraint == name) return &i;
    return nullptr;
}

}  // namespace

Result<AdherenceTargets> adherenceTargetsFromJson(const Json& j) {
    if (!j.isObject()) return bad("type", "the brief must be a JSON object");
    if (!j.contains("schema") || !j["schema"].isString() || j["schema"].asString() != kBriefTargetsSchema) {
        auto b = adherenceBriefFromJson(j);
        if (!b.ok()) return b.error();
        return adherenceTargetsFromBrief(b.value());
    }
    static const std::set<std::string, std::less<>> known = {"schema", "brief_id", "tempo_bpm", "metre", "key", "length_bars", "sections", "hints"};
    for (const auto& [k, v] : j.asObject())
        if (!known.count(k)) return bad("field", "unknown brief-targets field '" + k + "'");
    AdherenceTargets t;
    t.source = "brief_targets";
    auto target = [&](const char* name, const char* field) -> Result<const Json*> {
        if (!j.contains(name)) return static_cast<const Json*>(nullptr);
        const Json& o = j[name];
        if (!o.isObject() || !o.contains("value")) return bad("type", std::string(name) + " must be an object with value and stated_in_text");
        for (const auto& [k, v] : o.asObject())
            if (k != "value" && k != "stated_in_text") return bad("field", std::string(name) + ": unknown field '" + k + "'");
        if (o.contains("stated_in_text")) {
            if (!o["stated_in_text"].isBool()) return bad("type", std::string(name) + ".stated_in_text must be a boolean");
            t.statedInText.emplace_back(field, o["stated_in_text"].asBool());
        }
        return &o["value"];
    };
    auto tempo = target("tempo_bpm", "tempo");
    if (!tempo.ok()) return tempo.error();
    if (const Json* v = tempo.value()) {
        auto n = numberFrom(*v, "tempo_bpm.value");
        if (!n.ok()) return n.error();
        if (n.value() < 20 || n.value() > 400) return bad("value", "tempo_bpm.value must lie in 20..400 BPM");
        t.tempo = n.value();
    }
    auto metre = target("metre", "metre");
    if (!metre.ok()) return metre.error();
    if (const Json* v = metre.value()) {
        auto s = stringFrom(*v, "metre.value", 8);
        if (!s.ok()) return s.error();
        auto m = meterFromText(s.value(), "metre.value");
        if (!m.ok()) return m.error();
        t.metre = m.value();
    }
    auto key = target("key", "key");
    if (!key.ok()) return key.error();
    if (const Json* v = key.value()) {
        auto s = stringFrom(*v, "key.value", 32);
        if (!s.ok()) return s.error();
        auto k = keyFromText(s.value(), "key.value");
        if (!k.ok()) return k.error();
        t.key = k.value();
    }
    auto length = target("length_bars", "length");
    if (!length.ok()) return length.error();
    if (const Json* v = length.value()) {
        if (!v->isInt() || v->asInt() < 1 || v->asInt() > 100000) return bad("value", "length_bars.value must be a whole number >= 1");
        t.lengthBars = static_cast<int>(v->asInt());
    }
    auto sections = target("sections", "sections");
    if (!sections.ok()) return sections.error();
    if (const Json* v = sections.value()) {
        if (!v->isArray()) return bad("type", "sections.value must be an array");
        std::vector<SectionTarget> list;
        for (std::size_t i = 0; i < v->asArray().size(); ++i) {
            const Json& s = v->asArray()[i];
            const std::string at = "sections.value[" + std::to_string(i) + "]";
            if (!s.isObject()) return bad("type", at + " must be an object");
            for (const auto& [k, x] : s.asObject())
                if (k != "name" && k != "bars") return bad("field", at + ": unknown field '" + k + "'");
            auto name = stringFrom(s["name"], at + ".name", 64);
            if (!name.ok()) return name.error();
            if (!s["bars"].isInt() || s["bars"].asInt() < 1 || s["bars"].asInt() > 10000) return bad("value", at + ".bars must be a whole number >= 1");
            list.push_back({name.value(), static_cast<int>(s["bars"].asInt())});
        }
        t.sections = std::move(list);
    }
    if (!t.tempo && !t.metre && !t.key && !t.lengthBars && !t.sections) return bad("empty", "the brief states nothing to check");
    return t;
}

Result<AdherenceTargets> adherenceTargetsFromText(std::string_view text) {
    std::size_t i = 0;
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF && static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF)
        i = 3;
    auto j = Json::parse(text.substr(i), Json::Limits{1024u * 1024u, 64, 100000});
    if (!j.ok()) return bad("type", "the brief is not valid JSON: " + j.error().message);
    return adherenceTargetsFromJson(j.value());
}

AdherenceTargets adherenceTargetsFromBrief(const AdherenceBrief& b) {
    AdherenceTargets t;
    t.source = b.source == "mgl" ? "mgl" : "brief";
    if (b.prompt) {
        t.tempo = b.prompt->tempo;
        t.metre = b.prompt->meter;
        t.key = b.prompt->key;
        t.lengthSeconds = b.prompt->durationSeconds;
    }
    if (b.structure && !b.structure->sections.empty()) {
        std::vector<SectionTarget> list;
        int total = 0;
        for (const auto& s : b.structure->sections) {
            list.push_back({s.label, s.bars.value_or(0)});
            total += s.bars.value_or(0);
        }
        t.sections = std::move(list);
        if (b.source == "mgl" && total > 0) t.lengthBars = total;
    }
    return t;
}

Result<InstrumentPlan> instrumentPlanFromMgl(std::string_view text) {
    if (text.size() > kMaxBriefMglBytes) return Error{"adherence.plan.size", "the plan is larger than 256 KiB"};
    const mgl::PlanLoad load = mgl::loadPlanSource(text);
    auto firstError = [](const std::vector<mgl::Diagnostic>& ds) {
        for (const auto& d : ds)
            if (d.severity == mgl::Severity::Error) return mgl::formatDiagnostic(d);
        return std::string("no diagnostic");
    };
    if (!load.document) return Error{"adherence.plan.load", "the plan does not load: " + firstError(load.diagnostics)};
    const mgl::Document& doc = *load.document;
    mgl::CompileOptions o;
    o.seed = 1;
    auto compiled = mgl::compile(doc, o);
    if (!compiled.ok()) return Error{"adherence.plan.compile", "the plan does not compile: " + firstError(compiled.diagnostics)};
    InstrumentPlan p;
    p.realised = std::move(*compiled.composition);
    p.targets.source = "plan";
    if (doc.key) {
        auto k = keyFromText(doc.key->tonic + " " + doc.key->mode, "KEY");
        if (k.ok()) p.targets.key = k.value();
    }
    if (!doc.tempos.empty()) p.targets.tempo = doc.tempos.front().bpm;
    if (!doc.meters.empty()) p.targets.metre = std::pair<int, int>{doc.meters.front().numerator, doc.meters.front().denominator};
    if (!doc.sections.empty()) {
        std::vector<SectionTarget> list;
        int total = 0;
        for (const auto& s : doc.sections) {
            list.push_back({s.name, s.bars});
            total += s.bars;
        }
        p.targets.sections = std::move(list);
        p.targets.lengthBars = total;
    }
    return p;
}

Result<Json> adherenceInstrumentJson(const AdherenceTargets* brief, const InstrumentPlan& plan, const Composition& score) {
    const AdherenceTargets& pt = plan.targets;
    Json out = Json::object();
    out["schema"] = Json(kInstrumentSchema);
    out["interpretation"] = Json("adherence to the plan and brief, field by field; not a judgement of musical quality");
    std::vector<std::string> failed;
    auto collect = [&](const char* part, const Json& fields) {
        for (const auto& [name, f] : fields.asObject())
            if (f["pass"].isBool() && !f["pass"].asBool()) failed.push_back(std::string(part) + "." + name);
    };
    if (brief) {
        Json pvb = planVsBrief(*brief, plan);
        collect("plan_vs_brief", pvb);
        out["plan_vs_brief"] = std::move(pvb);
        out["brief_source"] = Json(brief->source);
    }

    // ---- score vs plan ----
    Json svp = Json::object();
    ai::ConstraintSet q;  // wrapped MG-084 check: tempo and meter items only
    q.tempo = pt.tempo;
    q.meter = pt.metre;
    const AdherenceReport pr = promptAdherence(q, score);
    const double bpm = std::round(score.timeMap.bpmAt(0) * 1000.0) / 1000.0;  // MIDI stores whole microseconds per quarter
    if (const AdherenceItem* it = promptItem(pr, "tempo"))
        svp["tempo"] = fieldJson(true, numText(*pt.tempo), numText(round6(bpm)), it->satisfied, bpm - *pt.tempo, "bpm", "abs(margin) <= 0.5 BPM");
    else
        svp["tempo"] = notGiven(numText(round6(bpm)), "bpm", "abs(margin) <= 0.5 BPM");
    const auto m0 = score.timeMap.meterAtBar(0);
    const std::pair<int, int> sMetre{m0.numerator, m0.denominator};
    if (const AdherenceItem* it = promptItem(pr, "meter"))
        svp["metre"] = fieldJson(true, meterText(*pt.metre), meterText(sMetre), it->satisfied, quartersPerBar(sMetre) - quartersPerBar(*pt.metre),
                                 "quarters_per_bar", "exact");
    else
        svp["metre"] = notGiven(meterText(sMetre), "quarters_per_bar", "exact");

    // Realised key: notes only. The declared key and the chord map are never read for the verdict.
    const KeyEstimate realised = estimateKey(score, KeyEvidence::NotesOnly);
    const KeyEstimate shipped = estimateKey(score, KeyEvidence::NotesAndFinalChord);
    std::string rule = "tonic_and_mode";
    if (pt.key) {
        // MG-1054 (FR-006): the shared notes-only verdict; pass only when met (never on an undefined, tied or
        // third-poor estimate), modal targets need the tonic too.
        const KeyVerdict v = keyVerdictNotesOnly(*pt.key, score);
        rule = v.rule;
        Json f = fieldJson(true, keyText(*pt.key), keyText(realised.key), v.status == "met", tonicDistance(pt.key->tonic, realised.key.tonic),
                           "semitones", "notes-only realised key equals the plan key (rule)");
        f["rule"] = Json(rule);
        f["evidence"] = Json("notes_only");
        f["status"] = Json(v.status);
        f["reason"] = Json(v.reason);
        JsonArray tied;
        for (const auto& k : v.tiedKeys) tied.emplace_back(keyText(k));
        f["tied_keys"] = Json(std::move(tied));
        svp["key"] = std::move(f);
    } else {
        svp["key"] = notGiven(keyText(realised.key), "semitones", "notes-only realised key equals the plan key (rule)");
    }
    out["realised_key"] = Json(JsonObject{{"evidence", Json("notes_only")}, {"key", Json(keyText(realised.key))},
                                          {"confidence", Json(round6(realised.correlation))}, {"rule", Json(rule)}});
    out["shipped"] = Json(JsonObject{{"evidence", Json("notes_and_final_chord")}, {"key", Json(keyText(shipped.key))},
                                     {"confidence", Json(round6(shipped.correlation))}, {"label", Json("shipped")},
                                     {"note", Json("the shipped default estimate; it reads the last chord-map root and feeds no verdict")}});
    out["declared_key"] = Json(keyText(score.key));

    const int sBars = compositionBars(score);
    const int pBars = pt.lengthBars.value_or(compositionBars(plan.realised));
    svp["length"] = fieldJson(true, std::to_string(pBars), std::to_string(sBars), std::abs(sBars - pBars) <= 1, static_cast<double>(sBars - pBars),
                              "bars", "abs(margin) <= 1 bar");

    // Sections: the wrapped MG-271 check (sections by order, bars) plus the count.
    if (pt.sections) {
        StructureRequest sr;
        for (const auto& s : *pt.sections) {
            SectionRequest r;
            r.label = s.label;
            r.bars = s.bars;
            sr.sections.push_back(std::move(r));
        }
        auto rep = evaluateStructureAdherence(sr, score);
        if (!rep.ok()) return rep.error();
        std::vector<Section> actual = score.sections;
        std::stable_sort(actual.begin(), actual.end(), [](const Section& a, const Section& b) { return a.startBar < b.startBar; });
        std::map<int, bool> okByIndex;
        for (const auto& it : rep.value().items) {
            if (it.constraint != "section.exists" && it.constraint != "section.bars") continue;
            const int idx = it.region.sectionIndex;
            auto cur = okByIndex.find(idx);
            okByIndex[idx] = (cur == okByIndex.end() ? true : cur->second) && it.satisfied;
        }
        const std::size_t want = pt.sections->size();
        bool all = actual.size() == want;
        JsonArray detail;
        for (std::size_t i = 0; i < std::max(want, actual.size()); ++i) {
            const SectionTarget* r = i < want ? &(*pt.sections)[i] : nullptr;
            const Section* a = i < actual.size() ? &actual[i] : nullptr;
            auto it = okByIndex.find(static_cast<int>(i));
            const bool ok = r && a && (it == okByIndex.end() ? a->bars == r->bars : it->second);
            all = all && ok;
            detail.push_back(sectionDetail(i, r, a, ok));
        }
        Json f = fieldJson(true, std::to_string(want), std::to_string(actual.size()), all,
                           static_cast<double>(actual.size()) - static_cast<double>(want), "sections", "count and bars per section equal");
        f["detail"] = Json(std::move(detail));
        svp["sections"] = std::move(f);
    } else {
        svp["sections"] = notGiven(std::to_string(score.sections.size()), "sections", "count and bars per section equal");
    }

    // Chords: every plan chord against the score chord sounding at its start.
    const auto& planChords = plan.realised.chords;
    if (planChords.empty()) {
        svp["chords"] = notGiven(std::to_string(score.chords.size()), "chords", "root and pitch-class set equal per plan chord");
    } else if (score.chords.empty()) {
        Json f = fieldJson(true, std::to_string(planChords.size()), "0", std::nullopt, std::nullopt, "chords", "root and pitch-class set equal per plan chord");
        f["reason"] = Json("no chord map");
        svp["chords"] = std::move(f);
    } else {
        int mismatches = 0;
        JsonArray detail;
        for (const auto& pc : planChords) {
            const ChordEvent* sc = chordAt(score.chords, pc.start);
            const bool ok = sc && sc->root == pc.root && pcSet(sc->pitchClasses) == pcSet(pc.pitchClasses);
            if (ok) continue;
            ++mismatches;
            if (detail.size() < 16)
                detail.push_back(Json(JsonObject{{"bar", Json(score.timeMap.tickToBar(pc.start).bar + 1)},
                                                 {"requested", Json(chordText(pc))},
                                                 {"actual", sc ? Json(chordText(*sc)) : Json("none")}}));
        }
        Json f = fieldJson(true, std::to_string(planChords.size()), std::to_string(planChords.size() - static_cast<std::size_t>(mismatches)),
                           mismatches == 0, static_cast<double>(mismatches), "chords", "root and pitch-class set equal per plan chord");
        f["detail"] = Json(std::move(detail));
        svp["chords"] = std::move(f);
    }
    collect("score_vs_plan", svp);
    out["score_vs_plan"] = std::move(svp);

    // Chord fit per track (descriptive; not part of the outcome).
    JsonArray tracks;
    for (const auto& t : melodyChordFitByTrack(score, harmonicSettingsFrom(score))) {
        Json o = Json::object();
        o["track"] = Json(t.track);
        o["role"] = Json(t.role);
        o["notes"] = Json(static_cast<std::int64_t>(t.notes));
        if (score.chords.empty()) {
            o["chord_tone_time"] = Json();
            o["strong_beat_chord_tones"] = Json();
            o["pass"] = Json();
            o["margin"] = Json();
            o["reason"] = Json("no chord map");
        } else {
            o["chord_tone_time"] = Json(round6(t.chordToneTime));
            o["strong_beat_chord_tones"] = t.strongBeatChordTones ? Json(round6(*t.strongBeatChordTones)) : Json();
            o["pass"] = Json(t.chordToneTime >= kChordFitThreshold);
            o["margin"] = Json(round6(t.chordToneTime - kChordFitThreshold));
        }
        o["in_scale_time"] = Json(round6(t.inScaleTime));
        tracks.push_back(std::move(o));
    }
    out["chord_fit"] = Json(JsonObject{{"threshold", Json(kChordFitThreshold)}, {"threshold_status", Json("uncalibrated")},
                                       {"in_outcome", Json(false)}, {"tracks", Json(std::move(tracks))}});

    std::sort(failed.begin(), failed.end());
    JsonArray fl;
    for (const auto& f : failed) fl.emplace_back(f);
    out["outcome"] = Json(failed.empty() ? "pass" : "fail");
    out["failed_fields"] = Json(std::move(fl));
    out["note"] = Json(
        "Margins are actual minus requested. The score's key verdict uses only the notes-only realised estimate "
        "(realised_key); the shipped estimate and the declared key are shown for reference and decide nothing. Chord fit is "
        "descriptive (threshold uncalibrated). Not a judgement of musical quality.");
    return out;
}

Result<Json> scoreVsTargets(const AdherenceTargets& brief, const Composition& score) {
    InstrumentPlan plan;
    plan.targets = brief;
    plan.realised = score;
    auto r = adherenceInstrumentJson(nullptr, plan, score);
    if (!r.ok()) return r.error();
    return r.value()[std::string_view("score_vs_plan")];
}

std::vector<std::string> RequestedForm::missing() const {
    std::vector<std::string> out;
    for (const auto& f : fields)
        if (f.status == "missing") out.push_back(f.field);
    return out;
}

Json RequestedForm::toJson() const {
    Json o = Json::object();
    o["status"] = Json(status);
    o["stop_reason"] = Json(stopReason);
    Json fs = Json::array();
    for (const auto& f : fields)
        fs.push(Json(JsonObject{{"field", Json(f.field)}, {"status", Json(f.status)}, {"requested", Json(f.requested)}, {"delivered", Json(f.delivered)}}));
    o["fields"] = std::move(fs);
    return o;
}

Result<RequestedForm> checkRequestedForm(const AdherenceTargets& brief, const Composition& delivered, bool endedNormally, std::string stopReason) {
    RequestedForm out;
    if (!endedNormally) {
        out.status = "not_checked";
        out.stopReason = stopReason.empty() ? std::string("stopped") : std::move(stopReason);
        return out;
    }
    auto svp = scoreVsTargets(brief, delivered);
    if (!svp.ok()) return svp.error();
    const Json& v = svp.value();
    bool incomplete = false;
    for (const char* field : {"sections", "length", "tempo"}) {
        const std::string name = field;
        const bool given = name == "sections" ? brief.sections.has_value() : name == "length" ? brief.lengthBars.has_value() : brief.tempo.has_value();
        const Json& f = v[std::string_view(field)];
        FormField ff;
        ff.field = name;
        ff.requested = f["requested"].isString() ? f["requested"].asString() : "";
        ff.delivered = f["actual"].isString() ? f["actual"].asString() : "";
        if (!given) {
            ff.status = "not_stated";
            ff.requested.clear();
        } else {
            ff.status = f["pass"].isBool() && f["pass"].asBool() ? "delivered" : "missing";
            if (ff.status == "missing") incomplete = true;
        }
        out.fields.push_back(std::move(ff));
    }
    out.status = incomplete ? "incomplete" : "complete";
    return out;
}

// ---------------- MG-923 (Round 7 G4): brief attribute verdicts and key_met ----------------
namespace {

const char* const kAttrModes[] = {"major", "minor", "ionian", "dorian", "phrygian", "lydian", "mixolydian", "aeolian", "locrian"};

int letterPc(char c) {
    switch (c) {
        case 'C': return 0;
        case 'D': return 2;
        case 'E': return 4;
        case 'F': return 5;
        case 'G': return 7;
        case 'A': return 9;
        case 'B': return 11;
        default: return -1;
    }
}

// MODE_STEPS: the mode is the major scale started on this degree (semitones); -1 when unknown.
int modeSteps(const std::string& m) {
    if (m == "major" || m == "ionian") return 0;
    if (m == "dorian") return 2;
    if (m == "phrygian") return 4;
    if (m == "lydian") return 5;
    if (m == "mixolydian") return 7;
    if (m == "minor" || m == "aeolian") return 9;
    if (m == "locrian") return 11;
    return -1;
}

std::set<int> scaleSet(int pc, int steps) {
    const int root = ((pc - steps) % 12 + 12) % 12;
    std::set<int> out;
    for (int s : {0, 2, 4, 5, 7, 9, 11}) out.insert((root + s) % 12);
    return out;
}

bool pyIsSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }

std::string pyStrip(const std::string& s) {
    std::size_t a = 0, z = s.size();
    while (a < z && pyIsSpace(s[a])) ++a;
    while (z > a && pyIsSpace(s[z - 1])) --z;
    return s.substr(a, z - a);
}

std::string lowerAscii(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Python truthiness of a JSON value (null, false, 0, "", [] and {} are false).
bool truthy(const Json& j) {
    switch (j.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return j.asBool();
        case Json::Type::Int: return j.asInt() != 0;
        case Json::Type::Double: return j.asDouble() != 0.0;
        case Json::Type::String: return !j.asString().empty();
        case Json::Type::Array: return j.size() > 0;
        case Json::Type::Object: return j.size() > 0;
    }
    return false;
}

// `(d.get(k) or {}).get("value")` of an object field.
const Json& valueOf(const Json& attrs, const char* key) {
    static const Json null;
    const Json& f = attrs[key];
    return truthy(f) && f.isObject() ? f["value"] : null;
}

// Python float(x) for a number or a numeric string; nullopt where float() raises.
std::optional<double> pyFloat(const Json& j) {
    if (j.isInt()) return static_cast<double>(j.asInt());
    if (j.type() == Json::Type::Double) return j.asDouble();
    if (j.isBool()) return j.asBool() ? 1.0 : 0.0;
    if (j.isString()) {
        const std::string t = pyStrip(j.asString());
        if (t.empty()) return std::nullopt;
        try {
            std::size_t used = 0;
            const double v = std::stod(t, &used);
            if (used == t.size()) return v;
        } catch (...) {
        }
    }
    return std::nullopt;
}

Json optBool(const std::optional<bool>& b) { return b ? Json(*b) : Json(); }

}  // namespace

Result<std::optional<bool>> attributeKeyMet(const Json& realisedKey, const Json& attrs) {
    using KR = Result<std::optional<bool>>;
    const Json& tonic = attrs["key_tonic"];
    // fullmatch ([A-G])([#b]?)\s+(major|minor) on the stripped text
    const std::string text = pyStrip(realisedKey.isString() ? realisedKey.asString() : std::string());
    if (!truthy(tonic)) return std::optional<bool>{};
    std::size_t i = 0;
    if (text.empty() || letterPc(text[0]) < 0) return std::optional<bool>{};
    int pc = letterPc(text[i++]);
    if (i < text.size() && (text[i] == '#' || text[i] == 'b')) pc += text[i++] == '#' ? 1 : -1;
    const std::size_t ws = i;
    while (i < text.size() && pyIsSpace(text[i])) ++i;
    if (i == ws) return std::optional<bool>{};
    const std::string fam = text.substr(i);
    if (fam != "major" && fam != "minor") return std::optional<bool>{};
    pc = ((pc % 12) + 12) % 12;
    const int tonicPc = static_cast<int>(tonic["pc"].asInt());
    const std::string mode = lowerAscii(valueOf(attrs, "mode").isString() ? valueOf(attrs, "mode").asString() : std::string());
    if (mode.empty() || mode == "major" || mode == "ionian" || mode == "minor" || mode == "aeolian") {
        const std::string family = mode == "ionian" ? "major" : mode == "aeolian" ? "minor" : mode;
        return std::optional<bool>{pc == tonicPc && (family.empty() || family == fam)};
    }
    const int steps = modeSteps(mode);
    if (steps < 0) return KR::fail("lab.attributes.mode", "the stated mode '" + mode + "' is not one of the nine modes");
    return std::optional<bool>{scaleSet(pc, modeSteps(fam)) == scaleSet(tonicPc, steps)};
}

Json briefTargetsFromAttributes(const Json& attrs) {
    Json out = Json::object();
    out["schema"] = "midigenesis.r6.brief_targets.v1";
    out["brief_id"] = attrs["id"];
    for (const auto& [field, name] : {std::pair<const char*, const char*>{"tempo", "tempo_bpm"}, {"metre", "metre"}}) {
        const Json& f = attrs[field];
        if (truthy(f)) {
            Json e = Json::object();
            e["value"] = f["value"];
            e["stated_in_text"] = f["source"].isString() && f["source"].asString() == "text";
            out[name] = e;
        }
    }
    const Json& mode = valueOf(attrs, "mode");
    if (truthy(attrs["key_tonic"]) && truthy(mode)) {
        Json e = Json::object();
        e["value"] = attrs["key_tonic"]["value"].asString() + " " + mode.asString();
        e["stated_in_text"] = true;
        out["key"] = e;
    }
    return out;
}

Json attributesFromBriefTargets(const Json& doc, const std::string& id) {
    Json out = Json::object();
    out["id"] = id;
    for (const char* k : {"tempo", "key_tonic", "mode", "metre"}) out[k] = Json();
    const auto src = [](const Json& f) { return Json(f["stated_in_text"].isBool() && f["stated_in_text"].asBool() ? "text" : "hint"); };
    for (const auto& [field, name] : {std::pair<const char*, const char*>{"tempo_bpm", "tempo"}, {"metre", "metre"}}) {
        const Json& f = doc[field];
        if (f.isObject() && !f["value"].isNull()) {
            Json e = Json::object();
            e["value"] = f["value"];
            e["source"] = src(f);
            out[name] = e;
        }
    }
    const Json& k = doc["key"];
    if (!k.isObject()) return out;
    // KEY_VALUE fullmatch: ([A-G])(#|b|-sharp|-flat)?(?:\s+([A-Za-z]+))?
    const std::string t = pyStrip(truthy(k["value"]) && k["value"].isString() ? k["value"].asString() : std::string());
    if (t.empty() || letterPc(t[0]) < 0) return out;
    std::size_t i = 1;
    int shift = 0;
    for (const auto& [tok, sh] : {std::pair<const char*, int>{"-sharp", 1}, {"-flat", -1}, {"#", 1}, {"b", -1}}) {
        const std::string s(tok);
        if (t.compare(i, s.size(), s) == 0) {
            shift = sh;
            i += s.size();
            break;
        }
    }
    std::string word;
    if (i < t.size()) {
        std::size_t j = i;
        while (j < t.size() && pyIsSpace(t[j])) ++j;
        if (j == i) {
            // "b" read as the flat sign may be followed by letters only through backtracking ("Bb" no; "Cbx"): Python's
            // regex backtracks to no sign, then needs whitespace; with no whitespace the match fails either way.
            return out;
        }
        std::size_t z = j;
        while (z < t.size() && std::isalpha(static_cast<unsigned char>(t[z]))) ++z;
        if (z == j || z != t.size()) return out;
        word = t.substr(j);
    }
    const char* sign = shift == 1 ? "#" : shift == -1 ? "b" : "";
    Json tonic = Json::object();
    tonic["value"] = std::string(1, t[0]) + sign;
    tonic["pc"] = static_cast<std::int64_t>(((letterPc(t[0]) + shift) % 12 + 12) % 12);
    tonic["source"] = src(k);
    out["key_tonic"] = tonic;
    const std::string lw = lowerAscii(word);
    if (!word.empty() && std::find(std::begin(kAttrModes), std::end(kAttrModes), lw) != std::end(kAttrModes)) {
        Json m = Json::object();
        m["value"] = lw;
        m["source"] = src(k);
        out["mode"] = m;
    }
    return out;
}

Result<Json> labAttributeVerdicts(AttributeRule rule, const Json& attrs, const Json& adherence) {
    const Json& svp = adherence["score_vs_plan"];
    const Json& pvb = adherence["plan_vs_brief"];
    const Json& realKey = adherence["realised_key"]["key"];
    const Json& declKey = adherence["declared_key"];
    const std::optional<double> realTempo = pyFloat(svp["tempo"]["actual"]);
    const Json& realMetre = svp["metre"]["actual"];

    Json out = Json::object();
    out["schema"] = kLabAttributesSchema;
    out["rule"] = rule == AttributeRule::E56 ? "e56" : rule == AttributeRule::E57 ? "e57" : "e63";
    Json realised = Json::object();
    realised["key"] = realKey.isString() ? realKey : Json();
    realised["tempo"] = realTempo ? Json(*realTempo) : Json();
    realised["metre"] = realMetre;
    out["realised"] = realised;
    auto km = attributeKeyMet(realKey, attrs);
    if (!km) return km.error();
    out["key_met"] = optBool(km.value());

    const auto keyStated = [](const Json& a) -> Json {
        if (!truthy(a["key_tonic"])) return Json();
        const Json& m = valueOf(a, "mode");
        return Json(a["key_tonic"]["value"].asString() + (truthy(m) && m.isString() ? " " + m.asString() : std::string()));
    };
    const auto row = [](const char* name, Json stated, Json real, Json met) {
        Json r = Json::object();
        r["name"] = name;
        r["stated"] = std::move(stated);
        r["realised"] = std::move(real);
        r["met"] = std::move(met);
        return r;
    };
    Json rows = Json::array();
    if (rule == AttributeRule::E56) {
        Json decl = Json::array();
        for (const char* f : {"tempo", "metre"}) {
            const bool stated = !attrs[f].isNull();
            const Json& side = pvb[f];
            const Json met = stated ? Json(side["pass"].isBool() && side["pass"].asBool()) : Json();
            rows.push(row(f, valueOf(attrs, f), side["actual"], met));
            decl.push(row(f, valueOf(attrs, f), side["actual"], met));
        }
        rows.push(row("key", keyStated(attrs), realised["key"], out["key_met"]));
        auto dk = attributeKeyMet(declKey, attrs);
        if (!dk) return dk.error();
        decl.push(row("key", keyStated(attrs), declKey.isString() ? declKey : Json(), optBool(dk.value())));
        out["declared"] = decl;
        out["declared_key_met"] = optBool(dk.value());
    } else {
        Json a = attrs;  // e57: the row as given; e63: text_attrs (text-stated only, a mode needs its tonic)
        if (rule == AttributeRule::E63) {
            a = Json::object();
            for (const char* k : {"key_tonic", "mode", "tempo", "metre"}) {
                const Json& f = attrs[k];
                if (truthy(f) && f.isObject() && f["source"].isString() && f["source"].asString() == "text") a[k] = f;
            }
            if (a.contains("mode") && !a.contains("key_tonic")) a.mutObject().erase("mode");
            a["id"] = attrs["id"];
        }
        const auto has = [&](const char* k) { return rule == AttributeRule::E63 ? a.contains(k) : truthy(a[k]); };
        // tempo, metre
        Json tempoMet, metreMet;
        if (has("tempo")) {
            const auto want = pyFloat(a["tempo"]["value"]);
            if (!want) return Result<Json>::fail("lab.attributes.tempo", "the stated tempo is not a number");
            tempoMet = Json(realTempo.has_value() && std::fabs(*realTempo - *want) <= 0.5);
        }
        if (has("metre")) metreMet = Json(realMetre == a["metre"]["value"]);
        if (rule == AttributeRule::E57) {
            Json keyMetJ;
            if (truthy(a["key_tonic"])) keyMetJ = Json(km.value().value_or(false));
            rows.push(row("tempo", valueOf(a, "tempo"), realised["tempo"], tempoMet));
            rows.push(row("metre", valueOf(a, "metre"), realMetre, metreMet));
            rows.push(row("key", keyStated(a), realised["key"], keyMetJ));
        } else {
            Json tonicMet, modeMet;
            if (a.contains("key_tonic")) {
                const Json& mode = valueOf(a, "mode");
                const std::string m = mode.isString() ? mode.asString() : std::string();
                const bool church = truthy(mode) && m != "major" && m != "minor" && m != "ionian" && m != "aeolian";
                Json t = Json::object();
                t["key_tonic"] = a["key_tonic"];
                if (church) {
                    Json mv = Json::object();
                    mv["value"] = mode;
                    t["mode"] = mv;
                } else {
                    t["mode"] = Json();
                }
                auto r = attributeKeyMet(realKey, t);
                if (!r) return r.error();
                tonicMet = Json(r.value().value_or(false));
            }
            if (a.contains("mode")) {
                auto r = attributeKeyMet(realKey, a);
                if (!r) return r.error();
                modeMet = Json(r.value().value_or(false));
            }
            rows.push(row("key_tonic", valueOf(a, "key_tonic"), realised["key"], tonicMet));
            rows.push(row("mode", valueOf(a, "mode"), realised["key"], modeMet));
            rows.push(row("tempo", valueOf(a, "tempo"), realised["tempo"], tempoMet));
            rows.push(row("metre", valueOf(a, "metre"), realMetre, metreMet));
        }
    }
    out["attributes"] = rows;
    int stated = 0, met = 0;
    for (const auto& r : rows.asArray()) {
        if (r["met"].isNull()) continue;
        ++stated;
        met += r["met"].asBool() ? 1 : 0;
    }
    for (const auto& r : rows.asArray()) {
        if (r["name"].asString() == "tempo") out["tempo_pass"] = r["met"];
        if (r["name"].asString() == "metre") out["metre_pass"] = r["met"];
    }
    out["share"] = stated ? Json(static_cast<double>(met) / static_cast<double>(stated)) : Json();
    out["all_met"] = Json(stated > 0 && met == stated);
    return out;
}

// ---------------- MG-1054 notes-only key verdict ----------------
std::string adherenceKeyText(const KeySignature& k) { return keyText(k); }

KeyVerdict keyVerdictNotesOnly(const KeySignature& target, const Composition& c) {
    KeyVerdict v;
    const std::string fam = modeFamily(target.scale);
    const bool family = fam == "major" || fam == "minor";
    v.rule = family ? "tonic_and_mode" : "tonic_and_pitch_class_set";
    KeyOptions o;
    o.mode = KeyMode::NotesOnly;
    const auto est = estimateKeyWith(c, o);  // default options are valid
    if (!est.ok() || !est.value().defined || !est.value().key) {
        v.status = "not_estimable";
        v.reason = est.ok() ? est.value().reason : "empty";
        return v;
    }
    const KeyEstimateResult& r = est.value();
    v.realised = r.key;
    v.realisedText = keyText(*r.key);
    v.score = r.score;
    v.margin = r.margin;
    const auto wantSet = scaleSet(target);
    auto matches = [&](const KeySignature& k) {
        if (k.tonic != target.tonic) return false;
        if (family) return modeFamily(k.scale) == fam;
        return !wantSet.empty() && wantSet == scaleSet(k);
    };
    // Third share over the estimate's own weighted histogram (duration; Bass-role notes x bassWeight; pitched roles).
    std::vector<double> h(12, 0.0);
    double total = 0.0;
    for (const auto& t : c.tracks) {
        if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) continue;
        const double w = t.role == TrackRole::Bass ? o.bassWeight : 1.0;
        for (const auto& n : t.notes) h[static_cast<std::size_t>(((n.pitch % 12) + 12) % 12)] += w * static_cast<double>(n.duration);
    }
    for (double x : h) total += x;
    const int tonic = r.key->tonic;
    v.thirdShare = total > 0 ? (h[static_cast<std::size_t>((tonic + 3) % 12)] + h[static_cast<std::size_t>((tonic + 4) % 12)]) / total : 0.0;
    if (r.tied) {
        v.status = "ambiguous";
        v.reason = "tie";
        v.tiedKeys = r.tiedKeys;
        for (const auto& k : r.tiedKeys) v.targetInTie = v.targetInTie || matches(k);
        return v;
    }
    if (v.thirdShare < kKeyThirdShareMin) {
        v.status = "ambiguous";
        v.reason = "third_poor";
        v.realisedText = theory::spellPitchClass(tonic, false) + " undecided";
        return v;
    }
    v.status = matches(*r.key) ? "met" : "violated";
    return v;
}

}  // namespace mg::analysis
