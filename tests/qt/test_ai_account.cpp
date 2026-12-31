// MG-591 key and account management service. The removal test uses the Windows store over a stand-in for
// the Windows calls (MG-4831) with a fake key, and proves the entry is gone afterwards; other slots use an in-memory
// store. No network: key testing goes through an injected tester.
#include "mg_test_main.h"
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QUuid>
#include <QtTest>
#include <map>

#include "../support/mg4741_counting_stores.h"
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
    bool unreadable = false;    // MG-4855
    bool noValue = false;       // something is stored, and its value can't be read
    bool lostAtRemove = false;  // the store answers, and can't be asked any more when the delete comes
    bool lateRemove = false;    // the delete is done, and reported as failed
    Result<bool> holds(const QString& t) const override {
        if (unreadable) return Result<bool>::fail("cred.read_failed", "denied");
        return items.count(t) > 0;
    }
    std::optional<QString> read(const QString& t) const override {
        if (unreadable || noValue) return std::nullopt;
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        const auto v = validateStoredSecret(t, s);  // MG-4613: the check of the real stores
        if (!v.ok()) return Result<bool>::fail(v.error().code, v.error().message);
        items[t] = v.value();
        return true;
    }
    Result<bool> remove(const QString& t) override {
        if (failRemove) return Result<bool>::fail("cred.delete", "denied");
        if (lostAtRemove) unreadable = true;
        if (unreadable) return false;  // as a desktop without a keyring: "nothing deleted"
        if (lateRemove) {
            items.erase(t);
            return Result<bool>::fail("cred.delete", "the answer came too late");
        }
        return items.erase(t) > 0;
    }
    QString backendName() const override { return "memory (test)"; }
};
}  // namespace

class TestAiAccount : public QObject {
    Q_OBJECT
private slots:
    void removalDeletesTheCredentialManagerEntry();
    void replaceValidatesAndNeverEchoes();
    void testKeyUsesTesterAndRedacts();
    void removeKeyReportsLeftovers();
    void aRemovalSaysWhatTheStoreHoldsAfterwards();
    void localConnectionUpdateAndRemove();
    void privacyInputFollowsSettings();
    void localTokenStored();         // MG-4613 FR-002, FR-003 (T004, T007)
    void localTokenAddressChange();  // MG-4613 FR-004 (T006)
};

void TestAiAccount::removalDeletesTheCredentialManagerEntry() {
    const auto api = std::make_shared<mgtest::CountingWindowsApi>();
    auto store = std::make_shared<WindowsCredentialStore>(api);
    const QString target = fakeTarget();
    AiAccountService svc(store, target);
    QCOMPARE(svc.keyState(), KeyState::None);
    const QString key = fakeKey();
    QVERIFY(svc.replaceKey(key).ok());
    QCOMPARE(store->read(target).value_or(QString()), key);  // really in the store
    QCOMPARE(svc.keyState(), KeyState::Stored);
    auto removed = svc.removeKey();
    QVERIFY(removed.ok());
    QVERIFY(removed.value());
    QVERIFY(!store->read(target).has_value());   // the entry is gone from the store
    QVERIFY(api->items.empty());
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
    // MG-4855 (Z-10): a store that can't be read is not "no key", and no one is asked to add one.
    store->unreadable = true;
    QCOMPARE(svc.keyState(), KeyState::Unreadable);
    bool asked = false;
    const auto unread = svc.testKey([&asked](const QString&) {
        asked = true;
        return KeyTestResult{true, "key.valid", "ok"};
    });
    QVERIFY(!unread.ok && !asked);
    QCOMPARE(unread.code, QString("key.unreadable"));
    QVERIFY2(unread.message.contains("Unlock the key store if it is locked, and try again."), qPrintable(unread.message));
    QVERIFY(unread.message.contains("can't be read right now") && !unread.message.contains("add"));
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

// MG-4855 FR-004: "deleted", "nothing stored" and "not known", each only when it is so.
void TestAiAccount::aRemovalSaysWhatTheStoreHoldsAfterwards() {
    auto store = std::make_shared<MemoryStore>();
    AiAccountService svc(store, "t");
    const auto notKnown = [](const Result<bool>& r) {
        return !r.ok() && r.error().code == kKeyStoreUnreadableCode && r.error().message.find("it is not known whether a Claude key is stored") != std::string::npos;
    };
    // A value that can't be read out: a failed delete leaves it, a good one deleted a key, not nothing.
    QVERIFY(svc.replaceKey(fakeKey()).ok());
    store->noValue = store->failRemove = true;
    auto r = svc.removeKey();
    QVERIFY(!r.ok() && r.error().code == "cred.remove_failed");
    store->failRemove = false;
    r = svc.removeKey();
    QVERIFY(r.ok() && r.value() && store->items.empty());
    r = svc.removeKey();
    QVERIFY(r.ok() && !r.value());  // now there really is none
    store->noValue = false;
    // A store that can't be asked says "nothing deleted": the key may be there.
    QVERIFY(svc.replaceKey(fakeKey()).ok());
    store->unreadable = true;
    QVERIFY(notKnown(svc.removeKey()));
    // The same when it goes away between the look and the delete: "deleted" would be wrong.
    store->unreadable = false;
    store->lostAtRemove = true;
    QVERIFY(notKnown(svc.removeKey()));
    QCOMPARE(store->items.size(), std::size_t(1));
    // The delete is done and reported as failed: the key is gone, and that is what the person hears.
    store->lostAtRemove = store->unreadable = false;
    store->lateRemove = true;
    r = svc.removeKey();
    QVERIFY(r.ok() && r.value() && store->items.empty());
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

// MG-4613: a token given with the local connection is stored, trimmed, under the server's target and never in the settings
// file; an empty token keeps it; a refused token saves the other fields; an address off this computer stores nothing.
void TestAiAccount::localTokenStored() {
    auto store = std::make_shared<MemoryStore>();
    AiAccountService svc(store, "t");
    ProviderSettings s;
    s.limits.maxOutputTokens = 16384;
    const QString token = QStringLiteral("lm-token-4613-fake-0000");
    const QString target = QStringLiteral("MidiGenesis/compatible-token/127.0.0.1:1234");
    auto r = svc.updateLocalConnection(s, "http://127.0.0.1:1234/v1", "qwen/qwen3.8-27b", 66048, QString("  " + token + " "));
    QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
    QVERIFY(r.value().tokenStored);
    QVERIFY(r.value().tokenRefusal.empty());
    QCOMPARE(store->items.count(target), std::size_t(1));
    QCOMPARE(store->items[target], token);
    QVERIFY(svc.hasLocalToken(r.value().settings));
    {  // the settings file never holds it
        QTemporaryDir d;
        const QString file = d.filePath("settings.ini");
        {
            QSettings q(file, QSettings::IniFormat);
            saveProviderSettings(q, r.value().settings);
            q.sync();
        }
        QFile f(file);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray bytes = f.readAll();
        QVERIFY(bytes.contains("127.0.0.1"));
        QCOMPARE(bytes.count(token.toUtf8()), qsizetype(0));
    }
    s = r.value().settings;
    auto again = svc.updateLocalConnection(s, "http://127.0.0.1:1234/v1", "qwen/qwen3.8-27b", 66048, QString());
    QVERIFY(again.ok());
    QVERIFY(!again.value().tokenStored);
    QCOMPARE(store->items[target], token);  // an empty field keeps the stored token
    auto absent = svc.updateLocalConnection(s, "http://127.0.0.1:1234/v1", "qwen/qwen3.8-27b", 66048, std::nullopt);
    QVERIFY(absent.ok());
    QCOMPARE(store->items[target], token);
    // T007 (a): an invalid token is refused alone; the address, model and context are saved and the old token kept.
    auto bad = svc.updateLocalConnection(s, "http://127.0.0.1:1234/v1", "other/model-2", 32768, QString("two\nlines-of-token"));
    QVERIFY(bad.ok());
    QCOMPARE(QString::fromStdString(bad.value().tokenRefusal), QString("cred.token_invalid"));
    QVERIFY(!bad.value().tokenStored);
    QCOMPARE(bad.value().settings.localModel, QString("other/model-2"));
    QCOMPARE(bad.value().settings.local.contextTokens, 32768);
    QCOMPARE(store->items[target], token);
    // T007 (b): an address off this computer is refused as today, before the token is looked at; nothing is stored.
    const auto before = store->items;
    auto far = svc.updateLocalConnection(s, "http://192.168.1.20:1234/v1", "qwen/qwen3.8-27b", 66048, QString("lm-token-4613-far-0000"));
    QVERIFY(!far.ok());
    QCOMPARE(QString::fromStdString(far.error().code), QString("local.endpoint"));
    QVERIFY(store->items == before);
}

// MG-4613: moving to another port removes the old server's token and gives the new one none; another path on the same
// server keeps it; Remove local connection removes it (unchanged).
void TestAiAccount::localTokenAddressChange() {
    auto store = std::make_shared<MemoryStore>();
    AiAccountService svc(store, "t");
    ProviderSettings s;
    s.limits.maxOutputTokens = 16384;
    const QString oldTarget = QStringLiteral("MidiGenesis/compatible-token/127.0.0.1:1234");
    const QString newTarget = QStringLiteral("MidiGenesis/compatible-token/127.0.0.1:8080");
    auto first = svc.updateLocalConnection(s, "http://127.0.0.1:1234/v1", "qwen/qwen3.8-27b", 66048, QString("lm-token-4613-move-0000"));
    QVERIFY(first.ok() && first.value().tokenStored);
    s = first.value().settings;
    auto moved = svc.updateLocalConnection(s, "http://127.0.0.1:8080/v1", "qwen/qwen3.8-27b", 66048, QString());
    QVERIFY(moved.ok());
    QCOMPARE(store->items.count(oldTarget), std::size_t(0));
    QCOMPARE(store->items.count(newTarget), std::size_t(0));
    QCOMPARE(moved.value().tokenRemovedFor, oldTarget);
    QVERIFY(!svc.hasLocalToken(moved.value().settings));
    // Another path on the same server keeps the token.
    auto again = svc.updateLocalConnection(s, "http://127.0.0.1:1234/v1", "qwen/qwen3.8-27b", 66048, QString("lm-token-4613-move-0000"));
    QVERIFY(again.ok());
    s = again.value().settings;
    auto path = svc.updateLocalConnection(s, "http://127.0.0.1:1234/other", "qwen/qwen3.8-27b", 66048, QString());
    QVERIFY(path.ok());
    QVERIFY(path.value().tokenRemovedFor.isEmpty());
    QCOMPARE(store->items.count(oldTarget), std::size_t(1));
    s = path.value().settings;
    TokenRemoval token = TokenRemoval::None;
    (void)svc.removeLocalConnection(s, &token);
    QVERIFY(token == TokenRemoval::Deleted);
    QCOMPARE(store->items.count(oldTarget), std::size_t(0));
}

MG_QTEST_GUILESS_MAIN(test_ai_account, TestAiAccount)
#include "test_ai_account.moc"
