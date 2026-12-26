// MG-591 key and account management service. The removal test uses the REAL Windows Credential Manager with a unique
// fake target (MidiGenesis/test/mg591-<uuid>) and a fake key, and proves the entry is gone afterwards; other slots use
// an in-memory store. No network: key testing goes through an injected tester.
#include "mg_test_main.h"
#include <QUuid>
#include <QtTest>
#include <map>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/ai_account.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/payload.h"

using namespace mg;
using namespace mg::qt;

namespace {
QString fakeKey() { return "sk-ant-fake-" + QUuid::createUuid().toString(QUuid::Id128) + "-notreal"; }
QString fakeTarget() { return "MidiGenesis/test/mg591-" + QUuid::createUuid().toString(QUuid::Id128); }

class MemoryStore : public CredentialStore {
public:
    std::map<QString, QString> items;
    bool failRemove = false;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override { items[t] = s; return true; }
    Result<bool> remove(const QString& t) override {
        if (failRemove) return Result<bool>::fail("cred.delete", "denied");
        return items.erase(t) > 0;
    }
    QString backendName() const override { return "memory (test)"; }
};
}  // namespace

class TestAiAccount : public QObject {
    Q_OBJECT
private slots:
    void cleanupTestCase();
    void removalDeletesTheCredentialManagerEntry();
    void replaceValidatesAndNeverEchoes();
    void testKeyUsesTesterAndRedacts();
    void removeKeyReportsLeftovers();
    void localConnectionUpdateAndRemove();
    void privacyInputFollowsSettings();

private:
    QStringList targets_;
};

void TestAiAccount::cleanupTestCase() {
    WindowsCredentialStore store;
    for (const auto& t : targets_) (void)store.remove(t);
    for (const auto& t : targets_) QVERIFY(!store.read(t).has_value());
}

void TestAiAccount::removalDeletesTheCredentialManagerEntry() {
#if !defined(_WIN32)
    QSKIP("Windows Credential Manager only: off Windows no test writes to a real Keychain or Secret Service; the other "
          "slots cover the service with an in-memory store");
#endif
    auto store = std::make_shared<WindowsCredentialStore>();
    const QString target = fakeTarget();
    targets_ << target;
    AiAccountService svc(store, target);
    QCOMPARE(svc.keyState(), KeyState::None);
    const QString key = fakeKey();
    QVERIFY(svc.replaceKey(key).ok());
    QCOMPARE(store->read(target).value_or(QString()), key);  // really in the Credential Manager
    QCOMPARE(svc.keyState(), KeyState::Stored);
    auto removed = svc.removeKey();
    QVERIFY(removed.ok());
    QVERIFY(removed.value());
    QVERIFY(!store->read(target).has_value());   // the entry is gone (CredReadW finds nothing)
    QVERIFY(!WindowsCredentialStore().read(target).has_value());  // a fresh store instance agrees
    QCOMPARE(svc.keyState(), KeyState::None);
    auto again = svc.removeKey();
    QVERIFY(again.ok());
    QVERIFY(!again.value());  // nothing stored: nothing deleted
}

void TestAiAccount::replaceValidatesAndNeverEchoes() {
    auto store = std::make_shared<MemoryStore>();
    AiAccountService svc(store, "t");
    auto bad = svc.replaceKey("short");
    QVERIFY(!bad.ok());
    QCOMPARE(QString::fromStdString(bad.error().code), QString("cred.too_short"));
    QVERIFY(store->items.empty());
    const QString key = fakeKey();
    QVERIFY(svc.replaceKey("  " + key + "\n").ok());
    QCOMPARE(store->items["t"], key);
    const QString replacement = fakeKey();
    QVERIFY(svc.replaceKey(replacement).ok());
    QCOMPARE(store->items["t"], replacement);
    // The key is now a session secret: redaction removes it even without a known prefix pattern.
    QVERIFY(!redactSecrets("x " + replacement + " y").contains(replacement));
    QVERIFY(!keyStateText(svc.keyState()).contains(replacement));
    store->items["t"] = "bad key with spaces";
    QCOMPARE(svc.keyState(), KeyState::Invalid);
}

void TestAiAccount::testKeyUsesTesterAndRedacts() {
    auto store = std::make_shared<MemoryStore>();
    AiAccountService svc(store, "t");
    QCOMPARE(svc.testKey([](const QString&) { return KeyTestResult{true, "key.valid", "ok"}; }).code, QString("key.missing"));
    const QString key = fakeKey();
    QVERIFY(svc.replaceKey(key).ok());
    QCOMPARE(svc.testKey({}).code, QString("key.no_tester"));
    QString seen;
    auto res = svc.testKey([&seen](const QString& k) {
        seen = k;
        return KeyTestResult{false, "key.invalid", "rejected key " + k};
    });
    QCOMPARE(seen, key);  // the tester gets the stored key
    QVERIFY(!res.ok);
    QCOMPARE(res.code, QString("key.invalid"));
    QVERIFY(!res.message.contains(key));
    QVERIFY(svc.testKey([](const QString&) { return KeyTestResult{true, "key.valid", "accepted"}; }).ok);
}

void TestAiAccount::removeKeyReportsLeftovers() {
    auto store = std::make_shared<MemoryStore>();
    AiAccountService svc(store, "t");
    QVERIFY(svc.replaceKey(fakeKey()).ok());
    store->failRemove = true;
    auto r = svc.removeKey();
    QVERIFY(!r.ok());
    QCOMPARE(QString::fromStdString(r.error().code), QString("cred.remove_failed"));
}

void TestAiAccount::localConnectionUpdateAndRemove() {
    auto store = std::make_shared<MemoryStore>();
    AiAccountService svc(store, "t");
    ProviderSettings s;
    s.limits.maxOutputTokens = 16384;
    QCOMPARE(QString::fromStdString(svc.updateLocalConnection(s, "http://192.168.1.4:1234/v1", "m", 0).error().code), QString("local.endpoint"));
    QCOMPARE(QString::fromStdString(svc.updateLocalConnection(s, "https://api.example.com/v1", "m", 0).error().code), QString("local.endpoint"));
    QVERIFY(!svc.updateLocalConnection(s, "http://127.0.0.1:1234/v1", "bad id with spaces", 0).ok());
    QVERIFY(!svc.updateLocalConnection(s, "http://127.0.0.1:1234/v1", "qwen/qwen3.8-27b", 8000).ok());  // context <= output
    auto ok = svc.updateLocalConnection(s, " http://127.0.0.1:1234/v1 ", "qwen/qwen3.8-27b", 66048);
    QVERIFY(ok.ok());
    s = ok.value();
    QCOMPARE(s.localEndpoint, QString("http://127.0.0.1:1234/v1"));
    QCOMPARE(s.local.contextTokens, 66048);
    s.provider = ProviderChoice::LocalCompatible;
    const QString tokenTarget = compatibleTokenTarget(s.localEndpoint);
    store->items[tokenTarget] = "lmstudio-token-fake-000000";
    store->items["t"] = fakeKey();
    // MG-4824: a token that cannot be deleted is reported, and the address by which it is found stays.
    TokenRemoval token = TokenRemoval::None;
    store->failRemove = true;
    s = svc.removeLocalConnection(s, &token);
    QVERIFY(token == TokenRemoval::StillStored);
    QCOMPARE(s.localEndpoint, QString("http://127.0.0.1:1234/v1"));
    QCOMPARE(s.provider, ProviderChoice::Offline);
    store->failRemove = false;
    s = svc.removeLocalConnection(s, &token);
    QVERIFY(token == TokenRemoval::Deleted);
    QVERIFY(!store->items.count(tokenTarget));
    QVERIFY(store->items.count("t"));  // the Claude key is untouched
    QCOMPARE(s.provider, ProviderChoice::Offline);
    QVERIFY(s.localEndpoint.isEmpty() && s.localModel.isEmpty());
    QCOMPARE(s.local.contextTokens, 0);
    // A Claude choice stays Claude when the local connection is removed.
    ProviderSettings c;
    c.provider = ProviderChoice::Claude;
    QCOMPARE(svc.removeLocalConnection(c, &token).provider, ProviderChoice::Claude);
    QVERIFY(token == TokenRemoval::None);
}

void TestAiAccount::privacyInputFollowsSettings() {
    const auto policy = defaultPrivacyPolicy();
    ProviderSettings s;
    QCOMPARE(privacyInputFor(s, policy).provider, mg::ai::ProviderKind::Offline);
    s.provider = ProviderChoice::Claude;
    s.claudeModel = "claude-test-model";
    auto in = privacyInputFor(s, policy);
    QCOMPARE(in.provider, mg::ai::ProviderKind::Claude);
    QVERIFY(in.remote);
    QCOMPARE(QString::fromStdString(in.destination), QString("api.anthropic.com"));
    s.provider = ProviderChoice::LocalCompatible;
    s.localEndpoint = "http://127.0.0.1:1234/v1";
    in = privacyInputFor(s, policy);
    QVERIFY(!in.remote);
    QCOMPARE(QString::fromStdString(in.destination), QString("127.0.0.1:1234"));
}

MG_QTEST_GUILESS_MAIN(test_ai_account, TestAiAccount)
#include "test_ai_account.moc"
