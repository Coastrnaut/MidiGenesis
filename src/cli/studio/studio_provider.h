#pragma once
// Provider, consent and budget commands of the studio family (MG-685, R6-063). Contract: docs/cli/README.md and
// specs/685-mg-685-provider-consent-and-budget-commands-offline-def/contracts/studio-provider.md.
//
// Offline is the default. The only providers the Qt-free, network-free studio library can call are the in-process mock
// (`--provider mock:<script>`: the MG-656 fault-injection decorator over the scripted mock) and replay of a recorded
// session audit (`--provider replay:<audit>`). Both are labelled `mock` / `replay` (is_mock true, live false, 0 USD).
// Every call passes the consent gate (exit 8), reserves its worst case in the workspace budget ledger before dispatch
// (exit 9) and is made at most once: a failure exits 10 and is never retried, resent or sent to another provider.
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/ai/provider.h"

namespace mg::studio {

inline constexpr const char* kMockScriptFormat = "mg.mock_script";
inline constexpr const char* kProviderRunFormat = "mg.studio.provider_run";
inline constexpr const char* kConsentFormat = "mg.studio.consent";
inline constexpr const char* kConsentPreferenceScope = "studio.consent";
inline constexpr const char* kDefaultBudgetSession = "studio";
inline constexpr const char* kDefaultRequestModel = "studio-cli";
inline constexpr int kDefaultMaxTokens = 256;

// The deterministic request `provider send` and `budget check` build (and tests record replay audits from): the fixed
// studio system text, one user turn holding the prompt, the model label and max_tokens.
ai::StructuredRequest providerRequest(const std::string& prompt, const std::string& model = kDefaultRequestModel,
                                      int maxTokens = kDefaultMaxTokens);

// A provider selection resolved from `--provider` (never stored).
struct ResolvedProvider {
    std::string providerClass = "offline";  // offline | mock | replay
    std::string name = "offline";
    std::string fileSha256;                 // empty for offline
    int callsAvailable = 0;                 // authored replies (mock) or recorded records (replay)
    std::unique_ptr<ai::ModelProvider> provider;  // null for offline
    bool replay = false;
    bool redactionAltered() const;
};
// Errors: studio.usage.provider (2), studio.provider.unavailable_in_cli (7), studio.io.provider_file, studio.io.audit,
// studio.io.audit_encrypted (3), studio.parse.provider_file, studio.parse.audit (4).
Result<ResolvedProvider> resolveProvider(const std::string& spec);
// MG-4338: the refusal when the song of this command has a private mark, or `text` comes from such a song. A mock or a replay counts
// as an AI here too, so that a command that is tried with a mock behaves as it does with a real one.
// Without a refusal it says so (sayPrivateState).
std::optional<Error> refusedAsPrivate(Invocation& inv, std::string_view text = {});
// MG-4303 FR-025: before a command sends anything to an AI, one line on the diagnostics stream with the words of the studio window,
// once for each command: `private_parts: No part of this song is marked private.` With --events it is a JSON line like the others.
// Never part of what is sent. A dry run sends nothing and prints nothing.
void sayPrivateState(Invocation& inv, const PrivateMarks& marks);

// The dispatch pipeline of a provider-capable command: consent gate, budget reservation, one call, settlement. Returns
// the content-free run manifest in `manifest` for every outcome after resolution; `reply` holds the reply text on success.
struct DispatchResult {
    Json manifest;
    std::string reply;
};
// MG-1379: the consent and budget checks of dispatchProvider, read-only: nothing is reserved, sent or stored. Returns the
// refusal dispatchProvider would give ({outcome consent_required | budget_refused, the same error code and message}), or
// nullopt when both admit (also for an offline provider). `studio song create` asks it before a new flow makes its draft
// branch, so a refused launch leaves no branch. `retainedTokens` (MG-2529: context that the provider keeps) counts as input;
// it has no default, so that every caller says what it counts.
struct LaunchRefusal {
    std::string outcome;
    Error error;
};
std::optional<LaunchRefusal> launchRefusal(Invocation& inv, ResolvedProvider& provider, const ai::StructuredRequest& req,
                                           const std::string& sessionLabel, std::int64_t retainedTokens);
// MG-1281: `declaredCategories` are the payload categories the calling command says it sends (see payloadCategories).
// A mock or replay manifest carries payload_categories (from the request the provider received at send; [] when nothing
// was sent), declared_categories, undeclared_categories, absent_categories, transport_attempts, network_objects and
// transport_source; an offline manifest carries the last three.
// MG-4205: a reply cut at the output limit: delivered with stop reason max_tokens, or failed with the code
// response.truncated (how the Claude adapter reports a cut).
bool replyIsCut(const ai::StructuredResponse& r);
// MG-4205: the cut reply of a refused dispatch, {text, bytes, sha256, stop_reason, turn}, from its manifest and the text that
// dispatchProvider gave through receivedOnError; null when the provider returned no reply (response.truncated).
Json receivedReply(const Json& manifest, const std::string& text, int turn);
// MG-4205: what the error message of a cut reply says about its text; true with and without --json.
std::string cutReplyNote(const Json& received);

// MG-4205: the manifest names the stop reason of a delivered reply (stop_reason, stop_reason_raw, cut). A reply cut at
// the output limit (stop reason max_tokens, or the failure response.truncated) is refused first, as
// studio.provider.reply_cut with outcome "cut", received_bytes and received_sha256; a reply that is exactly one code
// fence around a JSON object is read as that object (fence_removed). When a delivered reply is refused (cut or not a
// JSON object), `receivedOnError` gets its text; the manifest never holds text.
Result<DispatchResult> dispatchProvider(Invocation& inv, ResolvedProvider& provider, const ai::StructuredRequest& req,
                                        const std::string& sessionLabel, Json* manifestOnError,
                                        const std::vector<std::string>& declaredCategories = {"system", "user_text"},
                                        std::string* receivedOnError = nullptr,
                                        std::int64_t retainedTokens = 0);  // MG-2529: context that the provider keeps

// MG-1281: the content categories of a request, in request order, as [{category, text}]: system, user_text,
// tool_results, assistant_text, tool_calls, tool_definitions, output_schema. Empty texts add no entry.
Json payloadCategories(const ai::StructuredRequest& req);
// MG-1281: sets undeclared_categories (payload categories not in declared_categories) and absent_categories (declared
// categories not in a non-empty payload), both sorted and unique, from the manifest's own two lists.
void categoryReport(Json& manifest);
inline constexpr const char* kTransportSource =
    "studio CLI has no network code; mock and replay providers run in-process";

}  // namespace mg::studio
