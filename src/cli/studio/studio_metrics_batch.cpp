// `studio metrics batch --list LIST --all --out TABLE [--lead-lane-from MAP] [--jobs N] [--overwrite]` (MG-3703): every
// registered metric of many song files in one run, written as one tab-separated table (analysis::metricsBatchTable). The
// values are exactly those of `midigenesis analyze FILE --all [--melody-track NAME]`; this command only reports. Needs no
// song. Offline: no provider, no network. Contract: specs/3703-mg-3703-studio-metrics-batch/contracts/cli.md. Exit codes:
// 0 written (rows may have failed), 2 usage (studio.usage.metrics_batch), 3 (studio.io.list, studio.io.output),
// 5 (studio.validation.list), 7 (studio.output.exists).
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

namespace mg::studio {

namespace {

namespace fs = std::filesystem;

Result<std::string> readText(const std::string& path, const char* what) {
    std::ifstream f(pathFromUtf8(path), std::ios::binary);
    if (!f) return Result<std::string>::fail("studio.io.list", std::string("cannot read the ") + what + " " + path);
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
    // Refuse an existing table before the (long) scoring; writeOutput checks again when it writes.
    if (fs::exists(pathFromUtf8(p["out"].asString()), ec) && !p["overwrite"].asBool())
        return Result<Json>::fail("studio.output.exists", "the output file already exists and was not changed; pass --overwrite to replace it");
    const auto rows = analysis::scoreBatch(entries.value(), leads, jobs);
    const std::string scorer = analysis::metricsBatchScorerSha256();
    auto written = inv.writeOutput(p["out"].asString(), analysis::metricsBatchTable(rows, scorer), "tsv");
    if (!written.ok()) return written;
    std::uint64_t scored = 0;
    for (const auto& r : rows) scored += r.ok() ? 1 : 0;
    Json j = Json::object();
    j["schema"] = analysis::kMetricsBatchSummarySchema;
    j["rows"] = Json(static_cast<std::uint64_t>(rows.size()));
    j["scored"] = Json(scored);
    j["failed"] = Json(static_cast<std::uint64_t>(rows.size()) - scored);
    j["metric_count"] = Json(static_cast<std::uint64_t>(analysis::metricRegistry().size()));
    j["scorer_sha256"] = scorer;
    j["source_commit"] = thisBuild().sourceCommit;
    j["jobs"] = Json(static_cast<std::int64_t>(jobs));
    j["out"] = written.value();
    j["interpretation"] = "diagnostic values, not quality judgements";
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
        "overwrite": {"type": "boolean", "description": "replace an existing table"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "rows", "scored", "failed", "metric_count", "scorer_sha256", "source_commit", "jobs", "out", "interpretation"],
        "description": "mg.metrics_batch.summary.v1: the table's row counts, its scorer digest and the written file",
        "properties": {
        "schema": {"type": "string", "enum": ["mg.metrics_batch.summary.v1"]},
        "rows": {"type": "integer", "minimum": 1}, "scored": {"type": "integer", "minimum": 0}, "failed": {"type": "integer", "minimum": 0},
        "metric_count": {"type": "integer", "minimum": 1}, "scorer_sha256": {"type": "string"}, "source_commit": {"type": "string"},
        "jobs": {"type": "integer", "minimum": 1}, "out": {"type": "object"},
        "interpretation": {"type": "string", "enum": ["diagnostic values, not quality judgements"]}}})json");
    c.sideEffect = "read";  // reads the listed files; writes only the --out table
    c.baseRevision = "none";
    c.examples = {{{"studio", "metrics", "batch", "--list", "{song}", "--out", "{outdir}/table.tsv", "--json"}, 2,
                   "without --all the command is refused with studio.usage.metrics_batch (the table always holds every registered metric)"},
                  {{"studio", "metrics", "batch", "--all", "--out", "{outdir}/table.tsv", "--json"}, 2,
                   "without --list the command is refused with studio.usage.metrics_batch"}};
    return c;
}

}  // namespace

void addMetricsBatchCommand(Registry& r) {
    CommandRow row{"metrics batch", "every registered metric of many song files as one table (analyze --all values; no song needed)", nullptr, false,
                   {0, 1, 2, 3, 5, 7}, cmdMetricsBatch};
    row.catalog = metricsBatchCatalog();
    row.songOptional = true;
    row.valueOptions = {"list", "lead-lane-from", "jobs"};
    r.add(std::move(row));
}

}  // namespace mg::studio
