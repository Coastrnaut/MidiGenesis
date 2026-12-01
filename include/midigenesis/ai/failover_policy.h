#pragma once
// Provider failover policy (MG-493). Contract: specs/493-mg-493-provider-failover-policy/contracts/failover-policy.md.
// One decision rule for provider failures:
//  - authentication / permission (401/403): the existing key-file account failover (AccountFailoverProvider, same
//    provider only) applies when a key-file account is active; otherwise the call fails. Unchanged behaviour.
//  - rate limited (429), spend limit (402, spend-cap 429, user spend limit), overloaded (529): PAUSE. Never retried
//    automatically, never another account, never another provider. The musician chooses: wait and retry with the same
//    provider, continue offline, switch this unfinished work to another provider (fresh consent), or cancel.
//  - anything else: fail as before (MG-177 policy).
// Part of mg_core: no Qt, no network.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"

namespace mg::ai {

enum class FailoverAction { None, KeyFailover, Pause, Fail };
enum class PauseReason { RateLimited, SpendLimit, Overloaded };
enum class PauseChoice { WaitAndRetry, ContinueOffline, SwitchProvider, Cancel };

std::string_view failoverActionName(FailoverAction a);  // none | key_failover | pause | fail
std::string_view pauseReasonName(PauseReason r);         // rate_limited | spend_limit | overloaded
std::optional<PauseReason> pauseReasonFromName(std::string_view name);
std::string_view pauseChoiceName(PauseChoice c);         // wait_and_retry | continue_offline | switch_provider | cancel
std::optional<PauseChoice> pauseChoiceFromName(std::string_view name);

struct FailoverDecision {
    FailoverAction action = FailoverAction::None;
    std::optional<PauseReason> reason;  // Pause only
    int retryAfterMs = -1;              // shown, never acted on automatically
    std::vector<PauseChoice> choices;   // Pause only; there is no account-switch choice
    std::string explanation;            // fixed text, no prompts or keys
    // Invariants (checked by tests): never automatic; account switching only for KeyFailover; never a remote fallback.
    bool automaticRetry = false;
    bool accountSwitchAllowed = false;
    bool remoteFallbackAllowed = false;
};

// `keyFileAccountActive`: a key-file account is the active credential (the Credential Manager key never switches).
FailoverDecision decideFailover(const ProviderFailure& failure, bool keyFileAccountActive);

}  // namespace mg::ai
