// Qt-free MG-590 connection status check (mg_core only; every preset including core-only): every transition of the
// AI connection state machine, the failure mapping shared with MG-493, announced (never silent) offline fallback,
// one-click Retry that checks the SAME provider and never resends a request or switches provider.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/connection_status.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::ai;

namespace {
bool safe(const ConnectionTransition& t) { return !t.resendsRequest && !t.switchesProvider; }
bool contains(const std::string& s, const char* what) { return s.find(what) != std::string::npos; }
}  // namespace

MG_TEST_MAIN(connection_status_check) {
    // Initial: offline, not connected, no Retry.
    ConnectionStatusMachine m;
    CHECK(m.status().state == ConnectionState::Offline);
    CHECK(m.status().cause == ConnectionCause::NotConnected);
    CHECK(!m.status().retryAvailable);
    CHECK(connectionStatusText(m.status()) == "AI: offline");

    // Nothing chosen: failures, success and Retry are ignored (no announcement).
    CHECK(!m.failed(makeFailure(FailureKind::RateLimited, "http.429", "x", 429)).changed);
    CHECK(!m.connected("m").changed);
    CHECK(!m.retryRequested().changed);
    CHECK(!m.budgetStopped().changed);

    // offline -> connecting -> connected <model>
    auto t = m.connectRequested(ProviderKind::Claude, "Claude", "claude-test-model");
    CHECK(t.changed && safe(t) && t.status.state == ConnectionState::Connecting && t.announcement);
    CHECK(t.announcement->level == AnnouncementLevel::Polite);
    CHECK(contains(connectionStatusText(m.status()), "connecting to Claude"));
    t = m.connected("claude-test-model");
    CHECK(t.changed && t.status.state == ConnectionState::Connected && t.announcement);
    CHECK(connectionStatusText(m.status()) == "AI: connected, Claude, claude-test-model");
    CHECK(!m.connected("claude-test-model").changed);  // repeated success: no repeated announcement

    // Request-level failures leave the connection as it is.
    for (auto k : {FailureKind::InvalidRequest, FailureKind::Refusal, FailureKind::MalformedResponse, FailureKind::ContextExhausted,
                   FailureKind::Unsupported, FailureKind::Cancelled}) {
        CHECK(!connectionConsequence(makeFailure(k, "c", "m")));
        CHECK(!m.failed(makeFailure(k, "c", "m")).changed);
    }
    // MG-4314: a text that is too long is refused on this computer; the provider did not refuse the connection.
    CHECK(!m.failed(makeFailure(FailureKind::PolicyRefused, "privacy.text_too_long", "m")).changed);
    CHECK(m.status().state == ConnectionState::Connected);

    // Every connection-ending failure: announced (assertive), offline fallback, Retry, provider unchanged.
    struct Case { FailureKind kind; int http; ConnectionState state; ConnectionCause cause; const char* text; };
    const Case cases[] = {
        {FailureKind::Authentication, 401, ConnectionState::Error, ConnectionCause::InvalidKey, "error (invalid or missing key)"},
        {FailureKind::Permission, 403, ConnectionState::Error, ConnectionCause::InvalidKey, "error (invalid or missing key)"},
        {FailureKind::CredentialMissing, 0, ConnectionState::Error, ConnectionCause::InvalidKey, "error (invalid or missing key)"},
        {FailureKind::RateLimited, 429, ConnectionState::Paused, ConnectionCause::RateLimited, "paused (rate limit)"},
        {FailureKind::SpendLimit, 402, ConnectionState::Paused, ConnectionCause::BudgetStop, "paused (budget limit)"},
        {FailureKind::LimitExceeded, 0, ConnectionState::Paused, ConnectionCause::BudgetStop, "paused (budget limit)"},
        {FailureKind::Overloaded, 529, ConnectionState::Paused, ConnectionCause::Outage, "paused (provider unavailable)"},
        {FailureKind::ServerError, 500, ConnectionState::Error, ConnectionCause::Outage, "error (provider unavailable)"},
        {FailureKind::Network, 0, ConnectionState::Error, ConnectionCause::Network, "error (not reachable)"},
        {FailureKind::Timeout, 0, ConnectionState::Error, ConnectionCause::Timeout, "error (no answer in time)"},  // MG-2580
        {FailureKind::NotFound, 404, ConnectionState::Error, ConnectionCause::Other, "error (provider refused)"},
        {FailureKind::ConsentRequired, 0, ConnectionState::Offline, ConnectionCause::ConsentMissing, "consent needed for Claude"},
    };
    for (const auto& c : cases) {
        ConnectionStatusMachine k;
        CHECK(k.connectRequested(ProviderKind::Claude, "Claude", "claude-test-model").changed);
        CHECK(k.connected("claude-test-model").changed);
        auto f = makeFailure(c.kind, "code." + std::to_string(int(c.kind)), "message text that must not be copied", c.http, c.kind == FailureKind::RateLimited ? 30000 : -1);
        t = k.failed(f);
        CHECK(t.changed && safe(t));
        CHECK(t.status.state == c.state);
        CHECK(t.status.cause == c.cause);
        CHECK(t.status.offlineFallback);
        CHECK(t.status.retryAvailable);
        CHECK(t.status.provider == ProviderKind::Claude);  // never switched
        CHECK(t.status.httpStatus == c.http);
        CHECK(t.announcement && t.announcement->level == AnnouncementLevel::Assertive);
        CHECK(contains(t.announcement->text, "continues offline"));
        CHECK(contains(t.announcement->text, "nothing was resent"));
        CHECK(contains(t.announcement->text, "Retry"));
        CHECK(!contains(t.announcement->text, "message text"));
        CHECK(contains(connectionStatusText(k.status()), c.text));
        if (c.kind == FailureKind::RateLimited) CHECK(contains(t.announcement->text, "30 s"));
        CHECK(t.action == ConnectionAction::None);  // nothing happens automatically
        // The same failure again is not announced twice.
        CHECK(!k.failed(f).changed);
        // One-click Retry: a CHECK of the same provider, never a resend.
        t = k.retryRequested();
        CHECK(t.changed && safe(t));
        CHECK(t.action == ConnectionAction::CheckConnection);
        CHECK(t.status.state == ConnectionState::Connecting);
        CHECK(t.status.provider == ProviderKind::Claude);
        CHECK(t.status.offlineFallback);   // still offline until the check succeeds
        CHECK(!t.status.retryAvailable);   // one check at a time
        CHECK(!k.retryRequested().changed);
        // Retry fails again -> back to the failure state with Retry.
        t = k.failed(f);
        CHECK(t.changed && t.status.state == c.state && t.status.retryAvailable && t.announcement);
        // Retry succeeds -> connected, fallback cleared.
        CHECK(k.retryRequested().changed);
        t = k.connected("claude-test-model");
        CHECK(t.changed && t.status.state == ConnectionState::Connected && !t.status.offlineFallback && !t.status.retryAvailable);
        CHECK(t.status.failureCode.empty());
    }

    // MG-493 agreement: every pause decision is a Paused state.
    for (auto k : {FailureKind::RateLimited, FailureKind::SpendLimit, FailureKind::Overloaded}) {
        auto c = connectionConsequence(makeFailure(k, "c", "m", 429));
        CHECK(c && c->state == ConnectionState::Paused);
    }

    // Local budget stop (MG-485): paused, budget, announced.
    {
        ConnectionStatusMachine k;
        k.connectRequested(ProviderKind::LocalCompatible, "Local model", "qwen/qwen3.8-27b");
        k.connected("qwen/qwen3.8-27b");
        t = k.budgetStopped();
        CHECK(t.changed && safe(t) && t.status.state == ConnectionState::Paused && t.status.cause == ConnectionCause::BudgetStop);
        CHECK(t.status.offlineFallback && t.status.retryAvailable && t.announcement && t.announcement->level == AnnouncementLevel::Assertive);
        CHECK(t.status.provider == ProviderKind::LocalCompatible);
        CHECK(!k.budgetStopped().changed);
    }

    // Connecting failure (first connection) also falls back with Retry.
    {
        ConnectionStatusMachine k;
        k.connectRequested(ProviderKind::LocalCompatible, "Local model", "test-model");
        t = k.failed(makeFailure(FailureKind::Network, "net.unreachable", "x"));
        CHECK(t.changed && t.status.state == ConnectionState::Error && t.status.offlineFallback && t.status.retryAvailable);
    }

    // The person chooses offline: announced politely, no Retry, provider cleared; a later failure is ignored.
    {
        ConnectionStatusMachine k;
        k.connectRequested(ProviderKind::Claude, "Claude", "claude-test-model");
        k.failed(makeFailure(FailureKind::RateLimited, "http.429", "x", 429));
        t = k.wentOffline();
        CHECK(t.changed && t.status.state == ConnectionState::Offline && t.status.cause == ConnectionCause::UserOffline);
        CHECK(!t.status.retryAvailable && !t.status.offlineFallback && t.announcement && t.announcement->level == AnnouncementLevel::Polite);
        CHECK(connectionStatusText(k.status()) == "AI: offline (your choice)");
        CHECK(!k.wentOffline().changed);
        CHECK(!k.failed(makeFailure(FailureKind::RateLimited, "http.429", "x", 429)).changed);
        CHECK(!k.retryRequested().changed);
        // connectRequested with the offline provider is the same as going offline.
        CHECK(!k.connectRequested(ProviderKind::Offline, "", "").changed);
    }

    // Every change bumps the sequence; names are stable.
    {
        ConnectionStatusMachine k;
        const auto s0 = k.status().sequence;
        k.connectRequested(ProviderKind::Claude, "Claude", "m");
        CHECK(k.status().sequence == s0 + 1);
        CHECK(connectionStateName(ConnectionState::Paused) == "paused");
        CHECK(connectionCauseName(ConnectionCause::BudgetStop) == "budget_stop");
    }

    std::puts("connection_status_check: OK");
    return 0;
}
