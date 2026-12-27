#pragma once
// Structured outputs (MG-173). Pure C++20, no Qt, no network. A model reply is used only after (1) bounded
// parsing, (2) validation against a JSON-Schema subset and (3) a caller-supplied semantic check: a reply that is
// schema-valid but musically invalid (unknown engine, tempo out of range, ...) is never returned. Providers that
// declare structured-output support receive the schema as the output format (the Claude Messages API sends it as
// output_config.format); for others the schema is described in the instructions. Schema/semantic failures get a
// bounded number of repair turns; refusals, truncation, pauses and provider failures are never repaired.
// Provider facts were verified against the official documentation on 2026-11-30
// (specs/173-mg-173-structured-outputs/research.md).
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

struct SchemaViolation {
    std::string path;     // e.g. /sections/0/bars ("" = the root)
    std::string message;
};
struct SchemaLimits {
    int maxDepth = 32;
    std::size_t maxNodes = 100000;
    int maxRefDepth = 16;  // also stops recursive $ref chains
};
// Supported keywords: type (string or list), enum, const, properties, required, additionalProperties (false or a
// schema), items, minItems, maxItems, minimum, maximum, exclusiveMinimum, exclusiveMaximum, minLength, maxLength,
// anyOf, allOf, local $ref (#/$defs/..., #/definitions/...). Annotation keywords (description, title, default,
// format) are ignored. nullopt = valid.
std::optional<SchemaViolation> validateJsonSchema(const Json& value, const Json& schema, const SchemaLimits& limits = {});
// Documented provider caveat: enum/const casing is not guaranteed. A string that equals exactly one allowed value
// case-insensitively is replaced by the schema spelling; anything else is left for validation to reject.
Json normaliseEnumCase(const Json& value, const Json& schema);

// The schema subset and complexity limits the provider documents for constrained decoding.
inline constexpr int kMaxOptionalParameters = 24;
inline constexpr int kMaxUnionParameters = 16;
struct ProviderSchemaReport {
    bool ok = true;
    std::vector<std::string> problems;  // "path: reason"
    int optionalParameters = 0;
    int unionParameters = 0;
};
ProviderSchemaReport checkProviderSchema(const Json& schema);

struct StructuredOptions {
    int maxAttempts = 2;  // total sends, clamped to 1..4 (1 = no repair)
    std::size_t maxReplyBytes = 256 * 1024;
    int maxDepth = 32;
    std::size_t maxNodes = 100000;
    std::size_t repairExcerptChars = 2000;
    SongContent content;  // MG-4338: what a plan prompt holds of a song (requestPlanStructured); not said: refused by the shared chain
    // MG-4802: gets every response as soon as it is there, before it is checked. False: no further request follows it.
    std::function<bool(const StructuredResponse&)> received;
};
// constrained: the whole reply must be exactly one JSON value; otherwise the first JSON object in the text is used.
// Codes: structured.too_large, structured.no_json, structured.parse.
Result<Json> parseStructuredReply(const std::string& text, bool constrained, const StructuredOptions& opts = {});

using SemanticValidator = std::function<std::optional<std::string>(const Json&)>;  // nullopt = valid
struct StructuredResult {
    bool ok = false;
    Json value;
    int attempts = 0;
    bool constrained = false;           // the provider was asked to constrain its output to the schema
    std::vector<std::string> failures;  // one reason per rejected attempt
    ProviderFailure failure;            // final failure when !ok
    StructuredResponse last;            // last provider response (usage, stop reason, request id)
};
// Optional repair guidance: given a parsed reply that failed schema or semantic validation, returns extra text for
// the repair turn (e.g. the valid alternatives for a rejected value); "" adds nothing. Bounded by the caller.
using RepairHint = std::function<std::string(const Json&)>;
StructuredResult requestStructured(ModelProvider& provider, StructuredRequest req, const Json& schema, const SemanticValidator& semantic,
                                   const StructuredOptions& opts = {}, const RepairHint& repairHint = {});

// Published song-plan schema (wire-safe subset; ranges and catalogue membership are checked by planFromJson).
// tracks[].engine is an enum of planEngineCatalog(prompt).allIds() (all registry members, bounded per role); the
// semantic check (planFromJson) still rejects any id outside the registry.
Json planOutputSchema(const std::string& prompt = "");
// MG-2528: the first request of requestPlanStructured, exactly as it is handed to a provider with this output limit and
// schema support, so a person can be told its parts before anything is sent.
StructuredRequest structuredPlanRequest(const std::string& prompt, int providerMaxOutputTokens, bool constrained);
Result<SongPlan> requestPlanStructured(ModelProvider& provider, const std::string& prompt, const StructuredOptions& opts = {},
                                       StructuredResult* report = nullptr);
// MG-4802: the plan of an answer that was stored as text, after the same checks as a new answer. Sends nothing.
Result<SongPlan> planFromKeptText(const std::string& text);
// On any failure the offline planner is used (never another remote provider); the report note names the failure.
Result<SongPlan> planWithStructuredFallback(ModelProvider* provider, const std::string& prompt, std::uint64_t seed, FallbackReport* report = nullptr,
                                            const StructuredOptions& opts = {});

}  // namespace mg::ai
