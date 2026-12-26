// MG-660 (R6-047) Qt-free check core.r6_loopback_bind_check: a "local" model server that resolves to or listens on a
// non-loopback address raises a warning and needs consent whatever the profile says (claims-code item 9); a loopback
// only server raises nothing; Claude/offline/mock consent is unchanged; relay and tunnel hosts are flagged. Fixed
// observations only: nothing resolves a name or opens a connection. No Qt.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/connection_status.h"
#include "midigenesis/ai/consent_policy.h"

namespace {
using namespace mg::ai;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

bool hasWarning(const std::vector<ConnectionWarning>& w, const std::string& code, const std::string& subject) {
    for (const auto& x : w)
        if (x.code == code && x.subject == subject && !x.text.empty()) return true;
    return false;
}

void printWarnings(const char* label, const std::vector<ConnectionWarning>& w) {
    std::printf("%s: %zu warning(s)\n", label, w.size());
    for (const auto& x : w) std::printf("  %s %s: %s\n", x.code.c_str(), x.subject.c_str(), x.text.c_str());
}
}  // namespace

MG_TEST_MAIN(r6_loopback_bind_check) {
    // FR-008 address classes.
    struct Row {
        const char* addr;
        AddressClass cls;
    };
    const Row rows[] = {
        {"127.0.0.1", AddressClass::Loopback},       {"127.5.6.7", AddressClass::Loopback},
        {"::1", AddressClass::Loopback},             {"[::1]", AddressClass::Loopback},
        {"0:0:0:0:0:0:0:1", AddressClass::Loopback}, {"::ffff:127.0.0.1", AddressClass::Loopback},
        {"0.0.0.0", AddressClass::Wildcard},         {"::", AddressClass::Wildcard},
        {"[::]", AddressClass::Wildcard},            {"192.168.1.20", AddressClass::NonLoopback},
        {"10.0.0.1", AddressClass::NonLoopback},     {"128.0.0.1", AddressClass::NonLoopback},
        {"::ffff:10.0.0.1", AddressClass::NonLoopback}, {"fe80::1%eth0", AddressClass::NonLoopback},
        {"2001:db8::1", AddressClass::NonLoopback},  {"garbage", AddressClass::Invalid},
        {"256.1.1.1", AddressClass::Invalid},        {"1.2.3", AddressClass::Invalid},
        {"", AddressClass::Invalid},                 {"localhost", AddressClass::Invalid},
        {"1:2:3:4:5:6:7:8:9", AddressClass::Invalid}, {"::1::", AddressClass::Invalid},
    };
    for (const auto& r : rows)
        check(classifyAddress(r.addr) == r.cls, std::string("classify ") + r.addr + " -> " +
                                                    std::string(addressClassName(classifyAddress(r.addr))) + ", expected " +
                                                    std::string(addressClassName(r.cls)));

    const ConsentPolicy exempt{};
    ConsentPolicy require;
    require.loopback = LoopbackConsent::Require;

    // US2-1: listens on all interfaces.
    {
        BindObservation o{"127.0.0.1", {}, {"0.0.0.0", "::"}};
        const auto w = localBindWarnings(o);
        printWarnings("US2-1", w);
        check(hasWarning(w, "ai.local.bind_all_interfaces", "0.0.0.0") && hasWarning(w, "ai.local.bind_all_interfaces", "::"),
              "US2-1 bind_all_interfaces for 0.0.0.0 and ::");
        // MG-1364 AC-3: no caller asks for consent because of a warning yet (MG-4821), so no warning promises the question.
        for (const auto& obs : {o, BindObservation{"localhost", {"192.168.1.30"}, {"192.168.1.20"}}, BindObservation{"localhost", {}, {}}})
            for (const auto& x : localBindWarnings(obs)) check(x.message.find("consent") == std::string::npos, "US2-1 " + x.code + " promises no consent question");
        check(consentRequired(ProviderKind::LocalCompatible, false, exempt, o), "US2-1 consent required");
    }
    // US2-2: listens on a network address.
    {
        BindObservation o{"localhost", {"127.0.0.1"}, {"192.168.1.20"}};
        const auto w = localBindWarnings(o);
        printWarnings("US2-2", w);
        check(w.size() == 1 && hasWarning(w, "ai.local.bind_non_loopback", "192.168.1.20"), "US2-2 bind_non_loopback");
        check(consentRequired(ProviderKind::LocalCompatible, false, exempt, o), "US2-2 consent required");
    }
    // US2-3: the name resolves to a network address although the profile says not remote.
    {
        BindObservation o{"studio-box.local", {"192.168.1.30"}, {}};
        const auto w = localBindWarnings(o);
        printWarnings("US2-3", w);
        check(w.size() == 1 && hasWarning(w, "ai.local.resolves_non_loopback", "192.168.1.30"), "US2-3 resolves_non_loopback");
        check(consentRequired(ProviderKind::LocalCompatible, false, exempt, o), "US2-3 consent required despite remote=false");
        BindObservation spoof{"localhost", {"127.0.0.1", "10.1.2.3"}, {}};
        check(hasWarning(localBindWarnings(spoof), "ai.local.resolves_non_loopback", "10.1.2.3"), "US2-3 localhost also resolving to a LAN address");
        BindObservation bad{"localhost", {"not-an-address"}, {}};
        check(hasWarning(localBindWarnings(bad), "ai.local.resolves_non_loopback", "not-an-address"), "unparseable resolved address fails closed");
    }
    // US2-4: a name with no resolved addresses is unknown, never resolved by the check.
    {
        BindObservation o{"localhost", {}, {}};
        const auto w = localBindWarnings(o);
        printWarnings("US2-4", w);
        check(w.size() == 1 && hasWarning(w, "ai.local.bind_unknown", "localhost"), "US2-4 bind_unknown");
        check(consentRequired(ProviderKind::LocalCompatible, false, exempt, o), "US2-4 consent required");
        BindObservation empty{};
        check(!localBindWarnings(empty).empty(), "empty observation is not proven loopback");
    }
    // US2-5: loopback only: no warning; the loopback exemption and the Require setting behave as before.
    {
        const BindObservation cases[] = {
            {"127.0.0.1", {}, {"127.0.0.1"}},
            {"[::1]", {}, {}},
            {"localhost", {"127.0.0.1", "::1"}, {}},
            {"localhost", {"127.0.0.1"}, {"127.0.0.1", "::1"}},
        };
        for (const auto& o : cases) {
            const auto w = localBindWarnings(o);
            check(w.empty(), "US2-5 loopback-only raises no warning for host " + o.endpointHost);
            check(!consentRequired(ProviderKind::LocalCompatible, false, exempt, o), "US2-5 exemption kept for host " + o.endpointHost);
            check(consentRequired(ProviderKind::LocalCompatible, false, require, o), "US2-5 Require still requires consent");
        }
        check(consentRequired(ProviderKind::LocalCompatible, true, exempt, cases[0]), "remote profile still requires consent");
    }
    // US2-6: other kinds unchanged.
    {
        const BindObservation lan{"192.168.1.20", {}, {"0.0.0.0"}};
        const BindObservation lo{"127.0.0.1", {}, {"127.0.0.1"}};
        for (const auto* o : {&lan, &lo}) {
            check(consentRequired(ProviderKind::Claude, true, exempt, *o), "US2-6 Claude always requires consent");
            check(!consentRequired(ProviderKind::Offline, false, exempt, *o), "US2-6 offline never requires consent");
            check(!consentRequired(ProviderKind::Mock, false, exempt, *o), "US2-6 mock never requires consent");
        }
    }

    // US3: relay audit.
    {
        const auto& suffixes = relayHostSuffixes();
        check(suffixes.size() == 21, "fixed relay list has 21 entries (got " + std::to_string(suffixes.size()) + ")");
        int flagged = 0;
        for (const auto& s : suffixes) {
            const auto w = auditHosts({"abc." + s, s});
            if (w.size() == 2 && w[0].code == "ai.host.relay_endpoint" && w[1].code == "ai.host.relay_endpoint") ++flagged;
            else check(false, "relay suffix not flagged: " + s);
        }
        std::printf("relay suffixes flagged: %d of %zu\n", flagged, suffixes.size());

        const auto w1 = auditHosts({"abc123.ngrok-free.app", "My-Tunnel.TryCloudflare.com.", "https://user@x.loca.lt:443/path",
                                    "[::1]:1234"});
        printWarnings("US3-1", w1);
        check(w1.size() == 3, "US3-1 three relay hosts flagged");
        check(hasWarning(w1, "ai.host.relay_endpoint", "abc123.ngrok-free.app"), "US3-1 ngrok flagged");
        check(hasWarning(w1, "ai.host.relay_endpoint", "my-tunnel.trycloudflare.com"), "US3-1 cloudflare flagged (case, trailing dot)");
        check(hasWarning(w1, "ai.host.relay_endpoint", "x.loca.lt"), "US3-1 origin form flagged");
        bool named = true;
        for (const auto& x : w1) named = named && x.text.find("relay") != std::string::npos;
        check(named, "US3-1 warning text names the relay service");
        check(w1.size() == 3 && w1[0].text.find("ngrok") != std::string::npos, "US3-1 ngrok named");

        const auto w2 = auditHosts({"api.anthropic.com", "127.0.0.1", "localhost", "http://localhost:1234"});
        check(w2.empty(), "US3-2 normal hosts not flagged");
        const auto w3 = auditHosts({"notngrok.example.com", "ngrok.io.example.com", "xngrok.io", "ts.network.example"});
        printWarnings("US3-3", w3);
        check(w3.empty(), "US3-3 whole-label suffix only");
    }

    if (failures) {
        std::printf("r6_loopback_bind_check: %d failures\n", failures);
        return 1;
    }
    std::printf("r6_loopback_bind_check: OK\n");
    return 0;
}
