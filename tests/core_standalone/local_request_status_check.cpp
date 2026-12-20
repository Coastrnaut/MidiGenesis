// MG-2299 (R8-026, extends MG-062): the AI status names three separate states of a local model request - unavailable
// (no server / connection refused), slow (timed out) and cancelled (the person cancelled) - instead of one "not
// reachable" and a silent cancel. Remote providers keep their MG-590 texts. Planted failures only; nothing is contacted.
// Registered as backlog.r8_026.ac01 (tests/privacy_provider.cmake). Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/ai/connection_status.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::ai;

namespace {
bool safe(const ConnectionTransition& t) { return !t.resendsRequest && !t.switchesProvider; }
bool has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }
const char* kSecret = "PLANTED-message sk-ant-0000 prompt text";
ProviderFailure planted(FailureKind k) { return makeFailure(k, "code.local", kSecret); }

ConnectionStatusMachine connectedLocal() {
    ConnectionStatusMachine m;
    m.connectRequested(ProviderKind::LocalCompatible, "Local model", "qwen/test-model");
    m.connected("qwen/test-model");
    return m;
}
}  // namespace

MG_TEST_MAIN(local_request_status_check) {
    std::set<std::string> texts;

    // Unavailable: network failure of the local provider.
    {
        auto m = connectedLocal();
        auto t = m.failed(planted(FailureKind::Network));
        CHECK(t.changed && safe(t));
        CHECK(t.status.state == ConnectionState::Error && t.status.cause == ConnectionCause::LocalUnavailable);
        CHECK(connectionCauseName(t.status.cause) == "local_unavailable");
        const auto text = connectionStatusText(t.status);
        CHECK(text == "AI: error (local model unavailable), working offline");
        CHECK(t.announcement && t.announcement->level == AnnouncementLevel::Assertive);
        CHECK(has(t.announcement->text, "unavailable") && has(t.announcement->text, "nothing was resent and no other provider was used"));
        CHECK(!has(t.announcement->text, "PLANTED") && !has(t.announcement->text, "sk-ant"));
        CHECK(t.status.retryAvailable && t.status.offlineFallback);
        texts.insert(text);
        // The same failure again: no change, no second announcement.
        CHECK(!m.failed(planted(FailureKind::Network)).changed);
        // A different local failure replaces the cause and is announced.
        auto s = m.failed(planted(FailureKind::Timeout));
        CHECK(s.changed && s.announcement && s.status.cause == ConnectionCause::LocalSlow);
    }
    // Slow: timeout of the local provider.
    {
        auto m = connectedLocal();
        auto t = m.failed(planted(FailureKind::Timeout));
        CHECK(t.changed && safe(t));
        CHECK(t.status.state == ConnectionState::Error && t.status.cause == ConnectionCause::LocalSlow);
        CHECK(connectionCauseName(t.status.cause) == "local_slow");
        const auto text = connectionStatusText(t.status);
        CHECK(text == "AI: error (local model slow), working offline");
        CHECK(t.announcement && t.announcement->level == AnnouncementLevel::Assertive);
        CHECK(has(t.announcement->text, "slow") && has(t.announcement->text, "did not answer in time"));
        CHECK(has(t.announcement->text, "nothing was resent and no other provider was used"));
        CHECK(!has(t.announcement->text, "PLANTED"));
        texts.insert(text);
        // Retry checks the same provider and is never a resend.
        auto r = m.retryRequested();
        CHECK(r.changed && safe(r) && r.action == ConnectionAction::CheckConnection && r.status.provider == ProviderKind::LocalCompatible);
    }
    // Cancelled: the person cancelled a request of the connected local provider.
    {
        auto m = connectedLocal();
        auto t = m.failed(planted(FailureKind::Cancelled));
        CHECK(t.changed && safe(t));
        CHECK(t.status.state == ConnectionState::Connected && t.status.lastRequestCancelled);
        CHECK(!t.status.retryAvailable && !t.status.offlineFallback);
        const auto text = connectionStatusText(t.status);
        CHECK(text == "AI: connected, Local model, qwen/test-model (last request cancelled)");
        CHECK(t.announcement && t.announcement->level == AnnouncementLevel::Polite);
        CHECK(has(t.announcement->text, "cancelled") && has(t.announcement->text, "Nothing was resent"));
        CHECK(!has(t.announcement->text, "PLANTED"));
        texts.insert(text);
        CHECK(!m.failed(planted(FailureKind::Cancelled)).changed);  // second cancel: no repeated announcement
        auto ok = m.connected("qwen/test-model");                    // a later success clears the mark
        CHECK(ok.changed && !ok.status.lastRequestCancelled && !ok.announcement);
        CHECK(connectionStatusText(ok.status) == "AI: connected, Local model, qwen/test-model");
        m.failed(planted(FailureKind::Cancelled));
        auto net = m.failed(planted(FailureKind::Network));  // a failure clears it too
        CHECK(!net.status.lastRequestCancelled && net.status.cause == ConnectionCause::LocalUnavailable);
    }
    // No model id known: the mark follows the label.
    {
        ConnectionStatusMachine m;
        m.connectRequested(ProviderKind::LocalCompatible, "Local model", "");
        m.connected("");
        auto t = m.failed(planted(FailureKind::Cancelled));
        CHECK(connectionStatusText(t.status) == "AI: connected, Local model (last request cancelled)");
    }
    // Cancel while not connected (connecting, error) or after choosing offline: unchanged, silent.
    {
        ConnectionStatusMachine m;
        m.connectRequested(ProviderKind::LocalCompatible, "Local model", "qwen/test-model");
        CHECK(!m.failed(planted(FailureKind::Cancelled)).changed);
        m.failed(planted(FailureKind::Network));
        CHECK(!m.failed(planted(FailureKind::Cancelled)).changed);
        m.wentOffline();
        CHECK(!m.failed(planted(FailureKind::Cancelled)).changed);
        CHECK(!m.failed(planted(FailureKind::Timeout)).changed);
        CHECK(connectionStatusText(m.status()) == "AI: offline (your choice)");
    }
    // The three local states are pairwise different (the MG-062 / MG-590 mapping collapsed two and dropped the third).
    CHECK(texts.size() == 3);

    // Remote providers keep the MG-590 texts.
    for (auto k : {FailureKind::Network, FailureKind::Timeout}) {
        ConnectionStatusMachine m;
        m.connectRequested(ProviderKind::Claude, "Claude", "claude-test-model");
        m.connected("claude-test-model");
        auto t = m.failed(planted(k));
        CHECK(t.status.cause == ConnectionCause::Network);
        CHECK(connectionStatusText(t.status) == "AI: error (not reachable), working offline");
    }
    {
        ConnectionStatusMachine m;
        m.connectRequested(ProviderKind::Claude, "Claude", "claude-test-model");
        m.connected("claude-test-model");
        CHECK(!m.failed(planted(FailureKind::Cancelled)).changed);
        CHECK(!m.status().lastRequestCancelled);
    }

    std::printf("local_request_status_check: OK\n");
    return 0;
}
