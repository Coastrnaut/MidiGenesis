#pragma once
// MG-1145 (Round 8, GEN adapter a): the G1 census digests and the G2 caps of the tools study's T arm, checked on the
// request as it is serialized for the wire (contract specs/1145-mg-1145-gen-adapter-a-g1-census-g2-caps/contracts/
// gen-census.md). One function, checkGenRequest, is used by the no-send census (`real_validation gen-census`) and by the
// GEN request gate of a run, so a census PASS means the run's requests pass. Pure C++20, no Qt, no network.
// Codes: gen.cap_exceeded (a count over a cap), gen.turn_bound (request N + 1 of one attempt), gen.request_bytes (the
// serialized body over the request-byte bound), gen.result_too_large (a tool result over the result bound; sent to the
// model by the tool loop, see ToolLoopOptions::resultBoundBytes).
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"

namespace mg::ai {

// The documented caps (S582): at most 16 tools per role (orch::kMaxRoleTools; one request carries one role's tools), 20
// strict tools (kMaxStrictTools), 24 optional and 16 union-typed parameters across the strict schemas and the output
// schema of one request (kMaxOptionalParameters, kMaxUnionParameters).
inline constexpr int kGenToolsPerRole = 16;
inline constexpr std::int64_t kGenResultBytesDefault = 16384;
inline constexpr std::int64_t kGenResultBytesMin = 1024;
inline constexpr std::int64_t kGenResultBytesMax = 65536;
// Request-byte bound of the GEN route (divergence note in plan.md: MG-1127's bound is not on this branch yet, so the
// GEN route carries its own default and code until MG-1127 replaces them).
inline constexpr std::int64_t kGenRequestBytesDefault = 262144;
inline constexpr int kGenTurnBoundDefault = 8;

struct GenCaps {
    int toolsPerRole = kGenToolsPerRole;
    int strictTools = 20;
    int optionalParameters = 24;
    int unionParameters = 16;
    std::int64_t resultBytes = kGenResultBytesDefault;
    std::int64_t requestBytes = kGenRequestBytesDefault;
    int turnBound = kGenTurnBoundDefault;  // requests per attempt (the MG-1101 final turn counts inside it)
};

// Counts taken from the parsed serialized body (Claude Messages shape: `tools` array, `output_config.format.schema`).
struct GenRequestCounts {
    int tools = 0, strictTools = 0, optionalParameters = 0, unionParameters = 0;
    std::int64_t requestBytes = 0;
};
GenRequestCounts countGenRequest(const Json& serializedBody, std::int64_t serializedBytes);

// One failed limit: code, limit name (tools_per_role | strict_tools | optional_parameters | union_parameters |
// request_bytes | turn_bound), the count and the cap.
struct GenLimitFailure {
    std::string code, limit;
    std::int64_t count = 0, cap = 0;
};
// Every cap the counts break, in the fixed order of the limit names above (turn bound excluded: it needs the index).
std::vector<GenLimitFailure> genCapFailures(const GenRequestCounts& counts, const GenCaps& caps);

// The check of one request: nullopt = within every limit. requestIndex is 1-based within the attempt; index N + 1 at
// turn bound N is gen.turn_bound. The failure message names the limit, the count, the cap, the role and the stage.
std::optional<ProviderFailure> checkGenRequest(const Json& serializedBody, std::int64_t serializedBytes, const GenCaps& caps,
                                               const std::string& role, const std::string& stage, int requestIndex);

// sha256 of the canonical line "source\thandlerEntry\tbehaviourVersion\n" (FR-003).
std::string handlerDigest(const std::string& source, const std::string& handlerEntry, int behaviourVersion);
// The census bytes: canonical (sorted keys, compact) JSON of `doc` without "census_sha256", plus LF.
std::string canonicalCensus(const Json& doc);
// sha256 of canonicalCensus(doc).
std::string censusSha256(const Json& doc);

}  // namespace mg::ai
