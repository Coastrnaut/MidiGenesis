// MG-2580 (backlog.r8_307.ac01; extends MG-590, with MG-2299). Qt-free, offline, no provider is contacted.
// Spec: specs/2580-mg-2580-extends-mg-590-connection-status-and-fallback-privacy-provid.
// The studio's connection status tells a remote provider's timeout ("no answer in time") apart from a connection failure
// ("not reachable"), in the status text and in the announcement; both keep the offline fallback and Retry, and Retry is a
// check of the same provider. The local provider keeps its MG-2299 names. A planted MG-590 mapping (a timeout shown as
// "not reachable") must fail the same assertions.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <string>

#include "midigenesis/ai/connection_status.h"

using namespace mg::ai;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

struct Seen {
    std::string status;
    std::string announcement;
    bool fallback = false;
    bool retry = false;
    std::string cause;
};

// What the studio screen shows after one failure of a connected provider.
using Show = std::function<Seen(ProviderKind, const char* label, FailureKind)>;

Seen real(ProviderKind kind, const char* label, FailureKind k) {
    ConnectionStatusMachine m;
    m.connectRequested(kind, label, "mock-model");
    m.connected("mock-model");
    const auto t = m.failed(makeFailure(k, "code.mock", "planted message text"));
    Seen s;
    s.status = connectionStatusText(t.status);
    s.announcement = t.announcement ? t.announcement->text : std::string();
    s.fallback = t.status.offlineFallback;
    s.retry = t.status.retryAvailable;
    s.cause = std::string(connectionCauseName(t.status.cause));
    return s;
}

bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }

int assertions(const Show& show) {
    const Seen timeout = show(ProviderKind::Claude, "Claude", FailureKind::Timeout);
    const Seen network = show(ProviderKind::Claude, "Claude", FailureKind::Network);
    CHECK(timeout.status == "AI: error (no answer in time), working offline");
    CHECK(network.status == "AI: error (not reachable), working offline");
    CHECK(timeout.status != network.status);
    CHECK(has(timeout.announcement, "Claude did not answer in time") && has(timeout.announcement, "continues offline"));
    CHECK(!has(timeout.announcement, "could not be reached"));
    CHECK(has(network.announcement, "Claude could not be reached"));
    CHECK(timeout.announcement != network.announcement);
    CHECK(timeout.cause == "timeout" && network.cause == "network");
    CHECK(timeout.fallback && timeout.retry && network.fallback && network.retry);
    CHECK(!has(timeout.announcement, "planted message text"));  // failure messages are never copied
    // The local provider keeps its MG-2299 names.
    const Seen localT = show(ProviderKind::LocalCompatible, "Local model", FailureKind::Timeout);
    const Seen localN = show(ProviderKind::LocalCompatible, "Local model", FailureKind::Network);
    CHECK(localT.status == "AI: error (local model slow), working offline");
    CHECK(localN.status == "AI: error (local model unavailable), working offline");
    return 0;
}

}  // namespace

MG_TEST_MAIN(connection_timeout_check) {
    if (assertions(real)) return 1;
    std::printf("remote timeout: %s\nremote network: %s\n", real(ProviderKind::Claude, "Claude", FailureKind::Timeout).status.c_str(),
                real(ProviderKind::Claude, "Claude", FailureKind::Network).status.c_str());

    // Retry after a timeout: one check of the SAME provider, nothing resent, no switch.
    {
        ConnectionStatusMachine m;
        m.connectRequested(ProviderKind::Claude, "Claude", "mock-model");
        m.connected("mock-model");
        (void)m.failed(makeFailure(FailureKind::Timeout, "net.timeout", "x"));
        const auto r = m.retryRequested();
        CHECK(r.changed && r.action == ConnectionAction::CheckConnection);
        CHECK(r.status.provider == ProviderKind::Claude && !r.resendsRequest && !r.switchesProvider);
        CHECK(!m.retryRequested().changed);  // a check is already running
    }

    // Planted: the MG-590 mapping, where a remote timeout reads as a connection failure.
    const Show mg590 = [](ProviderKind kind, const char* label, FailureKind k) {
        return real(kind, label, (k == FailureKind::Timeout && kind != ProviderKind::LocalCompatible) ? FailureKind::Network : k);
    };
    std::fprintf(stderr, "(planted MG-590 mapping follows: one CHECK failure is expected)\n");
    CHECK(assertions(mg590) != 0);
    std::printf("connection_timeout_check: OK\n");
    return 0;
}
