// MG-1109 (Round 8): the scoped paid request builder, modes S, S_nolock and W (design-gap-routes.md 2.1 and 6.1 at
// f7dbb4411). Pure and Qt-free: from one brief it makes the bytes of the first request (one system turn, one user turn)
// and their hashes. It sends nothing and opens no file; the kit operations (tools/evidence/kit/ops/scoped) store the
// bytes once per brief and the paid program (MG-1081) is the only sender.
//
// First request bytes: the canonical JSON (sorted keys, compact, UTF-8) of {"system": <system text>, "user":
// <mg.scoped.request/1 object>}. The user turn sent is the compact canonical JSON of the user object.
// Template bytes: line 1 the canonical JSON {"system_sha256": <sha256 of the system text>, "user": <the user object with
// every slot blanked to "" (prompt, description, base_plan, scope and the values of hints; keys stay)>} (the system text
// enters by its hash so the schema hash inside mgl::modelReferenceRevision10() keeps its one source), then one line per registered repair text of the mode (the bench compile-error text for
// every mode, the lock-refusal line for S and S_nolock only), each with its slot shown as "{...}". T_S and T_W are
// these bytes; their line 1 differs only by the `,"scope":""` member.
#pragma once

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/region_instructions.h"

#include <optional>
#include <string>
#include <string_view>

namespace mg::bench {

inline constexpr const char* kScopedRequestSchema = "mg.scoped.request/1";

enum class ScopedMode { S, S_nolock, W };
std::string scopedModeName(ScopedMode m);  // "S", "S_nolock", "W"

struct ScopedBrief {
    std::string prompt;       // the brief's change request text
    std::string description;  // the brief's song description
    std::optional<std::string> genreHint;
    std::optional<double> tempoHint;
    std::string basePlan;     // the base song's MGL 1 text
    std::string baseSha256;   // the brief's base_sha256 (the scope's version label)
    Json scope;               // the mg.region.instruction.payload/1 object (scopedScopePayload); null for W only
};

struct ScopedRequest {
    ScopedMode mode = ScopedMode::S;
    std::string systemText;         // the shared system constant
    std::string userBytes;          // the user turn as sent
    std::string firstRequestBytes;  // {"system","user"} canonical
    std::string templateBytes;      // T_S or T_W
    std::string firstRequestSha256;
    std::string requestTemplateSha256;
    std::string scopeStrippedRequestSha256;  // S and S_nolock: first request with the scope member removed; "" for W
    std::string systemPromptSha256;
};

// The shared, scope-neutral system turn (design-gap-routes 6.1 wording, the no-imitation sentence and the
// mgl::modelReferenceRevision10() tail). The same for S, S_nolock and W.
std::string scopedArmSystemPrompt();

// The fixed `instruction` sentence of reply kind revised_plan.
std::string scopedRevisedPlanInstruction();

// The repair turn after a compile error: byte for byte the bench text (comparative_benchmark.cpp, real arm repair).
std::string scopedCompileRepairText(const std::vector<std::string>& diagnostics);
// The extra repair line after a lock refusal (S only): names ws.service.locked and the refused lock.
std::string scopedLockRefusalLine(std::string_view lock);

// Builds the scope payload once from the locked base: orch::instructionPayload with the brief's base_sha256 as the
// version label. Error scope_invalid (first diagnostic in the message).
Result<Json> scopedScopePayload(const Composition& lockedBase, const orch::RegionInstruction& instruction, std::string_view baseSha256);

// Errors: base_plan_missing (empty base plan or base_sha256), scope_invalid (S or S_nolock without an object scope).
// The same brief and mode give the same bytes.
Result<ScopedRequest> buildScopedRequest(const ScopedBrief& brief, ScopedMode mode);
// MG-1109 T025: the check every send path runs before it hands a request to a transport; it sends nothing. Errors:
// template_mismatch (the request's template bytes do not hash to its request_template_sha256, or that hash is not
// `registeredTemplateSha256`, the study profile's frozen digest that the caller supplies and the builder never computes);
// request_differs (an S_nolock request whose first-request bytes are not the stored S request's bytes, a W request whose
// first_request_sha256 is not the stored S request's scope_stripped_request_sha256, or no stored S for either).
Status checkScopedBeforeSend(const ScopedRequest& request, std::string_view registeredTemplateSha256, const ScopedRequest* storedS);

}  // namespace mg::bench
