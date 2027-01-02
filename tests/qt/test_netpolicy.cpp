// MG-139: provider networking policy. Offline by default; loopback in local-only mode; explicit HTTPS allowlist
// in approved-remote mode. Pure policy evaluation (no DNS) plus a zero-connection check for the offline default.
#include "mg_test_main.h"
#include <QSettings>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/netpolicy.h"

using namespace mg;
using namespace mg::qt;

namespace {
NetworkSettings remoteWithAnthropic() {
    NetworkSettings s;
    s.mode = NetworkMode::ApprovedRemote;
    for (const auto& e : knownProviderEntries())
        if (e.host == "api.anthropic.com") s.allowlist.push_back(e);
    return s;
}
}  // namespace

class TestNetPolicy : public QObject {
    Q_OBJECT
private slots:
    void defaultsAreOffline() {
        NetworkSettings s;
        QCOMPARE(int(s.mode), int(NetworkMode::Offline));
        QVERIFY(s.allowlist.empty());
        auto d = evaluateEndpoint("http://127.0.0.1:1234/v1", s);
        QVERIFY(!d.allowed);
        QCOMPARE(d.code, QString("net.offline"));
    }

    void knownAnthropicEntryIsInactiveUntilAdded() {
        bool found = false;
        for (const auto& e : knownProviderEntries())
            if (e.host == "api.anthropic.com" && e.port == 443 && e.known) found = true;
        QVERIFY(found);
        NetworkSettings s;
        s.mode = NetworkMode::ApprovedRemote;  // remote mode but empty allowlist
        auto d = evaluateEndpoint("https://api.anthropic.com/v1/messages", s);
        QVERIFY(!d.allowed);
        QCOMPARE(d.code, QString("net.not_allowlisted"));
    }

    void endpointTable_data() {
        QTest::addColumn<QString>("url");
        QTest::addColumn<int>("mode");
        QTest::addColumn<bool>("allowed");
        QTest::addColumn<QString>("code");
        const int off = int(NetworkMode::Offline), loc = int(NetworkMode::LocalOnly), rem = int(NetworkMode::ApprovedRemote);
        QTest::newRow("offline-loopback") << "http://127.0.0.1:1234/v1" << off << false << "net.offline";
        QTest::newRow("local-ipv4") << "http://127.0.0.1:1234/v1" << loc << true << "net.ok_loopback";
        QTest::newRow("local-name") << "http://localhost:1234/v1" << loc << true << "net.ok_loopback";
        QTest::newRow("local-ipv6") << "http://[::1]:1234/v1" << loc << true << "net.ok_loopback";
        QTest::newRow("local-127/8") << "http://127.9.9.9:1234/v1" << loc << true << "net.ok_loopback";
        QTest::newRow("local-remote-refused") << "https://api.anthropic.com/v1/messages" << loc << false << "net.local_only";
        QTest::newRow("local-lookalike") << "http://127.0.0.1.evil.example/v1" << loc << false << "net.local_only";
        QTest::newRow("remote-ok") << "https://api.anthropic.com/v1/messages" << rem << true << "net.ok_allowlisted";
        QTest::newRow("remote-case-trailing-dot") << "https://API.Anthropic.com./v1/messages" << rem << true << "net.ok_allowlisted";
        QTest::newRow("remote-explicit-443") << "https://api.anthropic.com:443/v1/messages" << rem << true << "net.ok_allowlisted";
        QTest::newRow("remote-loopback-still-ok") << "http://localhost:1234/v1" << rem << true << "net.ok_loopback";
        QTest::newRow("remote-plain-http") << "http://api.anthropic.com/v1/messages" << rem << false << "net.scheme";
        QTest::newRow("remote-userinfo") << "https://user:pw@api.anthropic.com/v1/messages" << rem << false << "net.userinfo";
        QTest::newRow("remote-wrong-port") << "https://api.anthropic.com:8443/v1/messages" << rem << false << "net.port";
        QTest::newRow("remote-suffix-lookalike") << "https://api.anthropic.com.evil.example/v1" << rem << false << "net.not_allowlisted";
        QTest::newRow("remote-prefix-lookalike") << "https://evilapi.anthropic.com/v1" << rem << false << "net.not_allowlisted";
        QTest::newRow("remote-unlisted") << "https://evil.example/v1" << rem << false << "net.not_allowlisted";
        QTest::newRow("remote-private-10") << "https://10.0.0.5/v1" << rem << false << "net.private_address";
        QTest::newRow("remote-private-192") << "https://192.168.1.5/v1" << rem << false << "net.private_address";
        // MG-4672: the edges of 172.16/12 and the multicast ranges, and the public addresses just outside them
        for (const char* host : {"172.16.0.0", "172.31.255.255", "224.0.0.1", "239.255.255.255", "[ff02::1]"})
            QTest::newRow(qPrintable(QStringLiteral("remote-private-%1").arg(QLatin1String(host)))) << QStringLiteral("https://%1/v1").arg(QLatin1String(host)) << rem << false << "net.private_address";
        for (const char* host : {"172.15.255.255", "172.32.0.0", "223.255.255.255"})
            QTest::newRow(qPrintable(QStringLiteral("remote-public-%1").arg(QLatin1String(host)))) << QStringLiteral("https://%1/v1").arg(QLatin1String(host)) << rem << false << "net.not_allowlisted";
        QTest::newRow("remote-cgnat") << "https://100.64.1.1/v1" << rem << false << "net.private_address";
        QTest::newRow("remote-metadata") << "https://169.254.169.254/latest" << rem << false << "net.private_address";
        QTest::newRow("remote-link-local-v6") << "https://[fe80::1]/v1" << rem << false << "net.private_address";
        QTest::newRow("remote-ula-v6") << "https://[fd00::1]/v1" << rem << false << "net.private_address";
        QTest::newRow("remote-unspecified") << "https://0.0.0.0/v1" << rem << false << "net.private_address";
        QTest::newRow("bad-scheme") << "ftp://127.0.0.1/" << loc << false << "net.scheme";
        QTest::newRow("empty") << "" << loc << false << "net.bad_url";
        QTest::newRow("garbage") << "http://" << loc << false << "net.bad_url";
        QTest::newRow("too-long") << QString("https://api.anthropic.com/") + QString(3000, 'a') << rem << false << "net.too_long";
    }
    void endpointTable() {
        QFETCH(QString, url);
        QFETCH(int, mode);
        QFETCH(bool, allowed);
        QFETCH(QString, code);
        NetworkSettings s = remoteWithAnthropic();
        s.mode = NetworkMode(mode);
        auto d = evaluateEndpoint(url, s);
        QCOMPARE(d.allowed, allowed);
        QCOMPARE(d.code, code);
        QVERIFY(!d.reason.isEmpty());
    }

    void settingsRoundTripAndInvalidValues() {
        QTemporaryDir dir;
        QSettings st(dir.filePath("net.ini"), QSettings::IniFormat);
        NetworkSettings s = remoteWithAnthropic();
        s.allowlist.push_back({"llm.example.org", 8443, "custom", false});
        saveNetworkSettings(st, s);
        st.sync();
        auto back = loadNetworkSettings(st);
        QCOMPARE(int(back.mode), int(NetworkMode::ApprovedRemote));
        QCOMPARE(back.allowlist.size(), std::size_t(2));
        QCOMPARE(back.allowlist[1].port, 8443);
        QCOMPARE(evaluateEndpoint("https://llm.example.org:8443/v1", back).code, QString("net.ok_allowlisted"));
        st.setValue("network/mode", "turbo");
        st.setValue("network/allowlist", "not json");
        auto bad = loadNetworkSettings(st);
        QCOMPARE(int(bad.mode), int(NetworkMode::Offline));
        QVERIFY(bad.allowlist.empty());
    }

    void offlineDefaultMakesZeroConnections() {
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost, 0));
        LlmEndpointConfig cfg;
        cfg.baseUrl = QString("http://127.0.0.1:%1/v1").arg(server.serverPort());
        cfg.model = "m";
        cfg.timeoutMs = 2000;  // network settings left at their default: Offline
        OpenAiCompatibleProvider p(cfg);
        auto r = p.complete("system", "user");
        QVERIFY(!r.ok);
        QVERIFY2(QString::fromStdString(r.error).contains("net.offline"), r.error.c_str());
        QTest::qWait(300);
        QVERIFY(!server.hasPendingConnections());
        QVERIFY(!server.waitForNewConnection(100));
    }
};

MG_QTEST_GUILESS_MAIN(test_netpolicy, TestNetPolicy)
#include "test_netpolicy.moc"
