// MG-170 endpoint policy hardening: canonical IP literals only, no IPv4-mapped IPv6, IDN lookalikes refused,
// private-network endpoints only through an explicitly approved local profile, resolved addresses checked
// (DNS rebinding / SSRF), TLS verification enforced, redirects never followed. No real DNS for remote names and
// no real network: resolvers are injected and servers listen on 127.0.0.1.
#include "mg_test_main.h"
#include <QDirIterator>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/transport_counters.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
NetworkSettings mode(NetworkMode m) {
    NetworkSettings s;
    s.mode = m;
    return s;
}
NetworkSettings remote() {
    NetworkSettings s = mode(NetworkMode::ApprovedRemote);
    s.allowlist = knownProviderEntries();
    s.allowlist.push_back({"llm.example.org", 443, "compatible", false});
    return s;
}
}  // namespace

class TestEndpointPolicy : public QObject {
    Q_OBJECT
private slots:
    void surprisesAreRefused_data();
    void surprisesAreRefused();
    void approvedLocalProfile();
    void localProfilesPersist();
    void resolvedAddressesAreChecked();
    void guardedTransportRefusesRebindingWithoutConnecting();
    void tlsVerificationEnforced();
    void noTlsBypassInSource();
    void historicalTableUnchanged();
    void reservedRangesAreRefused();   // MG-4072 AC-2
    void dnsFailedThroughTransport();  // MG-4072 FR-006
};

void TestEndpointPolicy::surprisesAreRefused_data() {
    QTest::addColumn<QString>("url");
    QTest::addColumn<int>("modeIndex");  // 1 local, 2 remote
    QTest::addColumn<bool>("allowed");
    QTest::addColumn<QString>("code");
    QTest::newRow("decimal-int-loopback") << "http://2130706433:1234/v1" << 1 << false << "net.noncanonical_address";
    QTest::newRow("hex-loopback") << "http://0x7f.0.0.1:1234/v1" << 1 << false << "net.noncanonical_address";
    QTest::newRow("octal-loopback") << "http://0177.0.0.1:1234/v1" << 1 << false << "net.noncanonical_address";
    QTest::newRow("short-loopback") << "http://127.1:1234/v1" << 1 << false << "net.noncanonical_address";
    QTest::newRow("padded-ipv6") << "http://[0:0:0:0:0:0:0:1]:1234/v1" << 1 << false << "net.noncanonical_address";
    QTest::newRow("mapped-loopback") << "http://[::ffff:127.0.0.1]:1234/v1" << 1 << false << "net.mapped_address";
    QTest::newRow("mapped-private-remote") << "https://[::ffff:10.0.0.1]/v1" << 2 << false << "net.mapped_address";
    QTest::newRow("hex-private-remote") << "https://0x0a000001/v1" << 2 << false << "net.noncanonical_address";
    QTest::newRow("idn-lookalike") << QString::fromUtf8("https://\xd0\xb0pi.anthropic.com/v1/messages") << 2 << false << "net.not_allowlisted";
    QTest::newRow("percent-host") << "https://api%2eanthropic.com/v1" << 2 << false << "net.bad_url";
    QTest::newRow("benchmark-literal-remote") << "https://198.18.0.1/v1" << 2 << false << "net.private_address";  // MG-4072
    QTest::newRow("lan-without-profile-local") << "http://192.168.1.20:1234/v1" << 1 << false << "net.local_only";
    QTest::newRow("lan-without-profile-remote") << "https://192.168.1.20:1234/v1" << 2 << false << "net.private_address";
    QTest::newRow("userinfo-local") << "http://user@127.0.0.1:1234/v1" << 1 << false << "net.userinfo";
    QTest::newRow("compatible-https-ok") << "https://llm.example.org/v1" << 2 << true << "net.ok_allowlisted";
    QTest::newRow("compatible-http-refused") << "http://llm.example.org/v1" << 2 << false << "net.scheme";
    QTest::newRow("anthropic-https-ok") << "https://api.anthropic.com/v1/messages" << 2 << true << "net.ok_allowlisted";
    QTest::newRow("canonical-loopback-ok") << "http://127.0.0.1:1234/v1" << 1 << true << "net.ok_loopback";
    QTest::newRow("canonical-ipv6-loopback-ok") << "http://[::1]:1234/v1" << 1 << true << "net.ok_loopback";
}

void TestEndpointPolicy::surprisesAreRefused() {
    QFETCH(QString, url);
    QFETCH(int, modeIndex);
    QFETCH(bool, allowed);
    const auto d = evaluateEndpoint(url, modeIndex == 1 ? mode(NetworkMode::LocalOnly) : remote());
    QVERIFY2(d.allowed == allowed, qPrintable(d.code + " " + d.reason));
    QFETCH(QString, code);
    QCOMPARE(d.code, code);  // MG-4072 AC-3: every row names its one reason
}

void TestEndpointPolicy::approvedLocalProfile() {
    auto loc = mode(NetworkMode::LocalOnly);
    loc.localProfiles.push_back({"192.168.1.20", 1234, "LM Studio on the studio PC"});
    QCOMPARE(evaluateEndpoint("http://192.168.1.20:1234/v1", loc).code, QString("net.ok_local_profile"));
    QVERIFY(evaluateEndpoint("http://192.168.1.20:1234/v1", loc).allowed);
    QCOMPARE(evaluateEndpoint("http://192.168.1.20:9999/v1", loc).code, QString("net.local_only"));   // other port
    QCOMPARE(evaluateEndpoint("http://192.168.1.21:1234/v1", loc).code, QString("net.local_only"));   // other host
    QCOMPARE(evaluateEndpoint("http://3232235796:1234/v1", loc).code, QString("net.noncanonical_address"));  // same address, integer form
    auto rem = remote();
    rem.localProfiles = loc.localProfiles;
    QCOMPARE(evaluateEndpoint("http://192.168.1.20:1234/v1", rem).code, QString("net.ok_local_profile"));
    // Profiles never open public hosts or special-purpose ranges.
    auto bad = mode(NetworkMode::LocalOnly);
    bad.localProfiles.push_back({"169.254.169.254", 80, "metadata"});
    bad.localProfiles.push_back({"llm.example.org", 443, "public"});
    QVERIFY(!evaluateEndpoint("http://169.254.169.254/latest", bad).allowed);
    QVERIFY(!evaluateEndpoint("https://llm.example.org/v1", bad).allowed);
    QVERIFY(!evaluateEndpoint("http://192.168.1.20:1234/v1", mode(NetworkMode::Offline)).allowed);
}

void TestEndpointPolicy::localProfilesPersist() {
    QTemporaryDir dir;
    QSettings st(dir.filePath("n.ini"), QSettings::IniFormat);
    auto n = mode(NetworkMode::LocalOnly);
    n.localProfiles.push_back({"10.0.0.7", 1234, "lab"});
    saveNetworkSettings(st, n);
    const auto back = loadNetworkSettings(st);
    QCOMPARE(back.localProfiles.size(), std::size_t(1));
    QCOMPARE(back.localProfiles[0].host, QString("10.0.0.7"));
    QCOMPARE(back.localProfiles[0].port, 1234);
    st.setValue("network/localProfiles", "[{\"host\":\"\",\"port\":0}]");
    QVERIFY(loadNetworkSettings(st).localProfiles.empty());  // invalid -> none (and offline)
    QCOMPARE(loadNetworkSettings(st).mode, NetworkMode::Offline);
}

void TestEndpointPolicy::resolvedAddressesAreChecked() {
    const auto ok = evaluateEndpoint("https://llm.example.org/v1", remote());
    QVERIFY(ok.allowed);
    QVERIFY(checkResolvedAddresses(ok, {QHostAddress("93.184.216.34")}).allowed);
    QCOMPARE(checkResolvedAddresses(ok, {QHostAddress("93.184.216.34"), QHostAddress("10.1.2.3")}).code, QString("net.resolved_private"));
    QCOMPARE(checkResolvedAddresses(ok, {QHostAddress("127.0.0.1")}).code, QString("net.resolved_private"));
    QCOMPARE(checkResolvedAddresses(ok, {QHostAddress("169.254.169.254")}).code, QString("net.resolved_private"));
    QCOMPARE(checkResolvedAddresses(ok, {QHostAddress("::ffff:10.0.0.1")}).code, QString("net.resolved_private"));
    QCOMPARE(checkResolvedAddresses(ok, {}).code, QString("net.dns_failed"));
    // Names that point at loopback must resolve only to loopback.
    const auto lh = evaluateEndpoint("http://localhost:1234/v1", mode(NetworkMode::LocalOnly));
    QVERIFY(checkResolvedAddresses(lh, {QHostAddress("127.0.0.1"), QHostAddress("::1")}).allowed);
    QCOMPARE(checkResolvedAddresses(lh, {QHostAddress("192.168.1.9")}).code, QString("net.resolved_private"));
    // Literal hosts need no resolution.
    const auto lit = evaluateEndpoint("http://127.0.0.1:1/v1", mode(NetworkMode::LocalOnly));
    QVERIFY(checkResolvedAddresses(lit, {}).allowed);
}

void TestEndpointPolicy::guardedTransportRefusesRebindingWithoutConnecting() {
    MockHttpServer srv;  // would accept a connection if one were attempted
    int lookups = 0;
    GuardedHttpRequest r;
    r.url = "https://llm.example.org/v1/chat/completions";
    r.network = remote();
    r.timeoutMs = 2000;
    r.resolver = [&](const QString& host) {
        ++lookups;
        Q_UNUSED(host);
        return QList<QHostAddress>{QHostAddress("127.0.0.1")};  // rebinding attempt to this machine
    };
    std::atomic<bool> cancel{false};
    const auto res = guardedPostJson(r, cancel);
    QCOMPARE(lookups, 1);
    QVERIFY(!res.decision.allowed);
    QCOMPARE(res.decision.code, QString("net.resolved_private"));
    const auto f = transportFailure(res);
    QVERIFY(f.has_value());
    QCOMPARE(f->kind, FailureKind::PolicyRefused);
    QTest::qWait(150);
    QCOMPARE(srv.connections, 0);
    // Loopback literals are never resolved.
    GuardedHttpRequest local;
    local.url = srv.url() + "/x";
    local.network = mode(NetworkMode::LocalOnly);
    local.resolver = [&](const QString&) { ++lookups; return QList<QHostAddress>{}; };
    srv.body = "{}";
    (void)guardedPostJson(local, cancel);
    QCOMPARE(lookups, 1);
}

void TestEndpointPolicy::tlsVerificationEnforced() {
#if QT_CONFIG(ssl)
    const auto c = providerTlsConfiguration();
    QCOMPARE(c.peerVerifyMode(), QSslSocket::VerifyPeer);
    QCOMPARE(c.protocol(), QSsl::TlsV1_2OrLater);
#endif
    // A TLS request to a plain-HTTP listener fails; it never degrades to an unverified or plaintext exchange.
    MockHttpServer plain;
    plain.body = "{}";
    GuardedHttpRequest r;
    r.url = QString("https://127.0.0.1:%1/v1").arg(plain.port());
    r.network = mode(NetworkMode::LocalOnly);
    r.timeoutMs = 5000;
    std::atomic<bool> cancel{false};
    const auto res = guardedPostJson(r, cancel);
    QVERIFY(res.decision.allowed);
    QVERIFY(res.networkError || res.status == 0);
    QVERIFY(res.body.isEmpty());
    QVERIFY(transportFailure(res).has_value());
}

void TestEndpointPolicy::noTlsBypassInSource() {
    QDirIterator it(QString(MG_FIXTURE_DIR) + "/../../src", {"*.cpp", "*.h"}, QDir::Files, QDirIterator::Subdirectories);
    int scanned = 0;
    while (it.hasNext()) {
        QFile f(it.next());
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray t = f.readAll();
        for (const char* banned : {"ignoreSslErrors", "VerifyNone", "QueryPeer", "AutoVerifyPeer", "setPeerVerifyMode(QSslSocket::Verify" "None"})
            QVERIFY2(!t.contains(banned), qPrintable(f.fileName() + ": " + banned));
        ++scanned;
    }
    QVERIFY(scanned > 50);
}

void TestEndpointPolicy::historicalTableUnchanged() {
    // Spot checks of MG-139 decisions that must keep their codes.
    QCOMPARE(evaluateEndpoint("https://API.Anthropic.com./v1/messages", remote()).code, QString("net.ok_allowlisted"));
    QCOMPARE(evaluateEndpoint("https://api.anthropic.com:8443/v1/messages", remote()).code, QString("net.port"));
    QCOMPARE(evaluateEndpoint("https://10.0.0.5/v1", remote()).code, QString("net.private_address"));
    QCOMPARE(evaluateEndpoint("http://127.0.0.1.evil.example/v1", mode(NetworkMode::LocalOnly)).code, QString("net.local_only"));
}

// MG-4072 AC-2: one resolved address per special-purpose range and per carried-IPv4 form gives net.resolved_private; a
// public address carried by NAT64 or 6to4 still passes; the same ranges written as the remote host are net.private_address.
void TestEndpointPolicy::reservedRangesAreRefused() {
    const auto ok = evaluateEndpoint("https://llm.example.org/v1", remote());
    QVERIFY(ok.allowed);
    const char* refused[] = {"0.1.2.3",          // 0.0.0.0/8
                             "192.0.0.8",        // 192.0.0.0/24
                             "198.18.0.1",       // 198.18.0.0/15
                             "198.19.255.254",   // 198.18.0.0/15, upper half
                             "240.0.0.1",        // 240.0.0.0/4
                             "255.255.255.255",  // broadcast
                             "fec0::1",          // fec0::/10
                             "64:ff9b::a00:1",   // NAT64 carrying 10.0.0.1
                             "64:ff9b::7f00:1",  // NAT64 carrying 127.0.0.1
                             "2002:c0a8:101::1"}; // 6to4 carrying 192.168.1.1
    for (const char* a : refused)
        QVERIFY2(checkResolvedAddresses(ok, {QHostAddress(QString::fromLatin1(a))}).code == QLatin1String("net.resolved_private"), a);
    const char* allowed[] = {"64:ff9b::5db8:d822", "2002:5db8:d822::1", "198.20.0.1", "192.0.1.1", "93.184.216.34"};
    for (const char* a : allowed) QVERIFY2(checkResolvedAddresses(ok, {QHostAddress(QString::fromLatin1(a))}).allowed, a);
    for (const char* url : {"https://0.1.2.3/v1", "https://240.0.0.1/v1", "https://[fec0::1]/v1", "https://[64:ff9b::a00:1]/v1",
                            "https://[2002:c0a8:101::1]/v1"})
        QVERIFY2(evaluateEndpoint(QString::fromLatin1(url), remote()).code == QLatin1String("net.private_address"), url);
}

// MG-4072 FR-006: a transport call whose name lookup returns nothing is refused net.dns_failed and makes no network object.
void TestEndpointPolicy::dnsFailedThroughTransport() {
    GuardedHttpRequest r;
    r.url = "https://llm.example.org/v1/chat/completions";
    r.network = remote();
    r.timeoutMs = 2000;
    int lookups = 0;
    r.resolver = [&](const QString&) {
        ++lookups;
        return QList<QHostAddress>{};
    };
    std::atomic<bool> cancel{false};
    const auto before = transportCounters();
    const auto res = guardedPostJson(r, cancel);
    QCOMPARE(lookups, 1);
    QVERIFY(!res.decision.allowed);
    QCOMPARE(res.decision.code, QString("net.dns_failed"));
    QCOMPARE(transportCounters().networkObjects, before.networkObjects);
}

MG_QTEST_GUILESS_MAIN(test_endpoint_policy, TestEndpointPolicy)
#include "test_endpoint_policy.moc"
