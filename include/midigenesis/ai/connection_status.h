#pragma once
// AI connection status (MG-590). Contract: specs/590-mg-590-connection-status-and-fallback/contracts/connection-status.md.
// One state machine for the studio's persistent connection indicator: offline, connecting, connected <model>, paused
// (rate limit or budget) and error. A provider failure that ends the connection (invalid key, rate limit, outage, budget
// stop) moves the studio to the offline fallback, which is always announced (never silent) and offers one-click Retry.
// Retry asks the host to CHECK the same provider again; it never resends a request, never picks another provider and
// never switches accounts. Paused requests stay pending in the MG-493 pause log until the person resolves them
// (wait and retry reserves a new MG-485 attempt; MG-494 decides who retries). Part of mg_core: no Qt, no network, no
// prompt or key text (failure messages are not copied; only kinds, codes and HTTP status).
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"

namespace mg::ai {

enum class ConnectionState { Offline, Connecting, Connected, Paused, Error };
// Why the studio is (or fell back to) offline / paused / in error.
// MG-2299: LocalUnavailable / LocalSlow are used only for the local (loopback) provider kind: a network failure there
// means the local model server is not running or refused the connection, a timeout means it did not answer in time.
enum class ConnectionCause { None, NotConnected, UserOffline, ConsentMissing, InvalidKey, RateLimited, BudgetStop, Outage, Network, Other,
                             LocalUnavailable, LocalSlow,
                             // MG-2580: a remote provider did not answer in time ("no answer in time"), told apart from
                             // Network ("not reachable": the provider could not be reached at all).
                             Timeout };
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
    // MG-2299: the person cancelled the last request of a connected local provider; the status text names it and every
    // other transition clears it. Never set for remote providers.
    bool lastRequestCancelled = false;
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
// MG-2451: "" for 0; "; 1 request with no known outcome, not resent"; "; N requests with no known outcome, not resent".
// The count is the song's unknown and response-incomplete requests (RequestJournal::pendingDecisions); never-sent ones
// are not counted. A restored connection keeps showing them: they stay uncertain until the person decides.
std::string uncertainRequestsNote(std::size_t uncertainRequests);
// MG-2451: connectionStatusText(s) followed by uncertainRequestsNote(n); with 0 exactly connectionStatusText(s).
std::string connectionStatusText(const ConnectionStatus& s, std::size_t uncertainRequests);

// MG-4286: a failure with this code means that the chosen account cannot be used, so nobody was asked. Its message is the
// reason for the person (account, key file, no other key used) and is part of the announcement.
inline constexpr const char* kAccountUnusableCode = "status.account_unusable";

class ConnectionStatusMachine {
public:
    const ConnectionStatus& status() const { return status_; }

    // The person chose a provider and the host starts connecting (consent already given). Offline provider: goes offline.
    ConnectionTransition connectRequested(ProviderKind provider, std::string providerLabel, std::string model);
    // A status check or request succeeded for the current provider.
    ConnectionTransition connected(std::string model);
    // A provider failure for the current provider (request or status check). MG-2299: for the local provider kind a
    // Network failure gives LocalUnavailable, a Timeout LocalSlow, and a Cancelled failure while Connected sets the
    // lastRequestCancelled mark (one polite announcement; the connection is kept). Remote providers are unchanged.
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

// MG-660 (R6-047) loopback-bind check and relay audit. Pure: the caller supplies every address (name lookup and the OS
// connection table are host jobs); nothing here resolves a name, opens a socket or reads a system table.
// Loopback: 127.0.0.0/8, ::1 and ::ffff:127.0.0.0/104. Wildcard: 0.0.0.0 and :: (listens on every interface).
// Brackets and an IPv6 zone id (%...) are ignored. Anything unparseable is Invalid and treated as non-loopback.
enum class AddressClass { Loopback, Wildcard, NonLoopback, Invalid };
AddressClass classifyAddress(std::string_view address);
std::string_view addressClassName(AddressClass c);  // loopback | wildcard | non_loopback | invalid

struct BindObservation {
    std::string endpointHost;                    // host of the configured local endpoint (name or IP literal)
    std::vector<std::string> resolvedAddresses;  // what the host resolved to; empty + IP literal host -> the literal
    std::vector<std::string> listenAddresses;    // what the server listens on; empty = not known
};

// A warning is data, never a failure: code, the address or host concerned and one plain sentence (no secrets).
struct ConnectionWarning {
    std::string code;     // ai.local.bind_all_interfaces | ai.local.bind_non_loopback | ai.local.resolves_non_loopback |
                          // ai.local.bind_unknown | ai.host.relay_endpoint
    std::string subject;  // address or normalised host
    std::string text;
};

// Empty when the endpoint resolves only to loopback and every known listening address is loopback. A host name with no
// resolved addresses gives ai.local.bind_unknown (not proven loopback). Order: resolution warnings, then listening ones.
std::vector<ConnectionWarning> localBindWarnings(const BindObservation& obs);

// Public relay and tunnel services (fixed list): a host equal to one of these or ending in "." + one is a relay.
const std::vector<std::string>& relayHostSuffixes();
// Audits allowlisted and user-added hosts (bare hosts or origins; scheme, user info, port and path ignored): one
// ai.host.relay_endpoint warning per relay host, naming the service.
std::vector<ConnectionWarning> auditHosts(const std::vector<std::string>& hosts);

}  // namespace mg::ai
