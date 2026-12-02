#pragma once
// AI connection status (MG-590). Contract: specs/590-mg-590-connection-status-and-fallback/contracts/connection-status.md.
// One state machine for the studio's persistent connection indicator: offline, connecting, connected <model>, paused
// (rate limit or budget) and error. A provider failure that ends the connection (invalid key, rate limit, outage, budget
// stop) moves the studio to the offline fallback, which is always announced (never silent) and offers one-click Retry.
// Retry asks the host to CHECK the same provider again; it never resends a request, never picks another provider and
// never switches accounts. Paused requests stay pending in the MG-493 pause log until the person resolves them
// (wait and retry reserves a new MG-485 attempt; MG-494 decides who retries). Part of mg_core: no Qt, no network, no
// prompt or key text (failure messages are not copied; only kinds, codes and HTTP status).
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/ai/provider.h"

namespace mg::ai {

enum class ConnectionState { Offline, Connecting, Connected, Paused, Error };
// Why the studio is (or fell back to) offline / paused / in error.
enum class ConnectionCause { None, NotConnected, UserOffline, ConsentMissing, InvalidKey, RateLimited, BudgetStop, Outage, Network, Other };
enum class AnnouncementLevel { Polite, Assertive };

std::string_view connectionStateName(ConnectionState s);  // offline | connecting | connected | paused | error
std::string_view connectionCauseName(ConnectionCause c);  // none | not_connected | user_offline | consent_missing | ...

struct ConnectionStatus {
    ConnectionState state = ConnectionState::Offline;
    ConnectionCause cause = ConnectionCause::NotConnected;
    ProviderKind provider = ProviderKind::Offline;  // the provider the person chose (kept across failures)
    std::string providerLabel;                       // e.g. "Claude", "Local model"; fixed text from the host
    std::string model;                               // connected / last attempted model id
    std::string failureCode;                         // stable code of the last failure (no message text)
    int httpStatus = 0;
    int retryAfterMs = -1;   // shown, never acted on automatically
    bool offlineFallback = false;  // the studio works offline because of `cause`
    bool retryAvailable = false;   // the Retry button is offered
    std::uint64_t sequence = 0;    // increments on every change
};

struct ConnectionAnnouncement {
    AnnouncementLevel level = AnnouncementLevel::Polite;
    std::string text;
};

// The host's next step after a transition. CheckConnection: run a status check (e.g. the models list) of the SAME
// provider; never a resend of the failed request.
enum class ConnectionAction { None, CheckConnection };

struct ConnectionTransition {
    bool changed = false;
    ConnectionStatus status;
    std::optional<ConnectionAnnouncement> announcement;  // set for every change the person must know about
    ConnectionAction action = ConnectionAction::None;
    // Invariants checked by tests: never true.
    bool resendsRequest = false;
    bool switchesProvider = false;
};

// Maps a provider failure to the connection consequence. nullopt: a request-level failure (invalid request, refusal,
// malformed answer, context exhausted, unsupported, cancelled) that leaves the connection as it is.
struct FailureConsequence {
    ConnectionState state = ConnectionState::Error;
    ConnectionCause cause = ConnectionCause::Other;
};
std::optional<FailureConsequence> connectionConsequence(const ProviderFailure& f);

// Accessible status text: "AI: offline", "AI: connecting to Claude", "AI: connected, claude-opus-...",
// "AI: paused (rate limit), working offline", "AI: error (invalid key), working offline". Never colour-only.
std::string connectionStatusText(const ConnectionStatus& s);

class ConnectionStatusMachine {
public:
    const ConnectionStatus& status() const { return status_; }

    // The person chose a provider and the host starts connecting (consent already given). Offline provider: goes offline.
    ConnectionTransition connectRequested(ProviderKind provider, std::string providerLabel, std::string model);
    // A status check or request succeeded for the current provider.
    ConnectionTransition connected(std::string model);
    // A provider failure for the current provider (request or status check).
    ConnectionTransition failed(const ProviderFailure& f);
    // The workspace budget stopped further requests (MG-485 ws.budget.exceeded / MG-176 limit): paused, budget.
    ConnectionTransition budgetStopped();
    // One-click Retry: only from Paused, Error or an offline fallback; returns CheckConnection for the SAME provider.
    // Refused (changed == false) when there is nothing to retry or a check is already running.
    ConnectionTransition retryRequested();
    // The person chose to work offline (explicit); clears the fallback, no Retry.
    ConnectionTransition wentOffline();

private:
    ConnectionTransition apply(ConnectionStatus next, std::optional<ConnectionAnnouncement> a, ConnectionAction action = ConnectionAction::None);
    ConnectionStatus status_;
};

}  // namespace mg::ai
