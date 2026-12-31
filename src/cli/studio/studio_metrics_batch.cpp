// `studio metrics batch --list LIST --all --out TABLE [--lead-lane-from MAP] [--jobs N] [--overwrite]` (MG-3703): every
// registered metric of many song files in one run, written as one tab-separated table (analysis::metricsBatchTable). The
// values are exactly those of `midigenesis analyze FILE --all [--melody-track NAME]`; this command only reports. Needs no
// song. Offline: no provider, no network. Contract: specs/3703-mg-3703-studio-metrics-batch/contracts/cli.md. Exit codes:
// 0 written (rows may have failed), 2 usage (studio.usage.metrics_batch), 3 (studio.io.list, studio.io.output),
// 5 (studio.validation.list), 7 (studio.output.exists).
// MG-3708 part mode: `--part drums [--drum-map MAP] [--window-bars N]` scores only the drum part (channel 10 or a
// Drums/Percussion track), optionally with a drum-note map and in N-bar windows (analysis::metricsBatchPartTable);
// contract specs/3708-mg-3708-groove-drum-reference/contracts/batch-part-mode.md. Adds studio.io.drum_map (3) and
// studio.validation.drum_map (5). Without the three options the command is MG-3703 byte for byte.
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/metrics_batch.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/paths.h"

namespace mg::studio {

namespace {

namespace fs = std::filesystem;

Result<std::string> readText(const std::string& path, const char* what, const char* code = "studio.io.list") {
    std::ifstream f(pathFromUtf8(path), std::ios::binary);
    if (!f) return Result<std::string>::fail(code, std::string("cannot read the ") + what + " " + path);
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}

Result<Json> cmdMetricsBatch(Invocation& inv) {
    const Json& p = inv.params;
    auto usage = [](const std::string& why) { return Result<Json>::fail("studio.usage.metrics_batch", why); };
    if (!p["all"].asBool()) return usage("give --all: the table holds every registered metric, as analyze --all");
    if (!p["list"].isString() || p["list"].asString().empty()) return usage("give --list LIST (one song file per line)");
    if (!p["out"].isString() || p["out"].asString().empty()) return usage("give --out TABLE.tsv");
    int jobs = 1;
    if (p.contains("jobs")) {
        const std::string j = p["jobs"].isString() ? p["jobs"].asString() : p["jobs"].dump();
        const bool digits = !j.empty() && j.size() <= 2 && j.find_first_not_of("0123456789") == std::string::npos;
        jobs = digits ? std::stoi(j) : 0;
        if (jobs < 1 || jobs > analysis::kMetricsBatchMaxJobs) return usage("--jobs takes a whole number from 1 to 16");
    }
    // MG-3708 part mode options (checked before any file is read).
    const bool partMode = p.contains("part");
    analysis::PartOptions part;
    if (partMode) {
        if (!p["part"].isString() || p["part"].asString() != "drums") return usage("--part takes the value drums (the only part)");
        if (p["lead_lane_from"].isString()) return usage("--part drums scores the drum part; it cannot take --lead-lane-from");
        part.drums = true;
    }
    if (p.contains("window_bars")) {
        if (!partMode) return usage("--window-bars needs --part drums");
        const std::string w = p["window_bars"].isString() ? p["window_bars"].asString() : p["window_bars"].dump();
        const bool digits = !w.empty() && w.size() <= 2 && w.find_first_not_of("0123456789") == std::string::npos;
        const int bars = digits ? std::stoi(w) : 0;
        if (bars < 1 || bars > analysis::kMetricsBatchMaxWindowBars) return usage("--window-bars takes a whole number from 1 to 64");
        part.windowBars = bars;
    }
    if (p.contains("drum_map") && !partMode) return usage("--drum-map needs --part drums");
    const std::string listPath = p["list"].asString();
    auto listText = readText(listPath, "list");
    if (!listText.ok()) return Result<Json>::fail(listText.error().code, listText.error().message);
    std::error_code ec;
    const fs::path listFolder = fs::absolute(pathFromUtf8(listPath), ec).parent_path();
    auto entries = analysis::parseBatchList(listText.value(), listFolder);
    if (!entries.ok()) return Result<Json>::fail("studio.validation.list", entries.error().message);
    std::map<std::string, std::string> leads;
    if (p["lead_lane_from"].isString()) {
        auto mapText = readText(p["lead_lane_from"].asString(), "lead map");
        if (!mapText.ok()) return Result<Json>::fail(mapText.error().code, mapText.error().message);
        auto map = analysis::parseLeadMap(mapText.value(), entries.value());
        if (!map.ok()) return Result<Json>::fail("studio.validation.list", map.error().message);
        leads = std::move(map).take();
    }
    if (p["drum_map"].isString()) {
        auto mapText = readText(p["drum_map"].asString(), "drum map", "studio.io.drum_map");
        if (!mapText.ok()) return Result<Json>::fail(mapText.error().code, mapText.error().message);
        auto map = analysis::parseDrumMap(mapText.value());
        if (!map.ok()) return Result<Json>::fail("studio.validation.drum_map", map.error().message);
        part.map = std::move(map).take();
    }
    const bool coverage = p["coverage"].isString();  // MG-2998
    // Another spelling, letter case or link of one file counts too. Asked before keepInputs, which would call the one an input of the other.
    if (coverage && isSameFile(pathFromUtf8(p["coverage"].asString()), pathFromUtf8(p["out"].asString())))
        return usage("--coverage and --out name the same file; give two files");
    for (const auto& e : entries.value()) inv.alsoReads.push_back(pathToUtf8(e.path));
    inv.outputOptions.insert("coverage");  // written here; `range gate` reads a file under this name
    if (auto kept = inv.keepInputs({p["out"].asString(), p["coverage"].asString()}); !kept.ok()) return kept.error();  // MG-4917
    // Refuse an existing table before the (long) scoring; writeOutput checks again when it writes.
    if (fs::exists(pathFromUtf8(p["out"].asString()), ec) && !p["overwrite"].asBool())
        return Result<Json>::fail("studio.output.exists", "the output file already exists and was not changed; pass --overwrite to replace it");
    // MG-2998: the coverage report is refused the same way, before scoring.
    if (coverage && fs::exists(pathFromUtf8(p["coverage"].asString()), ec) && !p["overwrite"].asBool())
        return Result<Json>::fail("studio.output.exists", "the coverage file already exists and was not changed; pass --overwrite to replace it");
    const std::string scorer = analysis::metricsBatchScorerSha256();
    std::uint64_t rowCount = 0, scored = 0, partial = 0;
    std::string table;
    std::string coverageText;  // MG-2998
    Json leadStates;           // MG-3044
    if (partMode) {
        const auto files = analysis::scoreBatchPart(entries.value(), part, jobs);
        for (const auto& f : files) {
            partial += f.partialWindowsSkipped;
            for (const auto& r : f.rows) {
                ++rowCount;
                scored += r.row.ok() ? 1 : 0;
            }
        }
        table = analysis::metricsBatchPartTable(files, scorer);
        if (coverage) {
            std::vector<const analysis::BatchRow*> ptrs;
            for (const auto& f : files)
                for (const auto& r : f.rows) ptrs.push_back(&r.row);
            coverageText = analysis::metricsBatchCoverageText(analysis::metricsBatchCoverage(ptrs), scorer, ptrs.size(),
                                                              part.windowBars ? "windows" : "songs", table);
        }
    } else {
        const auto rows = analysis::scoreBatch(entries.value(), leads, jobs);
        for (const auto& r : rows) scored += r.ok() ? 1 : 0;
        if (p["lead_lane_from"].isString()) {  // MG-3044: the lead-lookup state counts, only with a lead map
            Json states = Json::object();
            for (const auto& [state, count] : analysis::leadStateCounts(rows)) states[state] = Json(count);
            leadStates = states;
        }
        rowCount = rows.size();
        table = analysis::metricsBatchTable(rows, scorer);
        if (coverage) {
            std::vector<const analysis::BatchRow*> ptrs;
            for (const auto& r : rows) ptrs.push_back(&r);
            coverageText = analysis::metricsBatchCoverageText(analysis::metricsBatchCoverage(ptrs), scorer, ptrs.size(), "songs", table);
        }
    }
    // MG-2998: both places are checked before either file is written, then the coverage report is written first and a new one is taken back
    // when the table cannot be written. So a failed run that would make two new files leaves neither. A report that replaced an older one
    // (--overwrite) stays beside the older table; its table_sha256 then differs from that table and shows it.
    Result<Json> coverageWritten = Result<Json>(Json());
    const bool newCoverage = coverage && !inv.dryRun && !fs::exists(pathFromUtf8(p["coverage"].asString()), ec);
    if (coverage) {
        for (const char* key : {"coverage", "out"})
            if (auto place = inv.checkOutputPlace(p[key].asString(), true); !place.ok()) return Result<Json>(place.error());
        coverageWritten = inv.writeOutput(p["coverage"].asString(), coverageText, "tsv");
        if (!coverageWritten.ok()) return coverageWritten;
    }
    auto written = inv.writeOutput(p["out"].asString(), table, "tsv");
    if (!written.ok()) {
        if (newCoverage) fs::remove(pathFromUtf8(p["coverage"].asString()), ec);
        return written;
    }
    Json j = Json::object();
    j["schema"] = analysis::kMetricsBatchSummarySchema;
    j["rows"] = Json(rowCount);
    j["scored"] = Json(scored);
    j["failed"] = Json(rowCount - scored);
    j["metric_count"] = Json(static_cast<std::uint64_t>(analysis::metricRegistry().size()));
    j["scorer_sha256"] = scorer;
    j["source_commit"] = thisBuild().sourceCommit;
    j["jobs"] = Json(static_cast<std::int64_t>(jobs));
    j["out"] = written.value();
    j["interpretation"] = "diagnostic values, not quality judgements";
    if (leadStates.isObject()) j["lead_states"] = leadStates;  // MG-3044
    if (coverage) {  // MG-2998: only with --coverage
        j["coverage"] = coverageWritten.value();
        j["coverage_schema"] = analysis::kMetricsBatchCoverageSchema;
    }
    if (partMode) {  // MG-3708 (FR-007)
        j["part"] = "drums";
        // Absent rather than null: the catalogue's schema subset has one type per field.
        if (part.map) j["drum_map_sha256"] = part.map->sha256;
        if (part.windowBars) {
            j["window_bars"] = Json(static_cast<std::int64_t>(*part.windowBars));
            j["windows"] = Json(scored);
        }
        j["partial_windows_skipped"] = Json(partial);
    }
    return j;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

CatalogInfo metricsBatchCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "required": ["list", "all", "out"], "properties": {
        "list": {"type": "string", "minLength": 1, "maxLength": 4096,
                 "description": "text file naming one song file per line (the text before the first tab; # comments); relative paths from the list's folder"},
        "all": {"type": "boolean", "description": "every registered metric, as analyze --all (required)"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the table to write (tab-separated)"},
        "lead_lane_from": {"type": "string", "minLength": 1, "maxLength": 4096,
                           "description": "text file of FILE<TAB>TRACK NAME (or FILE<TAB>#INDEX) lines: the lead track of a listed file, as analyze --melody-track"},
        "jobs": {"type": "string", "pattern": "^[0-9]{1,2}$", "description": "threads, 1 to 16 (default 1); the table is the same for every value"},
        "part": {"type": "string", "enum": ["drums"], "description": "score only the drum part (channel 10 or a Drums/Percussion track); refuses lead_lane_from (MG-3708)"},
        "drum_map": {"type": "string", "minLength": 1, "maxLength": 4096,
                     "description": "with part: text file of FROM<TAB>TO drum pitch lines (TO empty or - drops the note); unlisted pitches kept"},
        "window_bars": {"type": "string", "pattern": "^[0-9]{1,2}$", "description": "with part: score non-overlapping windows of 1 to 64 bars, one row each; a trailing partial window is counted, not scored"},
        "coverage": {"type": "string", "minLength": 1, "maxLength": 4096,
                     "description": "also write the per-metric coverage report (mg.metrics_batch.coverage/1): eligible, missing and not-scored counts, the failure condition and the most frequent reason (MG-2998)"},
        "overwrite": {"type": "boolean", "description": "replace an existing table (and coverage report)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "rows", "scored", "failed", "metric_count", "scorer_sha256", "source_commit", "jobs", "out", "interpretation"],
        "description": "mg.metrics_batch.summary.v1: the table's row counts, its scorer digest and the written file",
        "properties": {
        "schema": {"type": "string", "enum": ["mg.metrics_batch.summary.v1"]},
        "rows": {"type": "integer", "minimum": 1}, "scored": {"type": "integer", "minimum": 0}, "failed": {"type": "integer", "minimum": 0},
        "metric_count": {"type": "integer", "minimum": 1}, "scorer_sha256": {"type": "string"}, "source_commit": {"type": "string"},
        "jobs": {"type": "integer", "minimum": 1}, "out": {"type": "object"},
        "interpretation": {"type": "string", "enum": ["diagnostic values, not quality judgements"]},
        "part": {"type": "string", "enum": ["drums"]}, "drum_map_sha256": {"type": "string"},
        "window_bars": {"type": "integer", "minimum": 1}, "windows": {"type": "integer", "minimum": 0},
        "partial_windows_skipped": {"type": "integer", "minimum": 0},
        "lead_states": {"type": "object", "description": "only with lead_lane_from: the lead-lookup state counts of the rows (MG-3044)",
                        "properties": {"mapped": {"type": "integer", "minimum": 0}, "missing": {"type": "integer", "minimum": 0},
                                       "no_match": {"type": "integer", "minimum": 0}, "invalid": {"type": "integer", "minimum": 0},
                                       "not_looked_up": {"type": "integer", "minimum": 0}}},
        "coverage": {"type": "object"}, "coverage_schema": {"type": "string", "enum": ["mg.metrics_batch.coverage/1"]}}})json");
    c.sideEffect = "read";  // reads the listed files; writes only the --out table
    c.baseRevision = "none";
    c.examples = {{{"studio", "metrics", "batch", "--list", "{song}", "--out", "{outdir}/table.tsv", "--json"}, 2,
                   "without --all the command is refused with studio.usage.metrics_batch (the table always holds every registered metric)"},
                  {{"studio", "metrics", "batch", "--all", "--out", "{outdir}/table.tsv", "--json"}, 2,
                   "without --list the command is refused with studio.usage.metrics_batch"},
                  {{"studio", "metrics", "batch", "--list", "{song}", "--all", "--out", "{outdir}/table.tsv", "--window-bars", "4", "--json"}, 2,
                   "--window-bars without --part drums is refused with studio.usage.metrics_batch"},
                  {{"studio", "metrics", "batch", "--list", "{song}", "--out", "{outdir}/table.tsv", "--coverage", "{outdir}/coverage.tsv", "--json"}, 2,
                   "--coverage without --all is refused with studio.usage.metrics_batch (MG-2998)"}};
    return c;
}

}  // namespace

void addMetricsBatchCommand(Registry& r) {
    CommandRow row{"metrics batch", "every registered metric of many song files as one table (analyze --all values; no song needed)", nullptr, false,
                   {0, 1, 2, 3, 5, 7}, cmdMetricsBatch};
    row.catalog = metricsBatchCatalog();
    row.songOptional = true;
    row.valueOptions = {"list", "lead-lane-from", "jobs", "part", "drum-map", "window-bars", "coverage"};
    r.add(std::move(row));
}

}  // namespace mg::studio
