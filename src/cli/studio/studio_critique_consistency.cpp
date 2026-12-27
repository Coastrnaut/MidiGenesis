// `studio critique consistency` (MG-749, R6-162). Contract:
// specs/749-mg-749-explanation-consistency-across-seeds-and-repeats/contracts/critique-consistency.md.
// Compiles the MGL song (--input) at each seed (default 20261203..20261207), compares every seed pair for flips of
// slices whose local value did not change (flip-without-local-change), and measures repeat identity and the mock
// commentary's statement-map stability on the first seed's score. Outcome measured (exit 0). Flips are reported as a
// property of the typicality design, not a defect. Read-only; offline, 0 USD; no clock, path or machine data. Qt-free.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/critique_check_consistency.h"
#include "midigenesis/orchestration/critique_check_guard.h"
#include "midigenesis/orchestration/independent_critic.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

R usage(const std::string& message) { return R::fail("studio.usage.critique_consistency", message); }

bool endsWithMgl(std::string p) {
    std::transform(p.begin(), p.end(), p.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return p.size() >= 4 && p.compare(p.size() - 4, 4, ".mgl") == 0;
}

R cmdCritiqueConsistency(Invocation& inv) {
    if (inv.params["args"].isArray() && inv.params["args"].size() > 0) return usage("critique consistency takes no positional words");
    if (inv.inputPath.empty()) return usage("no song: give --input <song.mgl>");
    if (!endsWithMgl(inv.inputPath)) return usage("critique consistency compiles the song at several seeds and needs an MGL text (.mgl)");
    std::vector<std::uint64_t> seeds;
    if (inv.params["seeds"].isString()) {
        std::stringstream ss(inv.params["seeds"].asString());
        std::string item;
        while (std::getline(ss, item, ',')) {
            if (item.empty() || item.size() > 19 || !std::all_of(item.begin(), item.end(), [](unsigned char c) { return std::isdigit(c) != 0; }))
                return usage("--seeds is a comma-separated list of non-negative integers, not '" + item + "'");
            const auto v = static_cast<std::uint64_t>(std::stoull(item));
            if (std::find(seeds.begin(), seeds.end(), v) != seeds.end()) return usage("seed " + item + " is listed twice");
            seeds.push_back(v);
        }
    } else {
        for (std::uint64_t s = 20261203; s <= 20261207; ++s) seeds.push_back(s);
    }
    if (seeds.size() < 2) return usage("give at least two seeds: a pair needs two scores");

    auto text = readText(inv.inputPath);
    if (!text.ok()) return R::fail("studio.io.input", "cannot read the song: " + text.error().message);
    auto parsed = mgl::parseAny(text.value());
    if (!parsed.ok()) return R::fail("studio.parse.mgl", "the song does not parse as MGL");
    std::vector<Composition> scores;
    Json swapsBySeed = Json::array();  // MG-4278: only the seeds with a swap, so the answers of E48 stay as they are
    for (auto s : seeds) {
        mgl::CompileOptions o;
        o.seed = s;
        auto c = mgl::compile(*parsed.document, o);
        if (!c.ok()) return R::fail("studio.validation.mgl", "the song does not compile at seed " + std::to_string(s));
        scores.push_back(*c.composition);
        if (const auto swaps = mgl::engineSwaps(c); !swaps.empty()) {
            Json entry = Json::object();
            entry["seed"] = Json(s);
            gen::addEngineSwapList(entry, swaps);
            swapsBySeed.push(entry);
        }
    }

    Json pairs = Json::array();
    int unchanged = 0, flips = 0;
    for (std::size_t i = 0; i < scores.size(); ++i)
        for (std::size_t j = i + 1; j < scores.size(); ++j) {
            const auto p = orch::compareScores(scores[i], scores[j]);
            Json pj = orch::pairComparisonJson(p);
            pj["seed_a"] = static_cast<std::int64_t>(seeds[i]);
            pj["seed_b"] = static_cast<std::int64_t>(seeds[j]);
            pairs.push(pj);
            unchanged += p.unchanged;
            flips += p.flips;
        }
    Json out = Json::object();
    out["schema"] = orch::kConsistencySchema;
    out["checker_version"] = orch::kCritiqueCheckerVersion;  // MG-4291: the statement maps hold its labels
    out["outcome"] = "measured";
    Json sj = Json::array();
    for (auto s : seeds) sj.push(Json(static_cast<std::int64_t>(s)));
    out["seeds"] = sj;
    out["threshold"] = orch::kConsistencyThreshold;
    out["precision"] = orch::kConsistencyPrecision;
    Json mj = Json::array();
    for (const auto& m : orch::defaultCriticMetrics()) mj.push(Json(m));
    out["metrics"] = mj;
    out["repeat_identity"] = orch::repeatIdentityJson(orch::repeatIdentity(scores.front()));
    out["pairs"] = pairs;
    if (swapsBySeed.size() > 0) out["engine_swaps_by_seed"] = swapsBySeed;
    Json totals = Json::object();
    totals["unchanged"] = unchanged;
    totals["flips"] = flips;
    totals["rate"] = unchanged ? Json(std::round(1e6 * flips / unchanged) / 1e6) : Json();
    out["totals"] = totals;
    out["mock"] = orch::mockStabilityJson(orch::mockMapStability(scores.front()));
    out["note"] = "a flip is a property of the typicality design (findings are flagged by deviation from the song median), not a defect";
    out["basis"] = "stability of located findings when their local facts do not change; not musical judgement";
    return out;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

CatalogInfo consistencyCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"J({"type": "object", "additionalProperties": false, "properties": {
        "seeds": {"type": "string", "minLength": 1, "maxLength": 1024, "description": "comma-separated compile seeds, at least two (default 20261203..20261207)"},
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "unused; the MGL text of --input is compiled"},
        "args": {"type": "array", "maxItems": 0, "items": {"type": "string"}, "description": "no positional words"}}})J");
    c.output = schemaOf(R"J({"type": "object", "required": ["schema", "outcome", "seeds", "threshold", "precision", "metrics", "repeat_identity", "pairs", "totals", "mock", "note", "basis"],
        "properties": {"schema": {"type": "string", "enum": ["mg.critique.consistency/1"]}, "checker_version": {"type": "integer", "minimum": 1}, "outcome": {"type": "string", "enum": ["measured"]},
        "seeds": {"type": "array", "items": {"type": "integer"}}, "threshold": {"type": "number"}, "precision": {"type": "number"}, "metrics": {"type": "array", "items": {"type": "string"}},
        "repeat_identity": {"type": "object"}, "pairs": {"type": "array", "items": {"type": "object"}}, "totals": {"type": "object"},
        "engine_swaps_by_seed": {"type": "array", "items": {"type": "object"}, "description": "only seeds in which another engine than the asked one played, or none: seed and engine_swaps (track, section, bars, asked and played engine, reason); every seed was looked at, so a seed that is missing here, or a missing field, means no swap"},
        "mock": {"type": "object"}, "note": {"type": "string"}, "basis": {"type": "string"}}})J");
    c.outcomes = {"measured"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "critique", "consistency", "--input", "{song}", "--seeds", "7", "--json"}, 2,
                   "one seed is studio.usage.critique_consistency: a pair needs two"},
                  {{"studio", "critique", "consistency", "--json"}, 2, "no song is studio.usage.critique_consistency"}};
    return c;
}

}  // namespace

void addCritiqueConsistencyCommand(Registry& r) {
    CommandRow row{"critique consistency",
                   "compile the MGL song at several seeds and measure whether the critic's findings change only when their local facts "
                   "change (flip-without-local-change), repeat identity and mock statement-map stability; outcome measured",
                   nullptr, false, {0, 1, 2, 3, 4, 5}, cmdCritiqueConsistency};
    row.catalog = consistencyCatalog();
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
