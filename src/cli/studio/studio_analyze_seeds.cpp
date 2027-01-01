// MG-667 (R6-005): `studio analyze seeds --spec PLAN --n N` (studio family mg.studio.cli/1). Realises the MGL plan with
// seeds 1..N and reports the seed variance of every registered metric through the one registry report engine
// (midigenesis/analysis/registry_report.h). Offline, writes nothing. Contract:
// docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md. Qt-free.
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/analysis/seed_plan_distance.h"
#include "midigenesis/core/fs.h"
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

// MG-2309: --compare PLAN2[,PLAN3...], up to 7 other MGL plans; every check runs before any song is made.
constexpr std::size_t kMaxComparePlans = 7;

// The same file, however it is spelled: the same path text, or (for files that exist) the same file on disk.
bool samePlanFile(const std::string& a, const std::string& b) {
    const auto pa = pathFromUtf8(a), pb = pathFromUtf8(b);
    std::error_code ec;
    return pa.lexically_normal() == pb.lexically_normal() || (std::filesystem::equivalent(pa, pb, ec) && !ec);
}

Result<std::vector<std::string>> comparePlans(const Json& param, const std::string& spec, int n) {
    std::vector<std::string> plans;
    if (!param.isString() || param.asString().empty())
        return Result<std::vector<std::string>>::fail("studio.usage.compare", "--compare names other MGL plans, comma-separated");
    const std::string text = param.asString();
    std::size_t from = 0;
    while (true) {
        const auto comma = text.find(',', from);
        plans.push_back(text.substr(from, comma == std::string::npos ? std::string::npos : comma - from));
        if (comma == std::string::npos) break;
        from = comma + 1;
    }
    if (plans.size() > kMaxComparePlans)
        return Result<std::vector<std::string>>::fail("studio.usage.compare", "--compare takes at most 7 plans");
    for (const auto& p : plans) {
        if (p.empty()) return Result<std::vector<std::string>>::fail("studio.usage.compare", "--compare names an empty plan");
        const auto fmt = ws::legacyFormatForPath(p);
        if (!fmt || *fmt != ws::LegacyFormat::Mgl)
            return Result<std::vector<std::string>>::fail("studio.usage.spec_format",
                                                          "--compare plans must be MGL plans (.mgl or .json); MIDI and project files carry no seed");
    }
    for (std::size_t i = 0; i < plans.size(); ++i) {
        if (samePlanFile(plans[i], spec))
            return Result<std::vector<std::string>>::fail("studio.usage.compare", "--compare must not name the --spec plan");
        for (std::size_t k = 0; k < i; ++k)
            if (samePlanFile(plans[i], plans[k]))
                return Result<std::vector<std::string>>::fail("studio.usage.compare", "--compare names the same plan twice");
    }
    if ((plans.size() + 1) * static_cast<std::size_t>(n) > static_cast<std::size_t>(analysis::kMaxComparedSongs))
        return Result<std::vector<std::string>>::fail(
            "studio.usage.compare", "--compare takes at most " + std::to_string(analysis::kMaxComparedSongs) + " songs in all (plans x --n)");
    return plans;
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
    const bool comparing = inv.params.contains("compare");  // MG-2309
    std::vector<std::string> others;
    if (comparing) {
        auto c = comparePlans(inv.params["compare"], spec, n.value());
        if (!c.ok()) return Result<Json>(c.error());
        others = std::move(c.value());
    }

    std::string sourceSha;
    std::string fileName;
    std::vector<Composition> firstSongs;  // MG-2309: the first plan's songs, kept only when comparing
    Json swapsBySeed = Json::array();  // MG-4278: only the seeds with a swap, so the pinned answers stay as they are
    auto realise = [&](std::uint64_t seed) -> Result<analysis::SeedRealisation> {
        auto read = ws::readLegacy(spec, ws::LegacyFormat::Mgl, seed);
        if (!read.ok()) return Result<analysis::SeedRealisation>(read.error());
        sourceSha = read->sourceSha256;
        fileName = read->fileName;
        if (comparing) firstSongs.push_back(read->envelope.score);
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
    if (comparing) {  // MG-2309: every plan with the same seeds 1..N
        std::vector<analysis::PlanSongs> plans(1);
        plans[0].file = fileName;
        plans[0].sha256 = sourceSha;
        plans[0].songs = std::move(firstSongs);
        for (int seed = 1; seed <= n.value(); ++seed) plans[0].seeds.push_back(static_cast<std::uint64_t>(seed));
        for (const auto& path : others) {
            analysis::PlanSongs p;
            for (int seed = 1; seed <= n.value(); ++seed) {
                auto read = ws::readLegacy(path, ws::LegacyFormat::Mgl, static_cast<std::uint64_t>(seed));
                if (!read.ok()) return Result<Json>(read.error());
                p.file = read->fileName;
                p.sha256 = read->sourceSha256;
                p.seeds.push_back(static_cast<std::uint64_t>(seed));
                p.songs.push_back(read->envelope.score);
                if (!read->engineSwaps.empty()) {  // MG-4278: also for the other plans; `plan` says which
                    Json entry = Json::object();
                    entry["plan"] = read->fileName;
                    entry["seed"] = Json(static_cast<std::uint64_t>(seed));
                    gen::addEngineSwapList(entry, read->engineSwaps);
                    swapsBySeed.push(entry);
                }
            }
            plans.push_back(std::move(p));
        }
        auto cmp = analysis::seedPlanDistanceJson(plans);
        if (!cmp.ok()) return Result<Json>(cmp.error());
        j["distance_comparison"] = cmp.value();
    }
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
        "compare": {"type": "string", "minLength": 1, "maxLength": 32768, "description": "other MGL plans to compare, comma-separated, 1..7"},
        "n": {"type": "string", "minLength": 1, "maxLength": 3, "pattern": "^[0-9]+$",
              "description": "number of seeds as a decimal string, 1..100 (seeds 1..N)"},
        "spec": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "generator spec: an MGL plan (.mgl or .json)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "interpretation", "spec", "seeds", "realisations", "bootstrap",
        "registry_size", "metric_count", "metrics"], "properties": {
        "distance_comparison": {"type": "object", "description": "only with --compare: invariant fingerprint distances between songs of the same plan (between_seed) and of two plans (between_plan); every pair, a distance of null is unknown and never in a mean",
            "required": ["distance", "version", "unit_steps", "voices", "statement", "seeds", "plans", "pairs", "between_seed", "between_plan"], "properties": {
            "distance": {"type": "string", "enum": ["invariant_fingerprint"]}, "version": {"type": "string"},
            "unit_steps": {"type": "integer"}, "voices": {"type": "string"}, "statement": {"type": "string"},
            "seeds": {"type": "array", "items": {"type": "integer", "minimum": 1}},
            "plans": {"type": "array", "items": {"type": "object", "required": ["file", "sha256"], "properties": {"file": {"type": "string"}, "sha256": {"type": "string"}}}},
            "pairs": {"type": "array", "items": {"type": "object", "required": ["kind", "plan_a", "seed_a", "plan_b", "seed_b"], "properties": {
                "kind": {"type": "string", "enum": ["between_seed", "between_plan"]}, "plan_a": {"type": "integer"}, "seed_a": {"type": "integer"},
                "plan_b": {"type": "integer"}, "seed_b": {"type": "integer"}}, "description": "distance (not declared: a number from 0 to 1, or null when unknown)"}},
            "between_seed": {"type": "object", "description": "pooled and per_plan groups {pairs, unknown, mean, min, max}"},
            "between_plan": {"type": "object", "description": "pooled and per_pair groups {pairs, unknown, mean, min, max}; difference (not declared): the pooled between_plan mean minus the pooled between_seed mean, a number or null when either is unknown"}}},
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
        "engine_swaps_by_seed": {"type": "array", "items": {"type": "object"}, "description": "only seeds in which another engine than the asked one played, or none: plan (only for a plan of --compare), seed and engine_swaps (track, section, bars, asked and played engine, reason); every seed was looked at, so a seed that is missing here, or a missing field, means no swap"},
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

// ---------------- MG-2630: analyze seeds-compare ----------------
// Realises two MGL plans with seeds 1..N and compares every registered metric (analysis::seedComparison). Its own row;
// the `analyze seeds` row and its schemas are unchanged. Offline, writes nothing.
Result<Json> cmdAnalyzeSeedsCompare(Invocation& inv) {
    const Json& specParam = inv.params["spec"];
    if (!specParam.isString() || specParam.asString().empty())
        return Result<Json>::fail("studio.usage.spec", "name the first plan: studio analyze seeds-compare --spec A.mgl --against B.mgl --n N");
    const Json& againstParam = inv.params["against"];
    if (!againstParam.isString() || againstParam.asString().empty())
        return Result<Json>::fail("studio.usage.params", "name the second plan: studio analyze seeds-compare --spec A.mgl --against B.mgl --n N");
    const std::string spec = specParam.asString();
    const std::string against = againstParam.asString();
    auto n = seedCount(inv.params["n"]);
    if (!n.ok()) return Result<Json>(n.error());
    for (const auto* p : {&spec, &against}) {
        const auto fmt = ws::legacyFormatForPath(*p);
        if (!fmt || *fmt != ws::LegacyFormat::Mgl)
            return Result<Json>::fail("studio.usage.spec_format",
                                      "--spec and --against must be MGL plans (.mgl or .json); MIDI and project files carry no seed");
    }
    struct Side {
        std::string sha, file;
        Json swaps = Json::array();  // MG-4278: only the seeds with a swap, as in analyze seeds
    } a, b;
    auto realiser = [](const std::string& path, Side& side) {
        return [&path, &side](std::uint64_t seed) -> Result<analysis::SeedRealisation> {
            auto read = ws::readLegacy(path, ws::LegacyFormat::Mgl, seed);
            if (!read.ok()) return Result<analysis::SeedRealisation>(read.error());
            side.sha = read->sourceSha256;
            side.file = read->fileName;
            if (!read->engineSwaps.empty()) {
                Json entry = Json::object();
                entry["seed"] = Json(seed);
                gen::addEngineSwapList(entry, read->engineSwaps);
                side.swaps.push(entry);
            }
            return analysis::SeedRealisation{read->envelope.score, read->scoreHash};
        };
    };
    auto c = analysis::seedComparison(realiser(spec, a), realiser(against, b), n.value());
    if (!c.ok()) return Result<Json>(c.error());
    analysis::SeedComparison out = std::move(c.value());
    out.fileA = a.file;  // last path components only, never a directory
    out.shaA = a.sha;
    out.fileB = b.file;
    out.shaB = b.sha;
    Json j = analysis::seedComparisonToJson(out);
    if (a.swaps.size() > 0 || b.swaps.size() > 0) {
        Json bySide = Json::object();
        bySide["spec"] = a.swaps;
        bySide["against"] = b.swaps;
        j["engine_swaps_by_seed"] = bySide;
    }
    return j;
}

CatalogInfo analyzeSeedsCompareCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": ["against", "n", "spec"], "properties": {
        "against": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "second MGL plan to compare with --spec over the same seeds"},
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head the envelope reports"},
        "n": {"type": "string", "minLength": 1, "maxLength": 3, "pattern": "^[0-9]+$",
              "description": "number of seeds as a decimal string, 1..100 (seeds 1..N)"},
        "spec": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "generator spec: an MGL plan (.mgl or .json)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "interpretation", "spec", "against", "seeds", "realisations", "bootstrap",
        "registry_size", "metric_count", "sample", "metrics"], "properties": {
        "schema": {"type": "string", "enum": ["mg.analyze_seeds.compare.v1"]},
        "interpretation": {"type": "string"},
        "spec": {"type": "object", "required": ["file", "sha256"], "properties": {"file": {"type": "string"}, "sha256": {"type": "string"}}},
        "against": {"type": "object", "required": ["file", "sha256"], "properties": {"file": {"type": "string"}, "sha256": {"type": "string"}}},
        "seeds": {"type": "array", "items": {"type": "integer", "minimum": 1}},
        "realisations": {"type": "object", "required": ["spec", "against"], "properties": {
            "spec": {"type": "array", "items": {"type": "object", "required": ["seed", "score_hash"], "properties": {
                "seed": {"type": "integer", "minimum": 1}, "score_hash": {"type": "string"}}}},
            "against": {"type": "array", "items": {"type": "object", "required": ["seed", "score_hash"], "properties": {
                "seed": {"type": "integer", "minimum": 1}, "score_hash": {"type": "string"}}}}}},
        "bootstrap": {"type": "object", "required": ["seed", "resamples", "level", "quantile", "statistic"], "properties": {
            "seed": {"type": "integer"}, "resamples": {"type": "integer", "minimum": 1}, "level": {"type": "number"},
            "quantile": {"type": "string"}, "statistic": {"type": "string"}}},
        "registry_size": {"type": "integer", "minimum": 0},
        "metric_count": {"type": "integer", "minimum": 0},
        "sample": {"type": "object", "required": ["per_side", "seed_spread", "interval", "note"], "properties": {
            "per_side": {"type": "array", "items": {"type": "integer"}}, "seed_spread": {"type": "boolean"},
            "interval": {"type": "boolean"}, "note": {"type": "string"}}},
        "engine_swaps_by_seed": {"type": "object", "required": ["spec", "against"], "description": "for each plan only seeds in which another engine than the asked one played, or none: seed and engine_swaps (track, section, bars, asked and played engine, reason); every seed of both plans was looked at, so a seed that is missing here, an empty list, or a missing field, means no swap", "properties": {
            "spec": {"type": "array", "items": {"type": "object"}}, "against": {"type": "array", "items": {"type": "object"}}}},
        "metrics": {"type": "array", "items": {"type": "object", "required": ["id", "family", "kind", "evidence_status", "spec", "against", "unknown_any"],
            "description": "also difference, difference_low, difference_high (against - spec): a number, or null when absent (never 0 for an unknown)",
            "properties": {
            "id": {"type": "string"}, "family": {"type": "string"}, "kind": {"type": "string"},
            "evidence_status": {"type": "string", "enum": ["checked", "literature-only", "unchecked"]},
            "spec": {"type": "object", "required": ["known", "unknown"], "description": "also mean, sd, ci_low, ci_high: a number, or null when absent", "properties": {
                "known": {"type": "integer", "minimum": 0}, "unknown": {"type": "integer", "minimum": 0}}},
            "against": {"type": "object", "required": ["known", "unknown"], "description": "also mean, sd, ci_low, ci_high: a number, or null when absent", "properties": {
                "known": {"type": "integer", "minimum": 0}, "unknown": {"type": "integer", "minimum": 0}}},
            "unknown_any": {"type": "boolean"}}}}}})js");
    c.sideEffect = "read";  // reads the two plan files only; writes nothing
    c.examples = {{{"studio", "analyze", "seeds-compare", "--spec", "{song}", "--against", "{song}", "--n", "2", "--json"}, 0,
                   "seed-aware comparison of every registered metric between two MGL plans over seeds 1 and 2"},
                  {{"studio", "analyze", "seeds-compare", "--spec", "{song}", "--against", "{song}", "--n", "0", "--json"}, 2,
                   "N outside 1..100 is a usage error"}};
    return c;
}

}  // namespace

void addAnalyzeSeedsCompareCommand(Registry& r) {
    CommandRow row{"analyze seeds-compare",
                   "seed-aware comparison of every registered metric between two MGL plans over seeds 1..N (--spec A --against B --n N)", nullptr,
                   false, {0, 1, 2, 3, 4, 5}, cmdAnalyzeSeedsCompare};
    row.catalog = analyzeSeedsCompareCatalog();
    r.add(std::move(row));
}

void addAnalyzeSeedsCommand(Registry& r) {
    CommandRow row{"analyze seeds", "seed variance of every registered metric over seeds 1..N of an MGL plan (--spec FILE --n N [--compare PLAN,...])", nullptr,
                   false, {0, 1, 2, 3, 4, 5}, cmdAnalyzeSeeds};
    row.catalog = analyzeSeedsCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
