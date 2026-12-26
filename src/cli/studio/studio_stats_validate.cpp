// MG-905 (Round 7 G7b): `studio stats validate`, the MG-721 validation of every VALIDATED_METHODS id with the C++
// functions, the optional coverage simulation, and the re-bound validated-methods document
// (include/midigenesis/analysis/experiment_stats.h). Writes only the files named by --out and --record-out.
// Contract: specs/905-mg-905-studio-stats-validate-and-rebind/contracts/stats-validate.md. Qt-free.
#include <filesystem>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string>

#include "studio_core.h"
#include "studio_stats_shared.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/project.h"

namespace mg::studio {

namespace {

using namespace stats_shared;

bool writeLf(const std::string& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << text;
    return static_cast<bool>(out.flush());
}

Result<Json> cmdValidate(Invocation& inv) {
    auto merged = mergeData(inv.params);
    if (!merged.ok()) return merged;
    const Json p = merged.value();
    static const std::set<std::string> known = {"reference_dir", "record", "simulate", "record_out", "out"};
    for (const auto& [k, v] : p.asObject())
        if (!known.count(k)) return usage("unknown param '" + k + "'");
    for (const char* k : {"reference_dir", "record", "record_out", "out"})
        if (p.contains(k) && !(p[k].isString() && !p[k].asString().empty())) return usage(std::string(k) + " must be a path");
    if (p.contains("simulate") && !p["simulate"].isBool()) return usage("simulate must be true or false");
    const bool simulate = p.contains("simulate") && p["simulate"].asBool();
    if (p.contains("record_out") && !simulate) return usage("record_out (--record-out) needs --simulate");
    const std::string referenceDir = p.contains("reference_dir") ? p["reference_dir"].asString() : "tests/r6/stats/reference";
    const std::string recordPath = p.contains("record") ? p["record"].asString() : "tests/r6/stats/cluster_bootstrap_coverage.json";
    std::error_code ec;
    if (!std::filesystem::is_directory(referenceDir, ec))
        return Result<Json>::fail("studio.usage.data", "reference directory " + std::filesystem::path(referenceDir).filename().generic_string() + " cannot be read");
    // MG-4755: an older file is replaced (the document is made to be made again), a file that this run reads is not.
    const std::string out = p.contains("out") ? p["out"].asString() : "", recordOut = p.contains("record_out") ? p["record_out"].asString() : "";
    if (!outputClash({{"--out", out}, {"--record-out", recordOut}}, {{"--record", simulate ? "" : recordPath}}).empty())
        return usage("--out, --record-out and the --record file must be different files; nothing was written");
    for (const auto& file : existingFiles({out, recordOut}))
        if (insideFolder(file, referenceDir)) return usage("--out and --record-out must not replace a file of --reference-dir; nothing was written");
    try {
        Json record;
        if (simulate) {
            record = xstats::runSimulation();
        } else if (std::filesystem::is_regular_file(recordPath, ec)) {  // stats.py: no record file -> None
            std::string text;
            if (!readFileBytes(recordPath, text)) return Result<Json>::fail("studio.usage.data", "the coverage record cannot be read");
            auto parsed = Json::parse(text);
            if (!parsed.ok()) return Result<Json>::fail("studio.usage.data", "the coverage record is not JSON");
            record = parsed.value();
        }
        const Json doc = xstats::validatedMethodsDocument(referenceDir, record);
        Json written = Json::array();
        if (simulate && p.contains("record_out")) {
            if (!writeLf(recordOut, xstats::pyJsonDumps(record, 1) + "\n"))
                return Result<Json>::fail("studio.usage.data", "cannot write the coverage record " + std::filesystem::path(recordOut).filename().generic_string());
            written.push(std::filesystem::path(recordOut).filename().generic_string());
        }
        if (p.contains("out")) {
            if (!writeLf(out, xstats::pyJsonDumps(doc, 2) + "\n"))
                return Result<Json>::fail("studio.usage.data", "cannot write the document " + std::filesystem::path(out).filename().generic_string());
            written.push(std::filesystem::path(out).filename().generic_string());
        }
        std::int64_t validated = 0, failed = 0;
        for (const auto& [id, row] : doc["methods"].asObject()) (row["status"].asString() == "validated" ? validated : failed) += 1;
        Json r = Json::object();
        r["schema"] = "mg.stats.validate/1";
        r["document"] = doc;
        r["simulated"] = simulate;
        r["record"] = simulate ? record : Json();
        r["written"] = written;
        r["validated"] = validated;
        r["failed"] = failed;
        return r;
    } catch (const std::exception& e) {
        return Result<Json>::fail("studio.stats.oracle_error", e.what());
    }
}

CatalogInfo validateCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "data": {"type": "string", "description": "JSON object file with the same params; its keys fill the ones not given inline"},
        "reference_dir": {"type": "string", "description": "--reference-dir DIR: the MG-721 reference files, default tests/r6/stats/reference (read only)"},
        "record": {"type": "string", "description": "--record FILE: the coverage record, default tests/r6/stats/cluster_bootstrap_coverage.json (read only; no file means no record, as stats.py)"},
        "simulate": {"type": "boolean", "description": "--simulate: re-run the full coverage simulation (4 threads, 16 cells x 1000 replications)"},
        "record_out": {"type": "string", "description": "--record-out FILE: write the simulated record (indent 1, LF); only with --simulate"},
        "out": {"type": "string", "description": "--out FILE: write the validated-methods document (indent 2, LF)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "document", "simulated", "written", "validated", "failed"],
        "description": "Keys outside the schema subset: record (the simulated coverage record, or null without --simulate).",
        "properties": {
        "schema": {"type": "string", "enum": ["mg.stats.validate/1"]},
        "document": {"type": "object", "description": "mg.stats.validated_methods/1: methods {id: {status, function (C++), command, oracle (stats.py), reference, cases, failures}}, deviations, notes"},
        "simulated": {"type": "boolean"},
        "written": {"type": "array", "items": {"type": "string"}, "description": "file names (without folders) of the files written"},
        "validated": {"type": "integer"},
        "failed": {"type": "integer"}}})js");
    c.sideEffect = "write";
    c.baseRevision = "none";
    c.examples = {{{"studio", "stats", "validate", "--reference-dir", "{outdir}/no-such-folder", "--json"}, 2,
                   "an unreadable reference folder is refused (run from the repository root, the defaults validate the 20 ids)"},
                  {{"studio", "stats", "validate", "--record-out", "x.json", "--json"}, 2, "--record-out needs --simulate"}};
    return c;
}

}  // namespace

void addStatsValidateCommand(Registry& r) {
    CommandRow v{"stats validate", "validate every stats method id against its reference file with the C++ functions and write the re-bound document (no song needed)",
                 nullptr, false, {0, 1, 2}, cmdValidate};
    v.catalog = validateCatalog();
    v.songOptional = true;
    r.add(std::move(v));
}

}  // namespace mg::studio
