// MG-4060: every way a Claude key is written to a store, and every way a stored one is read for a request, with the 16
// values that are not a Claude key. The store is a double in memory that takes anything and counts its writes, so only
// the program's own check can refuse. The only server is a loopback stand-in. Synthetic values, no real key store.
#include "mg_test_main.h"
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <map>

#include "../support/mock_http_server.h"
#include "../support/wrong_claude_keys.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/qt/ai_account.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/key_ring_vault.h"
#include "midigenesis/qt/keyfile.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::qt;
using mgtest::kWrongClaudeKeys;
using mgtest::MockHttpServer;

namespace {
const QString kTarget = QString::fromLatin1(kClaudeCredentialTarget);
const QString kOld = QStringLiteral("sk-ant-api03-fake-working-key-old-0000");
const QString kNew = QStringLiteral("sk-ant-api03-fake-working-key-new-0000");

class CountingStore : public CredentialStore {
public:
    std::map<QString, QString> items;
    int writes = 0;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        ++writes;
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

struct Outcome {
    bool ok = false;
    std::string code, message;
};
template <class R>
Outcome outcome(const R& r) {
    return r.ok() ? Outcome{true, {}, {}} : Outcome{false, r.error().code, r.error().message};
}

// One write route over the counting store, under the target it writes.
struct WriteRoute {
    const char* name;
    QString target;
    std::function<Outcome(std::shared_ptr<CountingStore>, const QString&)> write;
};
std::vector<WriteRoute> writeRoutes(const QString& dir) {
    return {
        {"settings page service", kTarget, [](auto store, const QString& v) { return outcome(AiAccountService(store).replaceKey(v)); }},
        {"key ring vault", QString::fromLatin1(kKeyRingCredentialPrefix) + "k1",
         [](auto store, const QString& v) { return outcome(CredentialKeyVault(store).put("k1", v.toStdString())); }},
        {"connect commit", kTarget,
         [dir](auto store, const QString& v) {
             StudioConnectCommitPort port(store, std::make_shared<ConsentStore>(dir + "/consent.ini"), dir + "/connect.ini");
             return outcome(port.storeKey(v.toStdString()));
         }},
    };
}

// What is wrong with a route for the 16 values; empty when every one is refused, named and leaves the store alone.
QStringList faultsOf(const WriteRoute& route) {
    QStringList faults;
    for (const auto& w : kWrongClaudeKeys) {
        auto store = std::make_shared<CountingStore>();
        store->items[route.target] = kOld;
        const auto o = route.write(store, QString::fromLatin1(w.value));
        const QString at = QString("%1, %2: ").arg(route.name, w.code);
        if (o.ok || o.code != w.code) faults << at + "not refused with this code but " + QString::fromStdString(o.code);
        if (store->writes != 0) faults << at + "the store was written";
        if (store->items != std::map<QString, QString>{{route.target, kOld}}) faults << at + "the old key is gone";
        if (o.message.empty() || mgtest::holdsPartOf(o.message, w.value)) faults << at + "no reason, or it repeats the value";
    }
    return faults;
}

ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = "mock-model";
    r.system = "system";
    r.turns = {{"user", "hello", {}, {}}};
    r.maxTokens = 16;
    return r;
}
std::string sendWith(const MockHttpServer& srv, CredentialSource key) {
    ProviderChainOptions o;
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(srv.server.serverPort());
    c.model = "mock-model";
    c.timeoutMs = 5000;
    c.network.mode = NetworkMode::LocalOnly;
    c.consent = [] { return true; };
    c.credential = std::move(key);
    o.claude = c;
    ProviderFactory f;
    auto chain = f.build(o);
    if (!chain.ok()) return chain.error().code;
    const auto r = chain.value()->send(request());
    return r.ok ? "ok" : r.failure.code;
}
const QByteArray kAnswer =
    R"({"id":"m","type":"message","role":"assistant","model":"mock-model","content":[{"type":"text","text":"ok"}],"stop_reason":"end_turn","usage":{"input_tokens":1,"output_tokens":1}})";

QByteArray bytesOf(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
}  // namespace

class ClaudeKeyWritesCheck : public QObject {
    Q_OBJECT
private slots:
    void writeRoutesRefuse();
    void oldSettingsAndKeyFile();
    void storedValueIsNeverSent();
    void tokensAndRollback();
};

// US1: settings page service, key ring vault, connect commit.
void ClaudeKeyWritesCheck::writeRoutesRefuse() {
    QTemporaryDir d;
    for (const auto& route : writeRoutes(d.path())) {
        const auto faults = faultsOf(route);
        QVERIFY2(faults.isEmpty(), qPrintable(faults.join("\n")));
        auto store = std::make_shared<CountingStore>();
        store->items[route.target] = kOld;
        QVERIFY2(route.write(store, "  " + kNew + "\n").ok, route.name);  // a right key replaces the old one, trimmed
        QCOMPARE(store->items[route.target], kNew);
        QCOMPARE(store->writes, 1);
    }
    // PLANT: a route with the length check alone is noticed.
    const WriteRoute plant{"plant", kTarget, [](std::shared_ptr<CountingStore> store, const QString& v) {
                               auto k = validateApiKey(v);
                               if (!k) return outcome(k);
                               return outcome(store->write(kTarget, k.value()));
                           }};
    const auto faults = faultsOf(plant);
    QVERIFY2(faults.filter("the store was written").size() >= 14, qPrintable(faults.join("\n")));
}

// US1: a key found in an old settings file, and an account in the key file.
void ClaudeKeyWritesCheck::oldSettingsAndKeyFile() {
    QTemporaryDir d;
    int n = 0;
    for (const auto& w : kWrongClaudeKeys) {
        const QString value = QString::fromLatin1(w.value);
        const QString ini = d.filePath(QString("old%1.ini").arg(++n));
        CountingStore store;
        {
            QSettings s(ini, QSettings::IniFormat);
            s.setValue("claude/apiKey", value);
        }
        {
            QSettings s(ini, QSettings::IniFormat);
            const auto rep = migrateProviderSettings(s, &store, kTarget);
            QCOMPARE(rep.secretsMoved, 0);
            QCOMPARE(rep.secretsErased, 1);  // the settings file is cleaned, as before
            const QStringList kept = rep.actions.filter("did not move");  // the other line says "settings file", as a value does
            QCOMPARE(kept.size(), 1);
            QVERIFY2(!mgtest::holdsPartOf(kept.front().toStdString(), w.value), qPrintable(kept.front()));
        }
        QCOMPARE(store.writes, 0);
        QVERIFY(!bytesOf(ini).contains(value.trimmed().toLatin1()));

        const QString keys = d.filePath("keys.txt");
        const QByteArray before = "# mine\r\nana@example.com\r\n" + kOld.toLatin1() + "\r\n";
        {
            QFile f(keys);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(before);
        }
        const auto saved = saveKeyFileAccount(keys, "ana@example.com", value);
        QVERIFY(!saved.ok());
        QCOMPARE(saved.error().code, std::string(w.code));
        QCOMPARE(bytesOf(keys), before);
    }
}

// US2: the store, the key ring and the key file hand out nothing; no request leaves.
void ClaudeKeyWritesCheck::storedValueIsNeverSent() {
    const QString ringTarget = QString::fromLatin1(kKeyRingCredentialPrefix) + "k1";
    auto ledger = [] {
        ai::KeyRingLedger l;
        (void)ai::addKey(l, "k1");
        return l;
    };
    MockHttpServer srv;
    srv.body = kAnswer;
    auto store = std::make_shared<CountingStore>();
    auto vault = std::make_shared<CredentialKeyVault>(store);
    auto session = std::make_shared<ai::KeyRingSession>(ledger(), [](const ai::KeyRingLedger&) { return okStatus(); });
    QCOMPARE(session->activeLabel(), std::string("k1"));
    const CredentialSource fromStore = makeCredentialSource(store, {});
    const CredentialSource fromRing = makeKeyRingCredentialSource(vault, session);
    for (const auto& w : kWrongClaudeKeys) {
        const QString value = QString::fromLatin1(w.value);
        store->items = {{kTarget, value}, {ringTarget, value}};
        QVERIFY2(!fromStore(), w.code);
        QVERIFY2(!fromRing(), w.code);
        QVERIFY(!vault->has("k1"));
        QCOMPARE(sendWith(srv, fromStore), std::string("claude.credential_missing"));
        QCOMPARE(sendWith(srv, fromRing), std::string("claude.credential_missing"));
        QCOMPARE(srv.connections, 0);

        const auto stored = readClaudeKey(*store, kTarget);
        QCOMPARE(stored.error().code, std::string(w.code));
        AiAccountService account(store);
        QCOMPARE(int(account.keyState()), int(KeyState::Invalid));
        int asked = 0;
        const auto t = account.testKey([&](const QString&) {
            ++asked;
            return KeyTestResult{true, {}, {}};
        });
        QVERIFY(!t.ok && asked == 0 && t.code == "key.invalid_format");
        QVERIFY(!mgtest::holdsPartOf(t.message.toStdString(), w.value));
        QCOMPARE(store->items[kTarget], value);  // left in place: the person decides
        QCOMPARE(store->writes, 0);

        qputenv(kDevKeyEnvironmentVariable, w.value);
        CredentialPolicy dev;
        dev.allowDevEnvironmentOverride = true;
        store->items.clear();
        const bool none = !makeCredentialSource(store, dev)();
        qunsetenv(kDevKeyEnvironmentVariable);
        QVERIFY2(none, w.code);
    }
    QCOMPARE(readClaudeKey(*store, kTarget).error().code, std::string("cred.none"));
    // The same bench with a right key sends once per source: the count above can fail.
    store->items = {{kTarget, kNew}, {ringTarget, kNew}};
    QCOMPARE(sendWith(srv, fromStore), std::string("ok"));
    QCOMPARE(sendWith(srv, fromRing), std::string("ok"));
    QCOMPARE(srv.requests.size(), 2);
    QVERIFY(srv.lastRequest.contains(kNew.toLatin1()));
    // PLANT: a source with the length check alone sends the foreign key.
    store->items[kTarget] = QString::fromLatin1(kWrongClaudeKeys[0].value);
    const CredentialSource plant = [store]() -> std::optional<QString> {
        const auto k = validateApiKey(store->items[kTarget]);
        return k.ok() ? std::optional<QString>(k.value()) : std::nullopt;
    };
    (void)sendWith(srv, plant);
    QCOMPARE(srv.requests.size(), 3);
}

// The token of a compatible server keeps its own rule; a failed connect puts the previous value back exactly.
void ClaudeKeyWritesCheck::tokensAndRollback() {
    QTemporaryDir d;
    auto store = std::make_shared<CountingStore>();
    const QString token = QStringLiteral("hf_fake_token_of_a_compatible_server_00");
    QVERIFY(validateApiKey(token).ok());
    QVERIFY(!validateClaudeApiKey(token).ok());
    const QString target = compatibleTokenTarget("http://127.0.0.1:1234/v1");
    store->items[target] = token;
    const auto handed = makeCompatibleTokenSource(store, target)();
    QVERIFY(handed && *handed == token);

    const QString earlier = QString::fromLatin1(kWrongClaudeKeys[0].value);  // stored by an older version
    for (const QString& previous : {kOld, earlier}) {
        store->items[kTarget] = previous;
        StudioConnectCommitPort port(store, std::make_shared<ConsentStore>(d.filePath("consent.ini")), d.filePath("connect.ini"));
        QVERIFY(port.storeKey(kNew.toStdString()).ok());
        QCOMPARE(store->items[kTarget], kNew);
        port.rollback();
        QCOMPARE(store->items[kTarget], previous);
    }
    QVERIFY(!makeCredentialSource(store, {})());  // the restored foreign value is still never handed out
}

MG_QTEST_GUILESS_MAIN(claude_key_writes_check, ClaudeKeyWritesCheck)
#include "claude_key_writes_check.moc"
