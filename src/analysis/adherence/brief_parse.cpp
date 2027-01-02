// Brief parsing (MG-1029 split of brief_adherence.cpp): reads an adherence brief from JSON, MGL plan text or plain
// text and routes it to MG-084 promptAdherence and MG-271 evaluateStructureAdherence (briefAdherenceJson). See
// brief_adherence.h. Read-only, deterministic, offline, Qt-free.
#include "midigenesis/analysis/brief_adherence.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "adherence_util.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/mgl/editor.h"

namespace mg::analysis {

using namespace adherence_detail;

namespace {

using R = Result<AdherenceBrief>;

// MG-1445: reasons of the unmeasured asks (contracts/adherence-asks.md).
constexpr const char* kNoMetric = "no metric measures this ask";
constexpr const char* kFindingsOnly = "checked only by the located findings (--findings), not by the adherence items";
constexpr const char* kDeclaredNotMeasured = "declared but not measured by the adherence report";
constexpr const char* kLaterStatement = "declared but not measured: only the first statement is checked";
constexpr const char* kKeyNotRun = "the key could not be estimated from the notes, so the key ask was not measured";
constexpr const char* kModeNotJudged = "the estimate from the notes names only major and minor keys, so this mode was not measured";  // MG-4920

std::string numberText(double v) {
    std::ostringstream o;
    o << v;
    return o.str();
}

std::string trimmed(const std::string& t) {
    std::size_t a = 0, z = t.size();
    while (a < z && std::isspace(static_cast<unsigned char>(t[a]))) ++a;
    while (z > a && std::isspace(static_cast<unsigned char>(t[z - 1]))) --z;
    return t.substr(a, z - a);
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


Result<SectionRequest> sectionFrom(const Json& j, std::size_t index) {
    const std::string at = "sections[" + std::to_string(index) + "]";
    if (!j.isObject()) return bad("type", at + " must be an object");
    static const std::set<std::string, std::less<>> known = {"label", "bars", "energy", "required_roles", "excluded_roles", "motif_return", "theme_return", "key", "silent"};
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
    if (j.contains("theme_return")) {  // MG-2376
        auto m = stringFrom(j["theme_return"], at + ".theme_return", 64);
        if (!m.ok()) return m.error();
        s.themeReturn = m.value();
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
                                                             "role_ranges", "chromaticism", "asks", "reading"};
    for (const auto& [k, v] : j.asObject())
        if (!known.count(k)) return bad("field", "unknown brief field '" + k + "'");
    if (j.contains("schema") && j["schema"].asString() != kBriefSchema)
        return bad("schema", std::string("the brief schema must be ") + kBriefSchema);
    AdherenceBrief b;
    b.source = "json";
    if (j.contains("reading")) {  // MG-4254: as the song brief's mark (MG-3948): 2..newest, absent = 1
        const Json& n = j["reading"];
        const int newest = static_cast<int>(ai::kNewestRequestReading);
        if (!n.isInt() || n.asInt() < 2 || n.asInt() > newest)
            return bad("value", "field 'reading' must be a whole number from 2 to " + std::to_string(newest) +
                                    "; this version does not know how to read the brief otherwise");
        b.reading = static_cast<ai::RequestReading>(n.asInt());
        b.readingMarked = true;
    }
    ai::ConstraintSet q;
    bool anyPrompt = false;
    if (j.contains("prompt")) {
        auto p = stringFrom(j["prompt"], "prompt", kMaxBriefPromptBytes);
        if (!p.ok()) return p.error();
        b.promptText = p.value();
        // deterministic and offline; MG-4254: with the brief's reading (absent: the earliest, as when it was stored)
        q = ai::compilePrompt(p.value(), ai::PromptKeyGrammar::Current, ai::PromptTempoGrammar::Current, b.reading);
        anyPrompt = true;
        if (q.mood && !q.mood->empty()) b.unmeasured.push_back({"mood", "prompt", *q.mood, kNoMetric});  // MG-1445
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
        if (!p.mood.empty()) b.unmeasured.push_back({"mood", "plan", p.mood, kNoMetric});  // MG-1445
        for (const auto& t : p.themes)
            if (!t.empty()) b.unmeasured.push_back({"theme", "plan", t, kNoMetric});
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
    if (j.contains("asks")) {  // MG-1445: free-text asks with no metric
        const Json& a = j["asks"];
        if (!a.isArray()) return bad("type", "asks must be an array of strings");
        if (a.asArray().empty() || a.asArray().size() > kMaxBriefAsks)
            return bad("value", "asks must hold 1.." + std::to_string(kMaxBriefAsks) + " entries");
        for (std::size_t i = 0; i < a.asArray().size(); ++i) {
            const Json& e = a.asArray()[i];
            if (!e.isString()) return bad("type", "asks must be an array of strings");
            const std::string t = trimmed(e.asString());
            if (t.empty() || t.size() > kMaxBriefAskBytes)
                return bad("value", "asks[" + std::to_string(i) + "] must be 1.." + std::to_string(kMaxBriefAskBytes) + " characters");
            b.unmeasured.push_back({"ask", "brief", t, kNoMetric});
        }
    }
    if (j.contains("role_ranges")) {  // MG-1054
        auto rr = roleRangesFrom(j["role_ranges"]);
        if (!rr.ok()) return rr.error();
        b.roleRanges = rr.value();
        std::string text;  // MG-1445
        for (const auto& r : b.roleRanges)
            text += (text.empty() ? "" : ", ") + roleName(r.role) + " " + std::to_string(r.low) + ".." + std::to_string(r.high);
        b.unmeasured.push_back({"role_ranges", "brief", text, kFindingsOnly});
    }
    if (j.contains("chromaticism")) {  // MG-1054
        if (!j["chromaticism"].isString()) return bad("type", "chromaticism must be a string");
        const std::string ch = j["chromaticism"].asString();
        if (ch != "none" && ch != "passing" && ch != "free") return bad("value", "chromaticism must be none, passing or free");
        b.chromaticism = ch;
        b.unmeasured.push_back({"chromaticism", "brief", ch, kFindingsOnly});  // MG-1445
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
    // MG-1445: labels the report reads past are listed as unmeasured (after the empty check: refusal unchanged).
    if (doc.genre) b.unmeasured.push_back({"genre", "mgl", *doc.genre, kDeclaredNotMeasured});
    if (doc.scale) b.unmeasured.push_back({"scale", "mgl", *doc.scale, kDeclaredNotMeasured});
    for (std::size_t i = 1; i < doc.tempos.size(); ++i)
        b.unmeasured.push_back({"tempo", "mgl", numberText(doc.tempos[i].bpm) + " bpm (statement " + std::to_string(i + 1) + ")", kLaterStatement});
    for (std::size_t i = 1; i < doc.meters.size(); ++i) {
        const auto& m = doc.meters[i];
        std::string t = std::to_string(m.numerator) + "/" + std::to_string(m.denominator);
        if (m.bar) t += " at bar " + std::to_string(*m.bar);
        b.unmeasured.push_back({"meter", "mgl", t + " (statement " + std::to_string(i + 1) + ")", kLaterStatement});
    }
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

Json typedBriefJson(const std::string& text) {
    Json j = Json::object();
    j["prompt"] = Json(text);
    j["reading"] = Json(static_cast<std::int64_t>(ai::kNewestRequestReading));
    return j;
}

std::string briefReadingNote(const AdherenceBrief& brief) {
    if (brief.readingMarked || !brief.prompt || brief.promptText.empty()) return "";
    if (!ai::requestReadingsDiffer(brief.promptText, ai::RequestReading::Earlier, ai::kNewestRequestReading)) return "";
    std::string what;
    for (const auto& d : ai::earlierReadingDifferences(brief.promptText)) what += (what.empty() ? "" : ", ") + d;
    if (what.empty()) return "";
    return "note: this brief has no \"reading\" field, so it is read as when it was stored: " + what + "; add \"reading\": " +
           std::to_string(static_cast<int>(ai::kNewestRequestReading)) + " to read it as a new request";
}

Result<Json> briefAdherenceJson(const AdherenceBrief& brief, const Composition& c) {
    if (brief.empty()) return Error{"adherence.brief.empty", "the brief states nothing to check"};
    Json out = Json::object();
    out["schema"] = Json(kAdherenceSchema);
    out["source"] = Json(brief.source);
    if (brief.prompt) {
        const auto rep = promptAdherence(*brief.prompt, c);
        JsonArray items;
        for (const auto& i : rep.items) {
            JsonObject o{{"constraint", Json(i.constraint)}, {"requested", Json(i.requested)}, {"actual", Json(i.actual)},
                         {"hard", Json(i.hard)}, {"satisfied", Json(i.satisfied)}};
            if (!i.reason.empty()) o["reason"] = Json(i.reason);  // MG-3743
            if (!i.judged) o["judged"] = Json(false);           // MG-4920: only then, so other results keep their bytes
            items.emplace_back(std::move(o));
        }
        out["prompt"] = Json(JsonObject{{"score", Json(rep.score)}, {"hard_violations", Json(rep.hardViolations)}, {"items", Json(std::move(items))}});
        if (!brief.promptText.empty()) out["prompt"]["reading"] = Json(static_cast<std::int64_t>(brief.reading));  // MG-4254 (AC-3)
        if (const std::string note = briefReadingNote(brief); !note.empty()) out["prompt"]["reading_note"] = Json(note);
    }
    if (brief.structure) {
        auto rep = evaluateStructureAdherence(*brief.structure, c);
        if (!rep.ok()) return rep.error();
        JsonArray items;
        for (const auto& i : rep.value().items) {
            items.emplace_back(JsonObject{{"constraint", Json(i.constraint)}, {"hard", Json(i.hard)}, {"satisfied", Json(i.satisfied)},
                                          {"requested", Json(i.requested)}, {"actual", Json(i.actual)}, {"region", regionJson(i.region)}});
            if (!i.judged) items.back()["judged"] = Json(false);  // MG-4920
        }
        out["structure"] = Json(JsonObject{{"score", Json(rep.value().score)}, {"hard_violations", Json(rep.value().hardViolations)},
                                           {"soft_violations", Json(rep.value().softViolations)}, {"items", Json(std::move(items))}});
    }
    {  // MG-1445: every ask once, with its status; unmeasured asks are never counted as met
        JsonArray rows;
        int met = 0, notMet = 0, unmeasured = 0;
        auto row = [&](const std::string& ask, const char* source, const std::string& requested, const char* status, const std::string& reason) {
            JsonObject o{{"ask", Json(ask)}, {"source", Json(source)}, {"requested", Json(requested)}, {"status", Json(status)}};
            if (!reason.empty()) o["reason"] = Json(reason);
            rows.emplace_back(std::move(o));
            const std::string st = status;
            (st == "met" ? met : st == "not_met" ? notMet : unmeasured) += 1;
        };
        if (out.contains("prompt"))
            for (const auto& i : out["prompt"]["items"].asArray()) {
                const std::string name = i["constraint"].asString();
                if (!i["judged"].asBool(true)) {
                    row(name, "prompt", i["requested"].asString(), "unmeasured", kModeNotJudged);
                    continue;
                }
                const bool notRun = name == "key" && i["actual"].asString().rfind("not run", 0) == 0;
                row(name, "prompt", i["requested"].asString(), notRun ? "unmeasured" : i["satisfied"].asBool() ? "met" : "not_met", notRun ? kKeyNotRun : "");
            }
        if (out.contains("structure")) {
            for (const auto& i : out["structure"]["items"].asArray()) {
                if (!i["judged"].asBool(true)) row(i["constraint"].asString(), "structure", i["requested"].asString(), "unmeasured", kModeNotJudged);
                else row(i["constraint"].asString(), "structure", i["requested"].asString(), i["satisfied"].asBool() ? "met" : "not_met", "");
            }
        }
        for (const auto& u : brief.unmeasured) row(u.ask, u.source.c_str(), u.requested, "unmeasured", u.reason);
        const int total = met + notMet + unmeasured;
        out["asks"] = Json(JsonObject{{"items", Json(std::move(rows))}, {"met", Json(met)}, {"not_met", Json(notMet)},
                                      {"unmeasured", Json(unmeasured)}, {"total", Json(total)},
                                      {"note", Json("Every ask of the brief, once. Unmeasured asks are never counted as met.")}});
    }
    out["note"] = Json(
        "Adherence compares the brief with the composition item by item (hard items weigh 2, soft items 1); the key item compares "
        "the requested key with the declared key and shows the notes-only estimate. Not a judgement of musical quality.");
    return out;
}

}  // namespace mg::analysis
