#pragma once
// MG-256 generator browsing and preview (Qt-free; shared by the studio Generators panel and the CLI).
// Query: case-insensitive; every whitespace-separated word must occur in the id, name, category, description or
// provenance; category / role / seed-policy filters combine with AND; results in id order; disabled strategies only
// on request. Preview: a one-stage MG-254 pipeline (stage "preview") run on a composition context, so a preview and
// its application through applyPipeline are the same computation (locks, transactions and typed errors included).
// Pins: per-strategy seeds in a closed JSON format shared by the studio settings and the CLI. Offline; values shown
// for comparison are measurements, never quality judgements.
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/pipeline.h"

namespace mg::gen {

struct StrategyQuery {
    std::string text;
    std::string category;
    std::optional<TrackRole> role;
    std::optional<SeedPolicy> seedPolicy;
    bool includeDisabled = false;
};
std::vector<StrategyInfo> findStrategies(const GeneratorRegistry& reg, const StrategyQuery& q);
std::vector<std::string> strategyCategories(const GeneratorRegistry& reg);  // sorted, unique (disabled included)
Result<SeedPolicy> parseSeedPolicy(const std::string& name);                // browser.bad_seed_policy

inline constexpr const char* kPreviewStage = "preview";

struct PreviewRequest {
    std::string strategy;
    std::map<std::string, double> params;  // validated by the pipeline (pipeline.bad_param)
    std::uint64_t seed = 1;
    std::optional<TrackRole> role;         // default: the strategy's first role
    int startBar = 0;                      // 0..1023
    int bars = 8;                          // 1..64
};

struct StrategyPreview {
    PreviewRequest request;
    Pipeline pipeline;      // one generate stage + one output bound to the role
    PipelineResult result;  // MG-254 provenance
    std::vector<Note> notes;
    TrackRole role = TrackRole::Lead;
    LayerType type = LayerType::Pitched;
    std::string fingerprint;
};

Result<Pipeline> previewPipeline(const PreviewRequest& r, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
Result<StrategyPreview> previewStrategy(const PreviewRequest& r, const Context& ctx, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
// The base composition's tempo, meter, key, harmony and sections with one track holding the preview (export, metrics).
Composition previewComposition(const StrategyPreview& p, const Composition& base);

// MG-3024 (CX011-0029): a strategy's response. The default run (seed 1, every setting at its default) is compared with
// one run per tried value: each declared setting at its minimum and maximum (whole numbers rounded; an opt-in setting
// off and at its maximum; a setting whose minimum and maximum equal its default is "single_value", not run), the other
// settings at their defaults; and the defaults at seeds 2, 3 and 4 ("by_design" when the seed policy is independent).
// Changed = the written notes' fingerprint differs from the default run's. A run that fails gives "failed" with its
// error code. Verdict: "responsive" when a counted line changed; else "unknown" when one failed; else "flat". Offline,
// writes nothing; the preview itself is unchanged.
inline constexpr const char* kStrategyResponseSchema = "mg.strategy_response/1";
struct ResponseLine {
    std::string name;            // a setting name, or "seed"
    std::vector<double> tried;   // the values (or seeds) tried besides the default
    std::string outcome;         // changed | unchanged | single_value | failed | by_design
    std::string code;            // the error code when failed
    bool operator==(const ResponseLine&) const = default;
};
struct StrategyResponse {
    std::string strategy;
    int version = 1;
    TrackRole role = TrackRole::Lead;
    int bars = 8;
    std::string verdict;         // flat | responsive | unknown
    std::vector<ResponseLine> lines;
    bool operator==(const StrategyResponse&) const = default;
};
// Errors: those of previewStrategy for the default run (unknown or disabled strategy, bad bars).
Result<StrategyResponse> strategyResponse(const std::string& id, const Context& ctx, int bars = 8,
                                          const GeneratorRegistry& reg = GeneratorRegistry::builtin());
std::string strategyResponseVerdict(const std::vector<ResponseLine>& lines);
Json strategyResponseJson(const StrategyResponse& r);
// Recomputes the report with `reg` and the catalogue fixture context and compares the verdict and every line (a
// missing, extra or changed line is a difference): response.mismatch; the recomputation's own errors otherwise.
Status validateStrategyResponse(const StrategyResponse& r, const GeneratorRegistry& reg = GeneratorRegistry::builtin());

inline constexpr const char* kPinsSchema = "midigenesis.pins";
// Errors: pins.bad_json, pins.bad_schema, pins.bad_version, pins.unknown_key, pins.unknown_strategy, pins.bad_seed.
Result<std::map<std::string, std::uint64_t>> parsePins(const Json& doc, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
Result<std::map<std::string, std::uint64_t>> parsePinsText(std::string_view text, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
Json pinsJson(const std::map<std::string, std::uint64_t>& pins);

}  // namespace mg::gen
