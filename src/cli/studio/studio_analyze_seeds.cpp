// MG-667 (R6-005): `studio analyze seeds --spec PLAN --n N` (studio family mg.studio.cli/1). Realises the MGL plan with
// seeds 1..N and reports the seed variance of every registered metric through the one registry report engine
// (midigenesis/analysis/registry_report.h). Offline, writes nothing. Contract:
// docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md. Qt-free.
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/workspace/legacy_import.h"

namespace mg::studio {

namespace {

// --n as a decimal string or a JSON integer, 1..kMaxSeedVarianceN.
Result<int> seedCount(const Json& n) {
    const std::string msg = "--n must be a whole number from 1 to " + std::to_string(analysis::kMaxSeedVarianceN);
    if (n.isInt()) {
        const auto v = n.asInt();
        if (v < 1 || v > analysis::kMaxSeedVarianceN) return Result<int>::fail("studio.usage.n", msg);
        return static_cast<int>(v);
    }
    if (!n.isString()) return Result<int>::fail("studio.usage.n", msg + " (missing)");
    const std::string s = n.asString();
    if (s.empty() || s.size() > 3) return Result<int>::fail("studio.usage.n", msg);
    int v = 0;
    for (char ch : s) {
        if (ch < '0' || ch > '9') return Result<int>::fail("studio.usage.n", msg);
        v = v * 10 + (ch - '0');
    }
    if (v < 1 || v > analysis::kMaxSeedVarianceN) return Result<int>::fail("studio.usage.n", msg);
    return v;
}

Result<Json> cmdAnalyzeSeeds(Invocation& inv) {
    const Json& specParam = inv.params["spec"];
    if (!specParam.isString() || specParam.asString().empty())
        return Result<Json>::fail("studio.usage.spec", "name the generator spec: studio analyze seeds --spec PLAN.mgl --n N");
    const std::string spec = specParam.asString();
    auto n = seedCount(inv.params["n"]);
    if (!n.ok()) return Result<Json>(n.error());
    const auto fmt = ws::legacyFormatForPath(spec);
    if (!fmt || *fmt != ws::LegacyFormat::Mgl)
        return Result<Json>::fail("studio.usage.spec_format", "--spec must be an MGL plan (.mgl or .json); MIDI and project files carry no seed");

    std::string sourceSha;
    std::string fileName;
    Json swapsBySeed = Json::array();  // MG-4278: only the seeds with a swap, so the pinned answers stay as they are
    auto realise = [&](std::uint64_t seed) -> Result<analysis::SeedRealisation> {
        auto read = ws::readLegacy(spec, ws::LegacyFormat::Mgl, seed);
        if (!read.ok()) return Result<analysis::SeedRealisation>(read.error());
        sourceSha = read->sourceSha256;
        fileName = read->fileName;
        if (!read->engineSwaps.empty()) {
            Json entry = Json::object();
            entry["seed"] = Json(seed);
            gen::addEngineSwapList(entry, read->engineSwaps);
            swapsBySeed.push(entry);
        }
        return analysis::SeedRealisation{read->envelope.score, read->scoreHash};
    };
    auto v = analysis::seedVariance(realise, n.value());
    if (!v.ok()) return Result<Json>(v.error());
    Json j = analysis::seedVarianceToJson(v.value());
    Json s = Json::object();
    s["file"] = fileName;  // last path component only, never a directory
    s["sha256"] = sourceSha;
    j["spec"] = s;
    if (swapsBySeed.size() > 0) j["engine_swaps_by_seed"] = swapsBySeed;
    return j;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

// Catalog record (MG-684 convention): closed params schema, result schema, side effect, examples.
CatalogInfo analyzeSeedsCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": ["n", "spec"], "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head the envelope reports"},
        "n": {"type": "string", "minLength": 1, "maxLength": 3, "pattern": "^[0-9]+$",
              "description": "number of seeds as a decimal string, 1..100 (seeds 1..N)"},
        "spec": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "generator spec: an MGL plan (.mgl or .json)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "interpretation", "spec", "seeds", "realisations", "bootstrap",
        "registry_size", "metric_count", "metrics"], "properties": {
        "schema": {"type": "string", "enum": ["mg.analyze_seeds.v1"]},
        "interpretation": {"type": "string"},
        "spec": {"type": "object", "required": ["file", "sha256"], "properties": {"file": {"type": "string"}, "sha256": {"type": "string"}}},
        "seeds": {"type": "array", "items": {"type": "integer", "minimum": 1}},
        "realisations": {"type": "array", "items": {"type": "object", "required": ["seed", "score_hash"], "properties": {
            "seed": {"type": "integer"}, "score_hash": {"type": "string"}}}},
        "bootstrap": {"type": "object", "required": ["seed", "resamples", "level", "quantile", "statistic"], "properties": {
            "seed": {"type": "integer"}, "resamples": {"type": "integer", "minimum": 1}, "level": {"type": "number"},
            "quantile": {"type": "string"}, "statistic": {"type": "string"}}},
        "registry_size": {"type": "integer", "minimum": 0},
        "metric_count": {"type": "integer", "minimum": 0},
        "engine_swaps_by_seed": {"type": "array", "items": {"type": "object"}, "description": "only seeds in which another engine than the asked one played, or none: seed and engine_swaps (track, section, bars, asked and played engine, reason); every seed was looked at, so a seed that is missing here, or a missing field, means no swap"},
        "metrics": {"type": "array", "items": {"type": "object", "required": ["id", "family", "kind", "evidence_status", "known", "unknown", "unknown_all"],
            "description": "also mean, sd, ci_low, ci_high: a number, or null when absent (never 0 for an unknown)", "properties": {
            "id": {"type": "string"}, "family": {"type": "string"}, "kind": {"type": "string"},
            "evidence_status": {"type": "string", "enum": ["checked", "literature-only", "unchecked"]},
            "known": {"type": "integer", "minimum": 0}, "unknown": {"type": "integer", "minimum": 0},
            "unknown_all": {"type": "boolean"}}}}}})js");
    c.sideEffect = "read";  // reads the spec file only; writes nothing
    c.examples = {{{"studio", "analyze", "seeds", "--spec", "{song}", "--n", "2", "--json"}, 0,
                   "seed variance of every registered metric over seeds 1 and 2 of an MGL plan"},
                  {{"studio", "analyze", "seeds", "--spec", "{song}", "--n", "0", "--json"}, 2, "N outside 1..100 is a usage error"}};
    return c;
}

}  // namespace

void addAnalyzeSeedsCommand(Registry& r) {
    CommandRow row{"analyze seeds", "seed variance of every registered metric over seeds 1..N of an MGL plan (--spec FILE --n N)", nullptr,
                   false, {0, 1, 2, 3, 4, 5}, cmdAnalyzeSeeds};
    row.catalog = analyzeSeedsCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
