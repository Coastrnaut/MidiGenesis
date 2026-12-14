// MG-3572: `studio chart parity <manifest.tsv> --out <table.tsv> [--overwrite]`: rebuild every song of a manifest from
// its effective MG Chart source and compare it with the delivered MIDI by the canonical listing mid-canon/1
// (include/midigenesis/mgl/chart_parity.h). The verdict is result.outcome (match | mismatch) with exit 0; an unreadable
// manifest is studio.io.chart (3), a malformed one studio.parse.chart (4), a holdout path
// studio.refused.chart.holdout_path (7), an existing --out without --overwrite studio.output.exists (7).
// Offline: no provider, no network; writes only the table. Contract: specs/3572-mg-3572-chart-parity/contracts/.
// Registration (addChartCommands in studio_core.h / studio_commands.cpp) is the integration lane's (BUILD-1000).
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/midi/smf_canon.h"
#include "midigenesis/mgl/chart_parity.h"

namespace mg::studio {

namespace {

constexpr const char* kParitySchema = "mg.chart.parity/1";

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

std::optional<Error> holdout(const std::string& path) {
    if (path.empty()) return std::nullopt;
    auto g = analysis::corpus::holdoutGuard(path);
    if (!g.ok()) return Error{"studio.refused.chart.holdout_path", g.error().message};
    return std::nullopt;
}

Result<Json> cmdParity(Invocation& inv) {
    using R = Result<Json>;
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() != 1 || !args.asArray()[0].isString())
        return R::fail("studio.usage.chart", "give exactly one manifest: studio chart parity <manifest.tsv> --out <table.tsv>");
    if (!inv.params["out"].isString() || inv.params["out"].asString().empty())
        return R::fail("studio.usage.chart", "--out <table.tsv> is required: the parity table is always written to a file");
    const std::string manifest = args.asArray()[0].asString();
    const std::string out = inv.params["out"].asString();
    for (const auto& p : {manifest, out})
        if (auto e = holdout(p)) return R(*e);
    auto rows = chart::readManifest(manifest);
    if (!rows.ok()) {
        if (rows.error().code == "chart.parity.manifest_io") return R::fail("studio.io.chart", rows.error().message);
        return R::fail("studio.parse.chart", rows.error().message);
    }
    for (const auto& r : rows.value())
        for (const auto& p : {r.rawReply, r.effectiveSource, r.deliveredMidi})
            if (auto e = holdout(p)) return R(*e);
    const auto run = chart::runParity(rows.value());
    auto w = inv.writeOutput(out, chart::tableText(run), "tsv");
    if (!w.ok()) return R(w.error());
    Json j = Json::object();
    j["schema"] = kParitySchema;
    j["canon"] = midi::canon::kCanonRules;
    j["outcome"] = run.matched == static_cast<int>(run.rows.size()) ? "match" : "mismatch";
    j["rows"] = Json(static_cast<std::int64_t>(run.rows.size()));
    j["matched"] = Json(static_cast<std::int64_t>(run.matched));
    j["mismatched"] = Json(static_cast<std::int64_t>(run.mismatched));
    j["failed"] = Json(static_cast<std::int64_t>(run.failed));
    j["table"] = pathToUtf8(pathFromUtf8(out).filename());
    j["written"] = w.value();
    return j;
}

CatalogInfo parityCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "the manifest (tab-separated: id, dialect, raw_reply, effective_source, delivered_midi[, build_date])"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the parity table to write (tab-separated, one row per song)"},
        "overwrite": {"type": "boolean", "description": "replace an existing --out file"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "canon", "outcome", "rows", "matched", "mismatched", "failed", "table"], "properties": {
        "schema": {"type": "string", "enum": ["mg.chart.parity/1"]}, "canon": {"type": "string", "enum": ["mid-canon/1"]},
        "outcome": {"type": "string", "enum": ["match", "mismatch"]},
        "rows": {"type": "integer", "minimum": 0}, "matched": {"type": "integer", "minimum": 0}, "mismatched": {"type": "integer", "minimum": 0},
        "failed": {"type": "integer", "minimum": 0}, "table": {"type": "string"}, "written": {"type": "object"}}})json");
    c.outcomes = {"match", "mismatch"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "chart", "parity", "{outdir}/manifest.tsv", "--json"}, 2, "without --out is studio.usage.chart"},
                  {{"studio", "chart", "parity", "{outdir}/none.tsv", "--out", "{outdir}/parity.tsv", "--json"}, 3, "a missing manifest is studio.io.chart"}};
    return c;
}

}  // namespace

// Declared here until the integration lane adds it to studio_core.h beside addCorpusCommands.
void addChartCommands(Registry& r);

void addChartCommands(Registry& r) {
    CommandRow parity{"chart parity",
                      "rebuild each song of a manifest from its effective MG Chart source and compare it with the delivered MIDI (canonical listing mid-canon/1); outcome match | mismatch",
                      nullptr, false, {0, 1, 2, 3, 4, 7}, cmdParity};
    parity.catalog = parityCatalog();
    parity.songOptional = true;
    r.add(std::move(parity));
}

}  // namespace mg::studio
