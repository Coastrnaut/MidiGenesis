// Provider failover policy (MG-493). See include/midigenesis/ai/failover_policy.h.
#include "midigenesis/ai/failover_policy.h"

namespace mg::ai {

std::string_view failoverActionName(FailoverAction a) {
    switch (a) {
        case FailoverAction::None: return "none";
        case FailoverAction::KeyFailover: return "key_failover";
        case FailoverAction::Pause: return "pause";
        case FailoverAction::Fail: return "fail";
    }
    return "fail";
}

std::string_view pauseReasonName(PauseReason r) {
    switch (r) {
        case PauseReason::RateLimited: return "rate_limited";
        case PauseReason::SpendLimit: return "spend_limit";
        case PauseReason::Overloaded: return "overloaded";
    }
    return "rate_limited";
}
std::optional<PauseReason> pauseReasonFromName(std::string_view name) {
    for (PauseReason r : {PauseReason::RateLimited, PauseReason::SpendLimit, PauseReason::Overloaded})
        if (pauseReasonName(r) == name) return r;
    return std::nullopt;
}

std::string_view pauseChoiceName(PauseChoice c) {
    switch (c) {
        case PauseChoice::WaitAndRetry: return "wait_and_retry";
        case PauseChoice::ContinueOffline: return "continue_offline";
        case PauseChoice::SwitchProvider: return "switch_provider";
        case PauseChoice::Cancel: return "cancel";
    }
    return "cancel";
}
std::optional<PauseChoice> pauseChoiceFromName(std::string_view name) {
    for (PauseChoice c : {PauseChoice::WaitAndRetry, PauseChoice::ContinueOffline, PauseChoice::SwitchProvider, PauseChoice::Cancel})
        if (pauseChoiceName(c) == name) return c;
    return std::nullopt;
}

FailoverDecision decideFailover(const ProviderFailure& f, bool keyFileAccountActive) {
    FailoverDecision d;
    switch (f.kind) {
        case FailureKind::None:
            d.action = FailoverAction::None;
            return d;
        case FailureKind::Authentication:
        case FailureKind::Permission:
            // Existing behaviour (key-file amendment): only a rejected key-file account key moves to the next key-file
            // account of the same provider. The Credential Manager key never switches.
            if (keyFileAccountActive) {
                d.action = FailoverAction::KeyFailover;
                d.accountSwitchAllowed = true;
                d.explanation = "The key was rejected; the next usable key-file account of the same provider is tried.";
            } else {
                d.action = FailoverAction::Fail;
                d.explanation = "The key was rejected. Fix the key or choose another key source.";
            }
            return d;
        case FailureKind::RateLimited:
        case FailureKind::SpendLimit:
        case FailureKind::Overloaded:
            break;
        default:
            d.action = FailoverAction::Fail;
            d.explanation = "The request failed; nothing is retried or redirected automatically.";
            return d;
    }
    d.action = FailoverAction::Pause;
    d.reason = f.kind == FailureKind::RateLimited ? PauseReason::RateLimited
             : f.kind == FailureKind::SpendLimit  ? PauseReason::SpendLimit
                                                  : PauseReason::Overloaded;
    d.retryAfterMs = f.retryAfterMs;
    d.choices = {PauseChoice::WaitAndRetry, PauseChoice::ContinueOffline, PauseChoice::SwitchProvider, PauseChoice::Cancel};
    switch (*d.reason) {
        case PauseReason::RateLimited:
            d.explanation = "The provider's rate limit was reached. The work is paused: wait and retry with the same provider, "
                            "continue offline, switch this unfinished work to another provider, or cancel.";
            break;
        case PauseReason::SpendLimit:
            d.explanation = "A spend limit was reached. Retrying only helps after the limit is raised or resets. The work is "
                            "paused: wait and retry with the same provider, continue offline, switch this unfinished work to "
                            "another provider, or cancel.";
            break;
        case PauseReason::Overloaded:
            d.explanation = "The provider is temporarily overloaded. The work is paused: wait and retry with the same provider, "
                            "continue offline, switch this unfinished work to another provider, or cancel.";
            break;
    }
    return d;
}

}  // namespace mg::ai
