// MG-757 (R6-218): `studio theory check|key|export-notes`, the headless reach of the theory checkers and the key module
// through the one studio command table (R6-061). Reader contract:
// docs/lab/engineering/rounds/round6/contracts/theory-checkers.md; spec specs/757-mg-757-studio-theory-cli/.
//  - theory check [--rules all|<id>,...]: the MG-742 definitions reading (vl.*) and metric reading (metric.voice.*)
//    and the MG-753 cadence checker (cad.type), each family exactly the product's canonical report filtered to the
//    selected rules, or the checker's refusal {error: {code, message}}; outcome findings | clean.
//  - theory key [--mode] [--profile] [--bass-weight]: the MG-736 key module's canonical result; outcome defined |
//    undefined. Option errors keep the module's codes (key.unknown_option, key.invalid_option; exit 2).
//  - theory export-notes [--passage-id ID] [--out FILE]: the song as the mg.theory.notes/1 note list plus not_carried.
// Read-only: nothing is written to the workspace. Calls the product library only (never the Python reference).
// Qt-free, offline: no provider, no network, no process launches.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/theory/checkers.h"
#include "midigenesis/theory/checkers_harmony.h"

namespace mg::studio {

namespace {

constexpr const char* kCheckSchema = "mg.studio.theory_check/1";
constexpr const char* kKeySchema = "mg.studio.theory_key/1";
constexpr const char* kCadenceRule = "cad.type";

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

Json errorJson(const Error& e) {
    Json err = Json::object();
    err["code"] = e.code;
    err["message"] = e.message;
    Json j = Json::object();
    j["error"] = err;
    return j;
}

Result<Composition> songOf(Invocation& inv) {
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<Composition>(snap.error());
    return snap->envelope.score;
}

// Every accepted rule id in the order: definitions reading, metric reading, cadence.
std::vector<std::string> allRuleIds() {
    std::vector<std::string> ids = theory::voiceRuleIds();
    for (const auto& id : theory::metricVoiceRuleIds()) ids.push_back(id);
    ids.push_back(kCadenceRule);
    return ids;
}

Result<std::vector<std::string>> selectedRules(const Json& p) {
    const std::vector<std::string> all = allRuleIds();
    const std::string text = p.isString() ? p.asString() : std::string("all");
    if (text == "all") return all;
    std::set<std::string> chosen;
    std::stringstream ss(text);
    for (std::string id; std::getline(ss, id, ',');) {
        if (std::find(all.begin(), all.end(), id) == all.end())
            return Result<std::vector<std::string>>::fail("studio.usage.rules", "unknown rule id '" + id + "'; give all or ids of the vl.*, metric.voice.* or cad.type rules");
        chosen.insert(id);
    }
    std::vector<std::string> out;  // canonical order, no duplicates
    for (const auto& id : all)
        if (chosen.count(id)) out.push_back(id);
    return out;
}

Result<Json> cmdTheoryCheck(Invocation& inv) {
    auto rules = selectedRules(inv.params["rules"]);
    if (!rules.ok()) return Result<Json>(rules.error());
    auto song = songOf(inv);
    if (!song.ok()) return Result<Json>(song.error());
    const Composition& c = song.value();

    std::vector<std::string> vl, metric;
    bool cadence = false;
    for (const auto& id : rules.value()) {
        if (id == kCadenceRule) cadence = true;
        else if (id.rfind("metric.voice.", 0) == 0) metric.push_back(id);
        else vl.push_back(id);
    }

    bool findings = false;
    Json families = Json::object();
    if (!vl.empty()) {
        auto passage = theory::voicedPassageFromComposition(c);
        if (!passage.ok()) {
            families["voice"] = errorJson(passage.error());
        } else {
            theory::VoiceCheckOptions o;
            o.rules = vl;
            auto report = theory::checkVoiceLeading(passage.value(), o);
            if (!report.ok()) {
                families["voice"] = errorJson(report.error());
            } else {
                findings = findings || !report->findings.empty();
                families["voice"] = theory::reportToJson(report.value());
            }
        }
    }
    if (!metric.empty()) {
        theory::MetricReport r = theory::checkVoiceLeadingMetric(c);
        const std::set<std::string> keep(metric.begin(), metric.end());
        r.findings.erase(std::remove_if(r.findings.begin(), r.findings.end(), [&](const theory::MetricFinding& f) { return !keep.count(f.ruleId); }),
                         r.findings.end());
        findings = findings || !r.findings.empty();
        families["metric"] = theory::reportToJson(r);
    }
    if (cadence) {
        auto r = theory::checkCadences(c);
        if (!r.ok()) {
            families["cadence"] = errorJson(r.error());
        } else {
            findings = findings || !r->realised.findings.empty() || !r->chordMap.findings.empty();
            families["cadence"] = theory::toJson(r.value());
        }
    }

    Json ids = Json::array();
    for (const auto& id : rules.value()) ids.push(id);
    Json j = Json::object();
    j["schema"] = kCheckSchema;
    j["rules"] = ids;
    j["families"] = families;
    j["outcome"] = findings ? "findings" : "clean";
    return j;
}

Result<Json> cmdTheoryKey(Invocation& inv) {
    Json opts = Json::object();
    if (inv.params["mode"].isString()) opts["mode"] = inv.params["mode"].asString();
    if (inv.params["profile"].isString()) opts["profile"] = inv.params["profile"].asString();
    if (inv.params["bass_weight"].isString()) {
        const std::string s = inv.params["bass_weight"].asString();
        char* end = nullptr;
        const double w = s.empty() ? 0.0 : std::strtod(s.c_str(), &end);
        if (s.empty() || end != s.c_str() + s.size() || !std::isfinite(w))
            return Result<Json>::fail("key.invalid_option", "bass_weight must be a finite number greater than 0 (got '" + s + "')");
        opts["bass_weight"] = w;
    }
    auto o = analysis::keyOptionsFromJson(opts);
    if (!o.ok()) return Result<Json>(o.error());
    auto song = songOf(inv);
    if (!song.ok()) return Result<Json>(song.error());
    auto r = analysis::estimateKeyWith(song.value(), o.value());
    if (!r.ok()) return Result<Json>(r.error());
    Json j = Json::object();
    j["schema"] = kKeySchema;
    j["options"] = opts;
    j["key"] = analysis::toJson(r.value());
    j["outcome"] = r->defined ? "defined" : "undefined";
    return j;
}

bool isVoiceTrack(const Track& t) {
    return t.channel != kPercussionChannel && t.role != TrackRole::Drums && t.role != TrackRole::Percussion && !t.notes.empty();
}

// mg.theory.notes/1 from the song (spec FR-006); plain JSON, the bytes are canonical (sorted keys).
Json noteList(const Composition& c, const std::string& passageId) {
    Json voices = Json::array();
    Tick lastEnd = 0;
    int rank = 0;
    for (const auto& t : c.tracks) {
        if (!isVoiceTrack(t)) continue;
        std::vector<const Note*> ns;
        for (const auto& n : t.notes) ns.push_back(&n);
        std::sort(ns.begin(), ns.end(), [](const Note* a, const Note* b) { return a->start != b->start ? a->start < b->start : a->pitch < b->pitch; });
        Json notes = Json::array();
        for (const Note* n : ns) {
            Json nj = Json::object();
            nj["tick"] = Json(static_cast<std::int64_t>(n->start));
            nj["dur"] = Json(static_cast<std::int64_t>(n->duration));
            nj["pitch"] = Json(static_cast<std::int64_t>(n->pitch));
            notes.push(nj);
            lastEnd = std::max(lastEnd, n->start + n->duration);
        }
        Json range = Json::array();
        range.push(Json(static_cast<std::int64_t>(0)));
        range.push(Json(static_cast<std::int64_t>(127)));
        Json v = Json::object();
        v["name"] = t.name;
        v["rank"] = Json(static_cast<std::int64_t>(rank++));
        v["profile"] = "song.track";
        v["range"] = range;
        v["notes"] = notes;
        voices.push(v);
    }
    const MeterChange m = c.timeMap.meterAtBar(0);
    const Tick barLen = c.timeMap.ticksPerBar(0);
    Json meter = Json::array();
    meter.push(Json(static_cast<std::int64_t>(m.numerator)));
    meter.push(Json(static_cast<std::int64_t>(m.denominator)));

    Json chords = Json::array();
    std::vector<ChordEvent> cs = c.chords;
    std::sort(cs.begin(), cs.end(), [](const ChordEvent& a, const ChordEvent& b) { return a.start < b.start; });
    for (const auto& ch : cs) {
        Json pcs = Json::array();
        for (int pc : ch.pitchClasses) pcs.push(Json(static_cast<std::int64_t>(pc)));
        Json cj = Json::object();
        cj["tick"] = Json(static_cast<std::int64_t>(ch.start));
        cj["dur"] = Json(static_cast<std::int64_t>(ch.duration));
        cj["roman"] = ch.roman;
        cj["symbol"] = ch.symbol;
        cj["root_pc"] = Json(static_cast<std::int64_t>(ch.root));
        cj["pcs"] = pcs;
        cj["bass_pc"] = Json(static_cast<std::int64_t>(ch.bass < 0 ? ch.root : ch.bass));
        cj["seventh_pc"] = ch.pitchClasses.size() >= 4 ? Json(static_cast<std::int64_t>(ch.pitchClasses[3])) : Json();
        chords.push(cj);
    }

    Json notCarried = Json::array();
    if (chords.size() == 0) notCarried.push("chords");
    if (!c.keyDeclared) notCarried.push("key");
    notCarried.push("phrase_ends");
    notCarried.push("profile");
    notCarried.push("range");

    Json j = Json::object();
    j["schema"] = "mg.theory.notes/1";
    j["passage_id"] = passageId;
    j["ppq"] = Json(static_cast<std::int64_t>(c.timeMap.ppq()));
    j["meter"] = meter;
    j["bars"] = Json(static_cast<std::int64_t>(barLen > 0 ? (lastEnd + barLen - 1) / barLen : 0));
    j["voices"] = voices;
    j["chords"] = chords;
    j["phrase_ends"] = Json::array();
    if (c.keyDeclared) {
        Json k = Json::object();
        k["tonic_pc"] = Json(static_cast<std::int64_t>(c.key.tonic));
        k["mode"] = c.key.scale;
        j["key"] = k;
    } else {
        j["key"] = Json();
    }
    j["not_carried"] = notCarried;
    return j;
}

Result<Json> cmdTheoryExportNotes(Invocation& inv) {
    auto song = songOf(inv);
    if (!song.ok()) return Result<Json>(song.error());
    const std::string id = inv.params["passage_id"].isString() ? inv.params["passage_id"].asString() : song->title;
    Json notes = noteList(song.value(), id);
    Json j = Json::object();
    j["notes"] = notes;
    if (inv.params["out"].isString()) {
        auto written = inv.writeOutput(inv.params["out"].asString(), notes.dump() + "\n", "json");
        if (!written.ok()) return Result<Json>(written.error());
        j["output"] = written.value();
    }
    return j;
}

// ---------------- catalog ----------------
CatalogInfo checkCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is checked (--project)"},
        "rules": {"type": "string", "minLength": 1, "maxLength": 4096,
                  "description": "all (default) or comma-separated rule ids: the eight vl.* ids, the six metric.voice.* ids, cad.type"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "rules", "families", "outcome"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.theory_check/1"]},
        "rules": {"type": "array", "items": {"type": "string"}},
        "families": {"type": "object", "description": "voice (mg.theory.voice_report/1), metric (mg.theory.metric_report/1), cadence (both cadence modes); a family is {error: {code, message}} when its checker refuses; families with no selected rule are omitted"},
        "outcome": {"type": "string", "enum": ["findings", "clean"]}}})json");
    c.outcomes = {"findings", "clean"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "theory", "check", "--input", "{song}", "--rules", "all", "--json"}, 0,
                   "every theory checker's report for the song (voice, metric, cadence)"},
                  {{"studio", "theory", "check", "--input", "{song}", "--rules", "vl.parallel_fifths,cad.type", "--json"}, 0,
                   "only the parallel-fifths rule and the cadence checker"},
                  {{"studio", "theory", "check", "--input", "{song}", "--rules", "vl.no_such_rule", "--json"}, 2,
                   "an unknown rule id is refused with studio.usage.rules"}};
    return c;
}

CatalogInfo keyCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"},
        "mode": {"type": "string", "minLength": 1, "maxLength": 32, "description": "shipped (default) | notes_only"},
        "profile": {"type": "string", "minLength": 1, "maxLength": 32, "description": "kk (default) | temperley (as is refused until MG-876)"},
        "bass_weight": {"type": "string", "minLength": 1, "maxLength": 32, "description": "multiplier of bass-role notes, a number > 0 (default 2)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "options", "key", "outcome"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.theory_key/1"]},
        "options": {"type": "object", "description": "the options as given (mode, profile, bass_weight)"},
        "key": {"type": "object", "description": "the key module's canonical result (MG-736)"},
        "outcome": {"type": "string", "enum": ["defined", "undefined"]}}})json");
    c.outcomes = {"defined", "undefined"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "theory", "key", "--input", "{song}", "--mode", "notes_only", "--profile", "temperley", "--json"}, 0,
                   "the key estimated from the notes only with the Temperley profile"},
                  {{"studio", "theory", "key", "--input", "{song}", "--profile", "as", "--json"}, 2,
                   "the as profile is not verified (MG-876) and is refused with key.unknown_option"},
                  {{"studio", "theory", "key", "--input", "{song}", "--bass-weight", "0", "--json"}, 2,
                   "a bass weight that is not a number > 0 is refused with key.invalid_option"}};
    return c;
}

CatalogInfo exportCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is exported (--project)"},
        "passage_id": {"type": "string", "minLength": 1, "maxLength": 256, "description": "passage id written to the note list (default: the song title)"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "also write the note list (canonical JSON, final LF) to this file"},
        "overwrite": {"type": "boolean", "description": "replace an existing --out file"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["notes"], "properties": {
        "notes": {"type": "object", "required": ["schema", "passage_id", "ppq", "meter", "bars", "voices", "chords", "phrase_ends", "not_carried"],
            "description": "mg.theory.notes/1 plus not_carried (fields the song does not carry, left empty or null); key is {tonic_pc, mode} or null",
            "properties": {
            "schema": {"type": "string", "enum": ["mg.theory.notes/1"]}, "passage_id": {"type": "string"},
            "ppq": {"type": "integer", "minimum": 1}, "meter": {"type": "array", "items": {"type": "integer"}},
            "bars": {"type": "integer", "minimum": 0},
            "voices": {"type": "array", "items": {"type": "object", "description": "name, rank, profile, range, notes [{tick, dur, pitch}]"}},
            "chords": {"type": "array", "items": {"type": "object", "description": "tick, dur, roman, symbol, root_pc, pcs, bass_pc, seventh_pc"}},
            "phrase_ends": {"type": "array", "items": {"type": "integer"}},
            "not_carried": {"type": "array", "items": {"type": "string"}}}},
        "output": {"type": "object", "description": "with --out: {format, bytes, sha256, written}"}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "theory", "export-notes", "--input", "{song}", "--passage-id", "p1", "--json"}, 0,
                   "the song's plain note list (mg.theory.notes/1) for the reference checkers"},
                  {{"studio", "theory", "export-notes", "--input", "{song}", "--out", "{outdir}/notes.json", "--json"}, 0,
                   "also writes the note list to a file"}};
    return c;
}

}  // namespace

void addTheoryCommands(Registry& r) {
    CommandRow check{"theory check", "theory checker reports for the song (--rules all|<id>,...; voice, metric, cadence)", nullptr, false,
                     {0, 1, 2, 3, 4, 5, 7}, cmdTheoryCheck};
    check.catalog = checkCatalog();
    r.add(std::move(check));
    CommandRow key{"theory key", "key estimate with a chosen mode, profile and bass weight (MG-736 key module)", nullptr, false,
                   {0, 1, 2, 3, 4, 5, 7}, cmdTheoryKey};
    key.catalog = keyCatalog();
    r.add(std::move(key));
    CommandRow ex{"theory export-notes", "the song as the plain note list mg.theory.notes/1 (--passage-id, --out FILE)", nullptr, false,
                  {0, 1, 2, 3, 4, 5, 7}, cmdTheoryExportNotes};
    ex.catalog = exportCatalog();
    r.add(std::move(ex));
}

}  // namespace mg::studio
