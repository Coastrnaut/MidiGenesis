// Brief adherence (research mismatch item 11a): product route to MG-084 promptAdherence and MG-271
// evaluateStructureAdherence. See brief_adherence.h. Read-only, deterministic, offline, Qt-free.
#include "midigenesis/analysis/brief_adherence.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>

#include "midigenesis/analysis/analysis.h"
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
    static const std::set<std::string, std::less<>> known = {"label", "bars", "energy", "required_roles", "excluded_roles", "motif_return", "key"};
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
    return s;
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
                                                             "sections", "required_roles", "excluded_roles", "excluded_pitch_classes", "energy_tolerance"};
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

}  // namespace mg::analysis
