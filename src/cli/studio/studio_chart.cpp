// MG-3572: `studio chart parity <manifest.tsv> --out <table.tsv> [--overwrite]`: rebuild every song of a manifest from
// its effective MG Chart source and compare it with the delivered MIDI by the canonical listing mid-canon/1
// (include/midigenesis/mgl/chart_parity.h). The verdict is result.outcome (match | mismatch) with exit 0; an unreadable
// manifest is studio.io.chart (3), a malformed one studio.parse.chart (4), a holdout path
// studio.refused.chart.holdout_path (7), an existing --out without --overwrite studio.output.exists (7).
// Offline: no provider, no network; writes only the table. Contract: specs/3572-mg-3572-chart-parity/contracts/.
// MG-3574: `studio chart manifest <industrial|funk> <delivered-dir> <replies-dir> --out <manifest.tsv>` and
// `studio chart corpus <manifest.tsv>... --out <table.tsv>` (contracts in specs/3574-mg-3574-chart-corpus/contracts/).
// Registered by addChartCommands (studio_core.h, studio_commands.cpp).
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/midi/smf_canon.h"
#include "midigenesis/mgl/chart_corpus.h"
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
    j["outcome"] = chart::parityAllMatched(run) ? "match" : "mismatch";
    j["rows"] = Json(static_cast<std::int64_t>(run.rows.size()));
    j["matched"] = Json(static_cast<std::int64_t>(run.matched));
    j["mismatched"] = Json(static_cast<std::int64_t>(run.mismatched));
    j["failed"] = Json(static_cast<std::int64_t>(run.failed));
    j["table"] = pathToUtf8(pathFromUtf8(out).filename());
    j["written"] = w.value();
    return j;
}

Json totalsJson(const chart::CorpusTotals& t) {
    Json j = Json::object();
    j["songs"] = Json(static_cast<std::int64_t>(t.songs));
    j["matched"] = Json(static_cast<std::int64_t>(t.matched));
    j["mismatched"] = Json(static_cast<std::int64_t>(t.mismatched));
    j["failed"] = Json(static_cast<std::int64_t>(t.failed));
    j["raw_first_pass_yes"] = Json(static_cast<std::int64_t>(t.rawFirstPassYes));
    Json d = Json::object();  // where each row's build date came from (FR-005)
    d["status"] = Json(static_cast<std::int64_t>(t.dateFromStatus));
    d["delivered"] = Json(static_cast<std::int64_t>(t.dateFromDelivered));
    d["none"] = Json(static_cast<std::int64_t>(t.dateFromNone));
    j["build_date_from"] = std::move(d);
    return j;
}

bool outGiven(Invocation& inv) { return inv.params["out"].isString() && !inv.params["out"].asString().empty(); }

Result<Json> cmdManifest(Invocation& inv) {
    using R = Result<Json>;
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() != 3)
        return R::fail("studio.usage.chart", "studio chart manifest <industrial|funk> <delivered-dir> <replies-dir> --out <manifest.tsv> [--status <status.tsv>]");
    for (const auto& a : args.asArray())
        if (!a.isString() || a.asString().empty()) return R::fail("studio.usage.chart", "the three arguments are non-empty words");
    if (!outGiven(inv)) return R::fail("studio.usage.chart", "--out <manifest.tsv> is required");
    const std::string dialect = args.asArray()[0].asString(), delivered = args.asArray()[1].asString(),
                      replies = args.asArray()[2].asString(), out = inv.params["out"].asString();
    const std::string status = inv.params["status"].isString() ? inv.params["status"].asString() : std::string();
    for (const auto& p : {delivered, replies, out, status})
        if (auto e = holdout(p)) return R(*e);
    auto scan = chart::scanCorpus(dialect, delivered, replies);
    if (!scan.ok()) {
        if (scan.error().code == "chart.corpus.dialect") return R::fail("studio.usage.chart", scan.error().message);
        return R::fail("studio.io.chart", scan.error().message);
    }
    for (const auto& r : scan.value().rows)
        for (const auto& p : {r.row.rawReply, r.row.effectiveSource, r.row.deliveredMidi})
            if (auto e = holdout(p)) return R(*e);
    // Reads the status file and the delivered files only now (FR-005, FR-010).
    if (auto st = chart::fillBuildDates(scan.value(), status); !st.ok()) return R::fail("studio.io.chart", st.error().message);
    Json dateFrom = Json::object();
    for (const char* k : {"status", "delivered", "none"}) dateFrom[k] = Json(std::int64_t{0});
    for (const auto& r : scan.value().rows)
        dateFrom[r.buildDateFrom] = Json(dateFrom[r.buildDateFrom].asInt() + 1);
    auto w = inv.writeOutput(out, chart::manifestText(scan.value()), "tsv");
    if (!w.ok()) return R(w.error());
    Json skipped = Json::array();
    for (const auto& s : scan.value().skipped) {
        Json o = Json::object();
        o["folder"] = s.folder;
        o["reason"] = s.reason;
        skipped.push(std::move(o));
    }
    Json j = Json::object();
    j["schema"] = "mg.chart.manifest/1";
    j["dialect"] = dialect;
    j["rows"] = Json(static_cast<std::int64_t>(scan.value().rows.size()));
    j["skipped"] = std::move(skipped);
    j["build_date_from"] = std::move(dateFrom);
    j["manifest"] = pathToUtf8(pathFromUtf8(out).filename());
    j["written"] = w.value();
    return j;
}

Result<Json> cmdCorpus(Invocation& inv) {
    using R = Result<Json>;
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() < 1)
        return R::fail("studio.usage.chart", "studio chart corpus <manifest.tsv> [<manifest.tsv> ...] --out <table.tsv>");
    for (const auto& a : args.asArray())
        if (!a.isString() || a.asString().empty()) return R::fail("studio.usage.chart", "each manifest is a non-empty path");
    if (!outGiven(inv)) return R::fail("studio.usage.chart", "--out <table.tsv> is required: the corpus table is always written to a file");
    const std::string out = inv.params["out"].asString();
    if (auto e = holdout(out)) return R(*e);
    for (const auto& a : args.asArray())
        if (auto e = holdout(a.asString())) return R(*e);
    std::vector<chart::CorpusManifestRow> rows;
    for (const auto& a : args.asArray()) {
        auto part = chart::readCorpusManifest(a.asString());
        if (!part.ok()) {
            if (part.error().code == "chart.parity.manifest_io") return R::fail("studio.io.chart", part.error().message);
            return R::fail("studio.parse.chart", part.error().message);
        }
        for (auto& r : part.value()) rows.push_back(std::move(r));
    }
    for (const auto& r : rows)  // every path of every row is checked before any song is read
        for (const auto& p : {r.row.rawReply, r.row.effectiveSource, r.row.deliveredMidi})
            if (auto e = holdout(p)) return R(*e);
    const auto run = chart::runCorpus(rows);
    auto w = inv.writeOutput(out, chart::corpusTableText(run), "tsv");
    if (!w.ok()) return R(w.error());
    Json totals = Json::object();
    totals["industrial"] = totalsJson(run.industrial);
    totals["funk"] = totalsJson(run.funk);
    totals["all"] = totalsJson(run.all);
    Json j = Json::object();
    j["schema"] = "mg.chart.corpus/1";
    j["canon"] = midi::canon::kCanonRules;
    j["outcome"] = chart::corpusAllMatched(run) ? "match" : "mismatch";
    j["totals"] = std::move(totals);
    j["table"] = pathToUtf8(pathFromUtf8(out).filename());
    j["written"] = w.value();
    return j;
}

CatalogInfo manifestCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 3, "maxItems": 3, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "dialect (industrial | funk), the delivered songs folder, the factory's replies folder"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the manifest to write"},
        "status": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "funk: the factory's status.tsv, read for each song's build date"},
        "overwrite": {"type": "boolean", "description": "replace an existing --out file"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "dialect", "rows", "skipped", "manifest"], "properties": {
        "schema": {"type": "string", "enum": ["mg.chart.manifest/1"]}, "dialect": {"type": "string", "enum": ["industrial", "funk"]},
        "rows": {"type": "integer", "minimum": 0},
        "skipped": {"type": "array", "items": {"type": "object", "required": ["folder", "reason"], "properties": {"folder": {"type": "string"}, "reason": {"type": "string"}}}},
        "build_date_from": {"type": "object"}, "manifest": {"type": "string"}, "written": {"type": "object"}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "chart", "manifest", "industrial", "{outdir}", "{outdir}", "--json"}, 2, "without --out is studio.usage.chart"},
                  {{"studio", "chart", "manifest", "industrial", "{outdir}/none", "{outdir}", "--out", "{outdir}/m.tsv", "--json"}, 3, "a missing delivered folder is studio.io.chart"}};
    return c;
}

CatalogInfo corpusCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 16, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "one or more manifests written by studio chart manifest"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the corpus table to write"},
        "overwrite": {"type": "boolean", "description": "replace an existing --out file"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "canon", "outcome", "totals", "table"], "properties": {
        "schema": {"type": "string", "enum": ["mg.chart.corpus/1"]}, "canon": {"type": "string", "enum": ["mid-canon/1"]},
        "outcome": {"type": "string", "enum": ["match", "mismatch"]},
        "totals": {"type": "object", "required": ["industrial", "funk", "all"], "description": "each: songs, matched, mismatched, failed, raw_first_pass_yes and build_date_from counts",
            "properties": {"industrial": {"type": "object"}, "funk": {"type": "object"}, "all": {"type": "object"}}}, "table": {"type": "string"}, "written": {"type": "object"}}})json");
    c.outcomes = {"match", "mismatch"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "chart", "corpus", "{outdir}/manifest.tsv", "--json"}, 2, "without --out is studio.usage.chart"},
                  {{"studio", "chart", "corpus", "{outdir}/none.tsv", "--out", "{outdir}/corpus.tsv", "--json"}, 3, "a missing manifest is studio.io.chart"}};
    return c;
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

void addChartCommands(Registry& r) {
    CommandRow parity{"chart parity",
                      "rebuild each song of a manifest from its effective MG Chart source and compare it with the delivered MIDI (canonical listing mid-canon/1); outcome match | mismatch",
                      nullptr, false, {0, 1, 2, 3, 4, 7}, cmdParity};
    parity.catalog = parityCatalog();
    parity.songOptional = true;
    r.add(std::move(parity));
    CommandRow manifest{"chart manifest",
                        "write the MG Chart corpus manifest of one dialect from its delivered song folders and the factory's reply folders",
                        nullptr, false, {0, 1, 2, 3, 7}, cmdManifest};
    manifest.catalog = manifestCatalog();
    manifest.songOptional = true;
    r.add(std::move(manifest));
    CommandRow corpus{"chart corpus",
                      "run MG Chart parity over one or more corpus manifests and report the raw first pass separately; outcome match | mismatch",
                      nullptr, false, {0, 1, 2, 3, 4, 7}, cmdCorpus};
    corpus.catalog = corpusCatalog();
    corpus.songOptional = true;
    r.add(std::move(corpus));
}

}  // namespace mg::studio
