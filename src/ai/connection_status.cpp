// AI connection status (MG-590). Contract: specs/590-mg-590-connection-status-and-fallback/contracts/connection-status.md.
#include "midigenesis/ai/connection_status.h"

#include <utility>

#include "midigenesis/ai/failover_policy.h"

namespace mg::ai {

std::string_view connectionStateName(ConnectionState s) {
    switch (s) {
        case ConnectionState::Offline: return "offline";
        case ConnectionState::Connecting: return "connecting";
        case ConnectionState::Connected: return "connected";
        case ConnectionState::Paused: return "paused";
        case ConnectionState::Error: return "error";
    }
    return "offline";
}

std::string_view connectionCauseName(ConnectionCause c) {
    switch (c) {
        case ConnectionCause::None: return "none";
        case ConnectionCause::NotConnected: return "not_connected";
        case ConnectionCause::UserOffline: return "user_offline";
        case ConnectionCause::ConsentMissing: return "consent_missing";
        case ConnectionCause::InvalidKey: return "invalid_key";
        case ConnectionCause::RateLimited: return "rate_limited";
        case ConnectionCause::BudgetStop: return "budget_stop";
        case ConnectionCause::Outage: return "outage";
        case ConnectionCause::Network: return "network";
        case ConnectionCause::Other: return "other";
    }
    return "other";
}

std::optional<FailureConsequence> connectionConsequence(const ProviderFailure& f) {
    // MG-493 decides what pauses (rate limit, spend limit, overload): those are Paused, never retried automatically.
    const auto d = decideFailover(f, false);
    if (d.action == FailoverAction::Pause && d.reason) {
        switch (*d.reason) {
            case PauseReason::RateLimited: return FailureConsequence{ConnectionState::Paused, ConnectionCause::RateLimited};
            case PauseReason::SpendLimit: return FailureConsequence{ConnectionState::Paused, ConnectionCause::BudgetStop};
            case PauseReason::Overloaded: return FailureConsequence{ConnectionState::Paused, ConnectionCause::Outage};
        }
    }
    switch (f.kind) {
        case FailureKind::Authentication:
        case FailureKind::Permission:
        case FailureKind::CredentialMissing: return FailureConsequence{ConnectionState::Error, ConnectionCause::InvalidKey};
        case FailureKind::RateLimited: return FailureConsequence{ConnectionState::Paused, ConnectionCause::RateLimited};
        case FailureKind::SpendLimit:
        case FailureKind::LimitExceeded: return FailureConsequence{ConnectionState::Paused, ConnectionCause::BudgetStop};
        case FailureKind::Overloaded:
        case FailureKind::ServerError: return FailureConsequence{ConnectionState::Error, ConnectionCause::Outage};
        case FailureKind::Network:
        case FailureKind::Timeout: return FailureConsequence{ConnectionState::Error, ConnectionCause::Network};
        case FailureKind::ConsentRequired: return FailureConsequence{ConnectionState::Offline, ConnectionCause::ConsentMissing};
        case FailureKind::Offline:
        case FailureKind::PolicyRefused:
        case FailureKind::RemoteFallbackRefused:
        case FailureKind::NotFound: return FailureConsequence{ConnectionState::Error, ConnectionCause::Other};
        // Request-level outcomes: the connection itself is fine (or the person cancelled).
        case FailureKind::None:
        case FailureKind::InvalidRequest:
        case FailureKind::Cancelled:
        case FailureKind::MalformedResponse:
        case FailureKind::Refusal:
        case FailureKind::Unsupported:
        case FailureKind::ContextExhausted: return std::nullopt;
    }
    return std::nullopt;
}

namespace {

std::string causeText(ConnectionCause c) {
    switch (c) {
        case ConnectionCause::InvalidKey: return "invalid or missing key";
        case ConnectionCause::RateLimited: return "rate limit";
        case ConnectionCause::BudgetStop: return "budget limit";
        case ConnectionCause::Outage: return "provider unavailable";
        case ConnectionCause::Network: return "not reachable";
        case ConnectionCause::ConsentMissing: return "consent needed";
        case ConnectionCause::UserOffline: return "your choice";
        case ConnectionCause::Other: return "provider refused";
        case ConnectionCause::None:
        case ConnectionCause::NotConnected: return "";
    }
    return "";
}

std::string label(const ConnectionStatus& s) { return s.providerLabel.empty() ? std::string("the AI provider") : s.providerLabel; }

}  // namespace

std::string connectionStatusText(const ConnectionStatus& s) {
    switch (s.state) {
        case ConnectionState::Offline:
            if (s.cause == ConnectionCause::ConsentMissing) return "AI: offline, consent needed for " + label(s);
            if (s.cause == ConnectionCause::UserOffline) return "AI: offline (your choice)";
            return "AI: offline";
        case ConnectionState::Connecting:
            return "AI: connecting to " + label(s) + (s.model.empty() ? std::string() : ", " + s.model);
        case ConnectionState::Connected:
            return "AI: connected, " + label(s) + (s.model.empty() ? std::string() : ", " + s.model);
        case ConnectionState::Paused: return "AI: paused (" + causeText(s.cause) + "), working offline";
        case ConnectionState::Error: return "AI: error (" + causeText(s.cause) + "), working offline";
    }
    return "AI: offline";
}

ConnectionTransition ConnectionStatusMachine::apply(ConnectionStatus next, std::optional<ConnectionAnnouncement> a, ConnectionAction action) {
    ConnectionTransition t;
    const bool same = next.state == status_.state && next.cause == status_.cause && next.provider == status_.provider &&
                      next.model == status_.model && next.offlineFallback == status_.offlineFallback &&
                      next.retryAvailable == status_.retryAvailable && next.failureCode == status_.failureCode;
    if (same && action == ConnectionAction::None) {
        t.status = status_;
        return t;
    }
    next.sequence = status_.sequence + 1;
    status_ = std::move(next);
    t.changed = true;
    t.status = status_;
    t.announcement = std::move(a);
    t.action = action;
    return t;
}

ConnectionTransition ConnectionStatusMachine::connectRequested(ProviderKind provider, std::string providerLabel, std::string model) {
    if (provider == ProviderKind::Offline) return wentOffline();
    ConnectionStatus n;
    n.state = ConnectionState::Connecting;
    n.cause = ConnectionCause::None;
    n.provider = provider;
    n.providerLabel = std::move(providerLabel);
    n.model = std::move(model);
    n.offlineFallback = false;
    n.retryAvailable = false;
    return apply(n, ConnectionAnnouncement{AnnouncementLevel::Polite, "Connecting to " + label(n) + "."});
}

ConnectionTransition ConnectionStatusMachine::connected(std::string model) {
    if (status_.provider == ProviderKind::Offline) return apply(status_, std::nullopt);  // nothing chosen: ignored
    ConnectionStatus n = status_;
    n.state = ConnectionState::Connected;
    n.cause = ConnectionCause::None;
    if (!model.empty()) n.model = std::move(model);
    n.failureCode.clear();
    n.httpStatus = 0;
    n.retryAfterMs = -1;
    n.offlineFallback = false;
    n.retryAvailable = false;
    const bool wasConnected = status_.state == ConnectionState::Connected;
    std::optional<ConnectionAnnouncement> a;
    if (!wasConnected) a = ConnectionAnnouncement{AnnouncementLevel::Polite, "AI connected: " + label(n) + (n.model.empty() ? "" : ", " + n.model) + "."};
    return apply(n, a);
}

ConnectionTransition ConnectionStatusMachine::failed(const ProviderFailure& f) {
    if (status_.provider == ProviderKind::Offline) return apply(status_, std::nullopt);
    const auto c = connectionConsequence(f);
    if (!c) return apply(status_, std::nullopt);  // request-level failure: the connection is unchanged
    ConnectionStatus n = status_;
    n.state = c->state;
    n.cause = c->cause;
    n.failureCode = f.code;
    n.httpStatus = f.httpStatus;
    n.retryAfterMs = f.retryAfterMs;
    n.offlineFallback = true;
    n.retryAvailable = true;
    std::string what;
    switch (c->cause) {
        case ConnectionCause::InvalidKey: what = label(n) + " did not accept the key"; break;
        case ConnectionCause::RateLimited: what = label(n) + " reached its rate limit"; break;
        case ConnectionCause::BudgetStop: what = label(n) + " stopped at a budget limit"; break;
        case ConnectionCause::Outage: what = label(n) + " is unavailable at the moment"; break;
        case ConnectionCause::Network: what = label(n) + " could not be reached"; break;
        case ConnectionCause::ConsentMissing: what = label(n) + " needs your consent first"; break;
        default: what = label(n) + " refused the connection"; break;
    }
    std::string text = what + ". MidiGenesis continues offline; nothing was resent and no other provider was used.";
    if (n.retryAfterMs >= 0) text += " The provider suggests waiting " + std::to_string((n.retryAfterMs + 999) / 1000) + " s.";
    text += " Choose Retry to check again.";
    return apply(n, ConnectionAnnouncement{AnnouncementLevel::Assertive, text});
}

ConnectionTransition ConnectionStatusMachine::budgetStopped() {
    if (status_.provider == ProviderKind::Offline) return apply(status_, std::nullopt);
    ConnectionStatus n = status_;
    n.state = ConnectionState::Paused;
    n.cause = ConnectionCause::BudgetStop;
    n.failureCode = "ws.budget.exceeded";
    n.httpStatus = 0;
    n.retryAfterMs = -1;
    n.offlineFallback = true;
    n.retryAvailable = true;
    return apply(n, ConnectionAnnouncement{AnnouncementLevel::Assertive,
                                           "The AI budget for this song is used up. MidiGenesis continues offline; nothing was resent. "
                                           "Raise the budget, then choose Retry."});
}

ConnectionTransition ConnectionStatusMachine::retryRequested() {
    if (!status_.retryAvailable || status_.state == ConnectionState::Connecting || status_.provider == ProviderKind::Offline)
        return apply(status_, std::nullopt);
    ConnectionStatus n = status_;
    n.state = ConnectionState::Connecting;
    n.retryAvailable = false;  // one check at a time; the fallback stays until the check succeeds
    return apply(n, ConnectionAnnouncement{AnnouncementLevel::Polite, "Checking " + label(n) + " again."}, ConnectionAction::CheckConnection);
}

ConnectionTransition ConnectionStatusMachine::wentOffline() {
    ConnectionStatus n;
    n.state = ConnectionState::Offline;
    n.cause = ConnectionCause::UserOffline;
    n.provider = ProviderKind::Offline;
    std::optional<ConnectionAnnouncement> a;
    if (status_.state != ConnectionState::Offline || status_.cause != ConnectionCause::UserOffline)
        a = ConnectionAnnouncement{AnnouncementLevel::Polite, "AI is off: working offline."};
    return apply(n, a);
}

// MG-660 (R6-047) stubs (T002); implemented in T010/T013.
AddressClass classifyAddress(std::string_view) { return AddressClass::Loopback; }
std::string_view addressClassName(AddressClass c) {
    switch (c) {
        case AddressClass::Loopback: return "loopback";
        case AddressClass::Wildcard: return "wildcard";
        case AddressClass::NonLoopback: return "non_loopback";
        case AddressClass::Invalid: return "invalid";
    }
    return "invalid";
}
std::vector<ConnectionWarning> localBindWarnings(const BindObservation&) { return {}; }
const std::vector<std::string>& relayHostSuffixes() {
    static const std::vector<std::string> v;
    return v;
}
std::vector<ConnectionWarning> auditHosts(const std::vector<std::string>&) { return {}; }

}  // namespace mg::ai
