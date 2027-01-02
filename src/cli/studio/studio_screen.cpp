// MG-669 (R6-008): `studio screen --references MANIFEST.json [--threshold X] (--score FILE | --input FILE | --project
// DIR)` (studio family mg.studio.cli/1). Runs the shipped near-literal screen (MG-085 screenOriginality, through the
// mg_core report builder midigenesis/analysis/originality_screen.h that the MCP tool score.screen and the bundle export
// also use) against the reference sources the manifest lists, each with its label and declared provenance. The verdict
// (hit | clear) goes in result.outcome with exit 0. Offline, read-only, writes nothing; files are named by last path
// component and sha256 only. Contract: specs/669-mg-669-originality-screen-as-a-product-command/contracts/screen.md.
// Qt-free.
#include <algorithm>
#include <charconv>
#include <filesystem>
#include <set>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/analysis/screen_alerts.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/screen_reference.h"

namespace mg::studio {

namespace {

constexpr std::size_t kMaxManifestBytes = 1024u * 1024u;

Result<double> thresholdOf(const Json& p) {
    if (p.isNull()) return analysis::kScreenDefaultThreshold;
    const std::string s = p.asString();
    double v = 0;
    const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (ec != std::errc() || end != s.data() + s.size() || !(v > 0.0 && v <= 1.0))
        return Result<double>::fail("studio.usage.threshold", "--threshold must be a number greater than 0 and at most 1");
    return v;
}

struct Loaded {
    std::vector<analysis::ScreenSource> sources;
    std::vector<analysis::ScreenSource> background;  // MG-1242
    Json identity;  // the manifest {file, sha256}
};

// One list of manifest entries {label, provenance, file} (sources, or the MG-1242 background), files relative to `base`.
// MG-3807: a source may also state its version and who approved it.
Result<std::vector<analysis::ScreenSource>> loadEntries(const Json& list, const std::filesystem::path& base, const std::string& kind) {
    namespace fs = std::filesystem;
    using R = Result<std::vector<analysis::ScreenSource>>;
    std::vector<analysis::ScreenSource> out;
    for (const auto& e : list.asArray()) {
        if (!e.isObject() || !e["label"].isString() || !e["provenance"].isString() || !e["file"].isString())
            return R::fail("studio.parse.references", "every " + kind + " needs string fields label, provenance and file");
        analysis::ScreenSource s;
        for (const auto& [k, v] : e.asObject()) {
            if (k == "label" || k == "provenance" || k == "file") continue;
            if (kind != "source" || (k != "version" && k != "approved_by"))
                return R::fail("studio.parse.references", "unknown " + kind + " field '" + k + "'");
            if (!v.isString() || v.asString().empty())
                return R::fail("studio.parse.references", "the source field '" + k + "' must be a text that is not empty");
            (k == "version" ? s.version : s.approvedBy) = v.asString();
        }
        s.label = e["label"].asString();
        s.provenance = e["provenance"].asString();
        fs::path file = pathFromUtf8(e["file"].asString());
        if (file.is_relative()) file = base / file;
        const std::string filePath = pathToUtf8(file);
        auto read = ws::readScreenReference(filePath);  // MG-3808: the same reader as the studio's page "Originality"
        if (!read.ok()) {
            const std::string message = kind + " '" + s.label + "': " + read.error().message;
            if (read.error().code == ws::kReferenceFormatError) return R::fail("studio.usage.input_format", message);
            if (read.error().code == ws::kReferenceReadError) return R::fail("studio.io.reference", message);
            return R::fail("studio.parse.reference", message);
        }
        s.identity = std::move(read->identity);
        s.lines = std::move(read->lines);
        s.score = std::move(read->score);
        out.push_back(std::move(s));
    }
    return out;
}

Result<Loaded> loadManifest(const std::string& path) {
    namespace fs = std::filesystem;
    auto t = readText(path, kMaxManifestBytes + 1);
    if (!t.ok()) return Result<Loaded>::fail("studio.io.references", "cannot read the references file: " + t.error().message);
    if (t.value().size() > kMaxManifestBytes) return Result<Loaded>::fail("studio.parse.references", "the references file is larger than 1024 KiB");
    auto j = Json::parse(t.value());
    if (!j.ok()) return Result<Loaded>::fail("studio.parse.references", "the references file is not valid JSON: " + j.error().message);
    const Json& m = j.value();
    if (!m.isObject() || m["schema"].asString() != analysis::kScreenReferencesSchema)
        return Result<Loaded>::fail("studio.parse.references", std::string("the references file must be an object with schema ") +
                                                                   analysis::kScreenReferencesSchema);
    for (const auto& [k, v] : m.asObject())
        if (k != "schema" && k != "sources" && k != "background") return Result<Loaded>::fail("studio.parse.references", "unknown field '" + k + "' in the references file");
    if (!m["sources"].isArray() || m["sources"].size() == 0 || m["sources"].size() > analysis::kMaxScreenSources)
        return Result<Loaded>::fail("studio.usage.references", "the references file must list 1 to " + std::to_string(analysis::kMaxScreenSources) + " sources");

    Loaded out;
    out.identity = Json::object();
    const fs::path manifestPath = pathFromUtf8(path);
    out.identity["file"] = pathToUtf8(manifestPath.filename());
    out.identity["sha256"] = sha256Hex(t.value());
    const fs::path base = manifestPath.parent_path();
    auto sources = loadEntries(m["sources"], base, "source");
    if (!sources.ok()) return Result<Loaded>(sources.error());
    out.sources = std::move(sources).take();
    if (m.contains("background")) {  // MG-1242: optional background corpus for the commonness-weighted overlap
        if (!m["background"].isArray()) return Result<Loaded>::fail("studio.parse.references", "background must be an array");
        if (m["background"].size() > analysis::kMaxScreenSources)
            return Result<Loaded>::fail("studio.usage.references", "the references file may list at most " + std::to_string(analysis::kMaxScreenSources) +
                                                                        " background pieces");
        auto bg = loadEntries(m["background"], base, "background");
        if (!bg.ok()) return Result<Loaded>(bg.error());
        out.background = std::move(bg).take();
    }
    return out;
}

// MG-2304: a comma-separated list as written ("" is one empty name, which the engine refuses).
std::vector<std::string> commaList(const std::string& s) {
    std::vector<std::string> out;
    std::size_t from = 0;
    for (;;) {
        const auto at = s.find(',', from);
        out.push_back(s.substr(from, at == std::string::npos ? std::string::npos : at - from));
        if (at == std::string::npos) return out;
        from = at + 1;
    }
}

Result<Json> cmdScreen(Invocation& inv) {
    const Json& refs = inv.params["references"];
    if (!refs.isString() || refs.asString().empty())
        return Result<Json>::fail("studio.usage.references", "name the reference sources: studio screen --references REFS.json --score SONG");
    auto threshold = thresholdOf(inv.params["threshold"]);
    if (!threshold.ok()) return Result<Json>(threshold.error());
    analysis::ScreenOptions options;
    if (!inv.params["mode"].isNull()) {  // MG-1241
        const auto mode = analysis::screenModeFromName(inv.params["mode"].asString());
        if (!mode) return Result<Json>::fail("studio.usage.mode", "--mode must be top, all_voice or combined");
        options.mode = *mode;
    }
    if (auto s = readScreenChoice(inv.params, options); !s.ok()) return Result<Json>(s.error());
    if (inv.params["bars"].isString()) {  // MG-2634: FIRST-LAST, 1-based and inclusive
        const std::string b = inv.params["bars"].asString();
        const auto dash = b.find('-');
        const auto digits = [](const std::string& s) { return !s.empty() && s.size() <= 6 && std::all_of(s.begin(), s.end(), [](char ch) { return ch >= '0' && ch <= '9'; }); };
        const std::string first = dash == std::string::npos ? "" : b.substr(0, dash), last = dash == std::string::npos ? "" : b.substr(dash + 1);
        if (!digits(first) || !digits(last) || std::stoi(first) < 1 || std::stoi(last) < std::stoi(first))
            return Result<Json>::fail("studio.usage.bars", "--bars must be FIRST-LAST, 1-based, with the first bar not after the last (for example 9-12)");
        options.firstBar = std::stoi(first);
        options.lastBar = std::stoi(last);
    }
    options.uncertainty = inv.params["uncertainty"].asBool(false);  // MG-2634
    options.compareDetectors = inv.params["compare_detectors"].asBool(false);  // MG-2634
    auto loaded = loadManifest(refs.asString());
    if (!loaded.ok()) return Result<Json>(loaded.error());
    options.background = loaded->background;

    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<Json>(snap.error());
    auto report = analysis::originalityScreenJson(snap->envelope.score, loaded->sources, threshold.value(), !inv.params["threshold"].isNull(),
                                                 options);
    if (!report.ok()) return Result<Json>::fail("studio.validation.source", "[" + report.error().code + "] " + report.error().message);
    Json j = std::move(report).take();
    Json inputs = Json::object();
    inputs["references"] = loaded->identity;
    j["inputs"] = std::move(inputs);
    if (inv.params["alerts"].asBool()) {  // MG-3348: one alert per hit, opt-in so the default output is unchanged
        auto alerts = analysis::screenAlertsJson(j, "studio screen");
        if (!alerts.ok()) return Result<Json>::fail("studio.validation.source", "[" + alerts.error().code + "] " + alerts.error().message);
        j["alerts"] = std::move(alerts).take();
    }
    return j;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

CatalogInfo screenCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": ["references"], "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is screened (--project)"},
        "references": {"type": "string", "minLength": 1, "maxLength": 4096,
                       "description": "references manifest (midigenesis.screen_references/1): sources [{label, provenance, file}], optional background [{label, provenance, file}]"},
        "threshold": {"type": "string", "minLength": 1, "maxLength": 16, "pattern": "^[0-9.]+$",
                      "description": "hit threshold in (0, 1]; default 0.35 (uncalibrated until E04)"},
        "alerts": {"type": "boolean", "description": "MG-3348: add alerts (mg.screen.alerts/1): one per hit, naming both passages, the feature, the reference set, the threshold and the stage"},
        "mode": {"type": "string", "minLength": 1, "maxLength": 16,
                 "description": "top (default: the top-line screen), all_voice (also interval and contour over every voice line) or combined (all tracks read together; a hit needs a passage of the stated minimum span)"},
        "tracks": {"type": "string", "maxLength": 4224, "description": "MG-2304: screen only these song tracks, comma-separated (exact names, 1..32, unique); the references stay whole"},
        "features": {"type": "string", "maxLength": 64, "description": "MG-2304, all_voice only: the representations to compare, comma-separated: interval, contour, onset (unique)"},
        "record_reference_set": {"type": "boolean", "description": "MG-2417: add reference_set: the sources sorted by label with provenance and version, one sha256 digest over them, the threshold and its status"},
        "bars": {"type": "string", "minLength": 1, "maxLength": 16, "description": "MG-2634: screen only the notes that start in bars FIRST-LAST (1-based, inclusive), with --tracks if given; the report names the scope"},
        "uncertainty": {"type": "boolean", "description": "MG-2634: add the 95% Wilson interval (rate, low, high, level, rule) to every published error rate"},
        "compare_detectors": {"type": "boolean", "description": "MG-2634: add detector_comparison: per reference, every subsystem's own verdict (match, no_match, unknown, not_applicable) and whether they conflict"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "kind", "statement", "disclaimer", "detector", "threshold",
        "outcome", "max_overlap", "song_lines", "sources", "matches", "inputs", "mode", "weighting", "run_rule"], "properties": {
        "alerts": {"type": "object", "description": "with --alerts (MG-3348): schema mg.screen.alerts/1, stage, reference_set {count, sources [{label, provenance}]}, threshold {value, status}, statement, count, alerts [{source, song_passage, reference_passage, passage_reason, features, reference_set, threshold, stage, text}]"},
        "run_rule": {"type": "object", "description": "absolute shared-run rule: min_notes, min_beats, exact, rule, version; every match carries shared_run {notes, beats} and run_hit, and passage {located, song and reference spans: track, start_tick, end_tick, bars [first, last]} or {located false, reason}"},
        "weighting": {"type": "object", "description": "status (weighted | absent), rule, pieces, background, or reason when absent"},
        "mode": {"type": "string", "enum": ["top", "all_voice", "combined"]},
        "outcome_rule": {"type": "string", "description": "combined: when the outcome is a hit"},
        "spans": {"type": "object", "description": "combined: version, lines, minimum {notes, beats, pitches}, tolerance, entries [{source, song and reference places: tracks, voice, start_tick, end_tick, bars [first, last]; notes_equal, notes_changed, transposition, beats}], dropped, short_matches, longest_short"},
        "local_summary": {"type": "array", "items": {"type": "object", "description": "combined (MG-3382): one per reference: source, global {value, threshold, threshold_status, note without top-line rows}, status (local_under_global, global_and_local, global_only or no_local_match), maximum_run {notes_equal, notes_changed, beats, song_bars, reference_bars} when a passage was found, places, total_equal_notes, places_listed [{song_bars, reference_bars, notes_equal}], places_dropped, statement"}},
        "within_song_reuse": {"type": "object", "description": "combined: note, entries [{first, again: places; notes_equal, notes_changed, transposition, beats}], dropped; never a hit"},
        "baseline": {"type": "object", "description": "combined: piano-roll similarity for comparison: name, version, rule, status, entries [{source, similarity, transposition, offset_beats}]; never changes the outcome"},
        "representations": {"type": "array", "items": {"type": "object", "description": "all_voice: source, representation, rhythm, transposition, n, version, voices, known, reference_size, shared, containment, hit"}},
        "representation_hits": {"type": "array", "items": {"type": "string"}},
        "schema": {"type": "string", "enum": ["midigenesis.originality_screen/1"]},
        "kind": {"type": "string", "enum": ["near_literal_screen"]},
        "statement": {"type": "string"},
        "disclaimer": {"type": "string"},
        "error_rates": {"type": "object", "description": "how often this mode erred on planted synthetic pairs, not on real music: detector {name, version, outcome_rules}, mode, basis, threshold, threshold_matches, false_hits {count, of, meaning}, misses {count, of, meaning}, adjudication"},
        "detector": {"type": "object", "description": "name, version, n, unit, symbols, transposition, transposition_rule"},
        "threshold": {"type": "object", "description": "value, status (uncalibrated | caller_set), rule, note"},
        "outcome": {"type": "string", "enum": ["hit", "clear", "not_all_compared", "not_compared", "not_screened"]},
        "left_out": {"type": "array", "items": {"type": "object", "description": "MG-5009, only when a reference could not be compared: source, reason (song_no_pitched_notes, reference_no_pitched_notes, song_too_short, reference_too_short or no_common_rule), text"}},
        "max_overlap": {"type": "number"},
        "song_lines": {"type": "array", "items": {"type": "object"}},
        "sources": {"type": "array", "items": {"type": "object", "description": "label, provenance, version, version_source (stated or content), approval (own_work or approved), approved_by, file, sha256, lines"}},
        "matches": {"type": "array", "items": {"type": "object", "description": "source, provenance, reference_track, track, overlap, hit, weighted_overlap (with a background), classification (with a background, MG-3383): {label common_pattern, near_copy or no_hit, common_share, sources [{label, sequences}], sources_dropped, rule}; it changes no hit"}},
        "inputs": {"type": "object", "description": "references: {file, sha256}"},
        "restricted_to": {"type": "object", "description": "MG-2304, only with --tracks or --features: tracks [names as given], features [names as given]"},
        "detector_comparison": {"type": "object", "description": "MG-2634, only with --compare-detectors: statement, entries [{source, verdicts [{subsystem, detector, version, score, verdict, rule, reason}], conflict, match_side, no_match_side}]"},
        "scope": {"type": "object", "description": "MG-2634, only with --bars: tracks [names as given, empty = all], bars [first, last], reason when no screened note starts in them (outcome not_screened)"},
        "reference_set": {"type": "object", "description": "MG-2417, only with --record-reference-set: count, sources [{label, provenance, version}] sorted by label, digest sha256:<hex>, threshold, threshold_status"}}})js");
    c.outcomes = {"hit", "clear", "not_all_compared", "not_compared", "not_screened"};
    c.sideEffect = "read";  // reads the song and the reference files; writes nothing
    c.examples = {{{"studio", "screen", "--references", "{song}", "--score", "{song}", "--json"}, 4,
                   "a song file is not a references manifest (studio.parse.references)"},
                  {{"studio", "screen", "--score", "{song}", "--json"}, 2, "without --references the command is refused with studio.usage.params"}};
    return c;
}

}  // namespace

Status readScreenChoice(const Json& params, analysis::ScreenOptions& options) {
    options.recordReferenceSet = params["record_reference_set"].asBool(false);  // MG-2417
    if (params["tracks"].isString()) options.tracks = commaList(params["tracks"].asString());  // MG-2304
    if (params["features"].isString())
        for (const auto& name : commaList(params["features"].asString())) {
            const auto f = analysis::simReprFromName(name);
            if (!f) return Status::fail("studio.validation.source", "[screen.features] unknown feature '" + name + "': use interval, contour or onset");
            options.features.push_back(*f);
        }
    return okStatus();
}

Result<std::vector<analysis::ScreenSource>> loadScreenReferences(const std::string& path) {
    auto loaded = loadManifest(path);
    if (!loaded.ok()) return Result<std::vector<analysis::ScreenSource>>(loaded.error());
    return std::move(loaded).take().sources;
}

void addScreenCommand(Registry& r) {
    CommandRow row{"screen", "near-literal originality screen against labelled reference sources, not a judgement of overlap risk or merit (--references FILE [--threshold X] [--mode top|all_voice|combined] [--tracks NAMES] [--bars FIRST-LAST] [--uncertainty] [--compare-detectors] --score FILE)",
                   nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdScreen};
    row.catalog = screenCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
