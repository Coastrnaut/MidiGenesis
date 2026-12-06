#pragma once
// Provider, consent and budget commands of the studio family (MG-685, R6-063). Contract: docs/cli/provider-state.md and
// specs/685-mg-685-provider-consent-and-budget-commands-offline-def/contracts/studio-provider.md.
//
// Offline is the default. The only providers the Qt-free, network-free studio library can call are the in-process mock
// (`--provider mock:<script>`: the MG-656 fault-injection decorator over the scripted mock) and replay of a recorded
// session audit (`--provider replay:<audit>`). Both are labelled `mock` / `replay` (is_mock true, live false, 0 USD).
// Every call passes the consent gate (exit 8), reserves its worst case in the workspace budget ledger before dispatch
// (exit 9) and is made at most once: a failure exits 10 and is never retried, resent or sent to another provider.
#include <cstdint>
#include <memory>
#include <string>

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
inline constexpr int kMaxMaxTokens = 4096;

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

// The dispatch pipeline of a provider-capable command: consent gate, budget reservation, one call, settlement. Returns
// the content-free run manifest in `manifest` for every outcome after resolution; `reply` holds the reply text on success.
struct DispatchResult {
    Json manifest;
    std::string reply;
};
Result<DispatchResult> dispatchProvider(Invocation& inv, ResolvedProvider& provider, const ai::StructuredRequest& req,
                                        const std::string& sessionLabel, Json* manifestOnError);

}  // namespace mg::studio
