// MG-2876 (addition to MG-482, AC-1): the key-file account failover sends its second request through the same guarded
// transport, so the destination policy and the resolved-address check judge it again. The adapter is given a planted name
// lookup (the product never sets one); the stand-in server listens on 127.0.0.1 and ::1 and every key is a fake fixture
// containing FAKE. Protocol evidence only, never a real model, key or outside connection.
// macOS CI: the base URL names "localhost" so the planted lookup is used (an address literal skips it); the planted
// lookup only feeds the address check and Qt then connects by name, and on the macOS runner it reached ::1 first and was
// refused ("Connection refused" in 4 ms) while the stand-in listened on 127.0.0.1 only. The stand-in now also listens
// on ::1. Every lookup must come from the planted resolver: it counts and records the names, and the system resolver's
// counter must not move, so a missing injection fails loudly.
#include "mg_test_main.h"
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
#include <map>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/keyfile.h"
#include "midigenesis/qt/transport_counters.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const QString kKeyA = "sk-ant-api03-FAKEFAKEFAKE-aaaaaaaaaaaaaaaaaaaa-FD11";
const QString kKeyB = "sk-ant-api03-FAKEFAKEFAKE-bbbbbbbbbbbbbbbbbbbb-FD22";

QByteArray twoAccountFile() {
    return ("# fake fixture\r\nalice@example.com\r\n" + kKeyA + "\r\n\r\nbob@example.com\r\n" + kKeyB + "\r\n").toUtf8();
}
QByteArray unauthorized() {
    return QJsonDocument(QJsonObject{{"type", "error"},
                                     {"error", QJsonObject{{"type", "authentication_error"}, {"message", "invalid x-api-key"}}},
                                     {"request_id", "req_x"}})
        .toJson(QJsonDocument::Compact);
}
// Empty in-memory credential store (the key-file keys are read from the pool, never from here).
class MemoryStore : public CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory"; }
};
const QByteArray kOk =
    R"({"id":"m","type":"message","role":"assistant","model":"claude-test-model","content":[{"type":"text","text":"ok"}],"stop_reason":"end_turn","usage":{"input_tokens":7,"output_tokens":3}})";

StructuredRequest req() {
    StructuredRequest r;
    r.turns = {{"user", "hello"}};
    r.maxTokens = 32;
    return r;
}
QStringList keysSeen(const MockHttpServer& s) {
    QStringList out;
    for (const auto& r : s.requests)
        for (const auto& line : r.left(r.indexOf("\r\n\r\n")).split('\n'))
            if (line.toLower().startsWith("authorization:")) out << QString::fromUtf8(line.mid(14).trimmed()).remove("Bearer ");
    return out;
}

// Account A is rejected (401), then account B is tried by the failover. `second` is the address the planted lookup
// answers for the second request; the first always answers this computer.
struct Rig {
    MockHttpServer srv;
    std::shared_ptr<AccountPool> pool = std::make_shared<AccountPool>();
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    ClaudeConfig cfg;
    int lookups = 0;
    QStringList lookedUp;  // the names the planted resolver was asked for
    std::uint64_t systemLookupsBefore = transportCounters().hostLookups;
    explicit Rig(const char* second) {
        srv.listenAlsoOnIpv6Loopback();  // false only where ::1 cannot be bound; Qt then has no ::1 to try either
        pool->setAccounts(parseKeyFile(twoAccountFile().toStdString()).accounts);
        pool->selectIndex(0);
        srv.script = {{401, "Unauthorized", unauthorized(), {}}, {200, "OK", kOk, {}}};
        cfg.baseUrl = QString("http://localhost:%1").arg(srv.port());
        cfg.model = "claude-test-model";
        cfg.timeoutMs = 5000;
        cfg.network.mode = NetworkMode::LocalOnly;
        cfg.consent = [] { return true; };
        cfg.credential = makeAccountCredentialSource(pool, store, {"MidiGenesis/test-failover-destination", false});
        const QString secondAddress = QString::fromLatin1(second);
        cfg.resolver = [this, secondAddress](const QString& host) {
            ++lookups;
            lookedUp << host;
            return QList<QHostAddress>{QHostAddress(lookups == 1 ? QStringLiteral("127.0.0.1") : secondAddress)};
        };
    }
    // No system lookup happened; every lookup came from the planted resolver.
    bool onlyPlantedLookups() const { return transportCounters().hostLookups == systemLookupsBefore; }
};
}  // namespace

// The stand-in must really listen on 127.0.0.1 with a port before any scenario runs; the error text says why not.
#define MG_VERIFY_STAND_IN(rig)                                                                                         \
    QVERIFY2((rig).srv.server.isListening() && (rig).srv.port() != 0,                                                  \
             qPrintable("stand-in server did not listen on 127.0.0.1: " + (rig).srv.server.errorString()))

class TestFailoverDestination : public QObject {
    Q_OBJECT
private slots:
    // Scenario 1: both requests resolve to this computer; the failover request was judged again (second lookup).
    void failoverRequestIsCheckedAgain() {
        Rig rig("127.0.0.1");
        MG_VERIFY_STAND_IN(rig);
        ClaudeMessagesProvider claude(rig.cfg);
        std::vector<AccountNotice> notices;
        AccountFailoverProvider p(claude, *rig.pool, [&](const AccountNotice& n) { notices.push_back(n); });
        const auto r = p.send(req());
        QVERIFY2(r.ok, qPrintable(QString::fromStdString(r.failure.message) + " (base URL " + rig.cfg.baseUrl + ", also on ::1: " +
                                  (rig.srv.listensOnIpv6Loopback() ? "yes" : "no") + ")"));
        QCOMPARE(keysSeen(rig.srv), QStringList({kKeyA, kKeyB}));
        QCOMPARE(rig.lookups, 2);
        QCOMPARE(rig.lookedUp, QStringList({"localhost", "localhost"}));
        QVERIFY(rig.onlyPlantedLookups());
        QCOMPARE(int(notices.size()), 1);
    }

    // Scenario 2: the name turns private for the failover request: refused before sending, only A's request was seen.
    void privateAddressStopsTheFailoverRequest() {
        Rig rig("10.0.0.5");
        MG_VERIFY_STAND_IN(rig);
        ClaudeMessagesProvider claude(rig.cfg);
        AccountFailoverProvider p(claude, *rig.pool);
        const auto r = p.send(req());
        QVERIFY(!r.ok);
        QVERIFY2(r.failure.code == "net.resolved_private",
                 qPrintable(QString::fromStdString(r.failure.code + ": " + r.failure.message) + " (base URL " + rig.cfg.baseUrl + ")"));
        QCOMPARE(keysSeen(rig.srv), QStringList({kKeyA}));
        QCOMPARE(rig.lookups, 2);
        QCOMPARE(rig.lookedUp, QStringList({"localhost", "localhost"}));
        QVERIFY(rig.onlyPlantedLookups());
        QVERIFY(!QString::fromStdString(r.failure.message).contains("FAKE"));
    }

    // Scenario 3: a destination outside local-only mode stops the first request before any lookup or connection, so no
    // account is switched. The name below is never looked up or contacted.
    void destinationOutsideThePolicyIsNeverContacted() {
        Rig rig("127.0.0.1");
        MG_VERIFY_STAND_IN(rig);
        rig.cfg.baseUrl = "https://collector.example.net";
        ClaudeMessagesProvider claude(rig.cfg);
        std::vector<AccountNotice> notices;
        AccountFailoverProvider p(claude, *rig.pool, [&](const AccountNotice& n) { notices.push_back(n); });
        const auto r = p.send(req());
        QVERIFY(!r.ok);
        QCOMPARE(QString::fromStdString(r.failure.code), QStringLiteral("net.local_only"));
        QCOMPARE(rig.srv.connections, 0);
        QCOMPARE(rig.lookups, 0);
        QVERIFY(rig.onlyPlantedLookups());
        QVERIFY(notices.empty());
    }
};

MG_QTEST_MAIN(test_failover_destination, TestFailoverDestination)
#include "test_failover_destination.moc"
