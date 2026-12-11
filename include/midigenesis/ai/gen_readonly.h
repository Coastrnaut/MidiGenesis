#pragma once
// MG-1146 (Round 8, GEN adapter b): G3 read-only context and G4 refusals of the tools study's T arm (contract
// specs/1146-mg-1146-gen-adapter-b-g3-read-only-context/contracts/gen-readonly-context.md). Every offered tool is bound
// by closure to one GenContext (no schema property is added); before each call the snapshot it is about to hand over is
// compared with the window's validation record; the call then runs inside a core::CallGuardScope, and any write or
// guard-family metric reached from it replaces the result with the refusal. The guard-family list comes from the
// protocol's versioned file, pinned by sha256. Pure C++20, no Qt.
// Codes: gen.context_other_cell, gen.context_stale, gen.context_hidden_state, gen.not_read_only, gen.metric_leak,
// gen.guard_list_invalid, gen.hidden_constraint, gen.guard_nested.
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::ai {

// The read-only song state one window job's tools may read (MG-1133 stand-in, plan.md divergence note).
struct ValidatedSnapshot {
    std::string cellId;
    int windowIndex = 0;
    std::string revisionHash;  // sha256 hex of the song revision the window is written against
    std::shared_ptr<const Composition> score;
    std::string sharedFacts;  // the canonical facts both arms receive, with the constraint section
};
// The values validated at window start; immutable for the window job.
struct ValidationRecord {
    std::string cellId;
    int windowIndex = 0;
    std::string revisionHash, factsHash;
};
// sha256 of the canonical serialization of the snapshot content (cell, window, revision, score events, shared facts).
std::string snapshotFactsHash(const ValidatedSnapshot& s);
// The record of a snapshot as validated now.
ValidationRecord validationRecordOf(const ValidatedSnapshot& s);

struct GenContext {
    ValidationRecord record;
    std::shared_ptr<const ValidatedSnapshot> snapshot;  // what the tools are handed
};
// nullopt = the snapshot matches the record. Order fixed: cell id, revision hash, facts hash. Returns {code, message}.
std::optional<std::pair<std::string, std::string>> checkGenContext(const GenContext& ctx);

// The guard-family list `{"version":1,"families":[...]}`: sorted, unique, each family one of `known`; the file's sha256
// must equal `expectedSha256` (64 lowercase hex). Error code gen.guard_list_invalid with the reason.
Result<std::set<std::string>> parseGuardFamilyList(std::string_view bytes, std::string_view expectedSha256, const std::set<std::string>& known);
// Every MetricSpec::family of the metric registry.
std::set<std::string> registeredMetricFamilies();

// Why a tool may not be offered on the GEN route ("" = offerable): metric_leak (metrics_catalog, evaluate_*),
// not_read_only (declared side effect other than read/analyze), snapshot_read (other than validated_snapshot or
// stateless), metric_families (a declared family), constraints (an id not [a-z0-9_.]+ or repeated).
std::string genNotOfferableReason(const ClientTool& tool);

// The tool with its handler wrapped: context check, declared side effect, then the handler inside a guard scope that
// denies `deniedFamilies`; a violation replaces the result with "<code>: <message>" (an error outcome, one tool call).
ClientTool guardedGenTool(ClientTool tool, std::shared_ptr<const GenContext> ctx, std::set<std::string> deniedFamilies);

// The constraint section of the shared facts: the lines "id: text" after a line "constraints:" (to the end or a blank
// line). Ids are [a-z0-9_.]+.
std::map<std::string, std::string> sharedFactConstraints(std::string_view sharedFacts);
// gen.hidden_constraint: every (tool, constraint id) whose id is missing from the shared facts or whose text differs
// byte for byte. Empty = pass.
std::vector<std::pair<std::string, std::string>> hiddenConstraints(const std::vector<ClientTool>& tools, std::string_view sharedFacts);

}  // namespace mg::ai
