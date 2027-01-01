// MG-4613: a local server's token. The stores here are in memory; the one case with the Windows store hands it only values
// that it refuses before it calls Windows. Nothing reads, writes or deletes in the computer's own credential store.
#include <QtTest/QtTest>

#include <map>
#include <memory>

#include "../support/mg4741_counting_stores.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/qt/ai_account.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/localserver.h"
#include "mg_test_main.h"

using namespace mg;
using namespace mg::qt;

namespace {
const QString kServer = "http://127.0.0.1:1234/v1", kOther = "http://127.0.0.1:8080/v1";
const QString kOld = "old-token-4613", kNew = "new-token-4613";

class MemoryBackend : public SecretServiceBackend {
public:
    std::map<QString, QByteArray> items;
    SecretReply lookup(const QString& t) override {
        const auto it = items.find(t);
        return it == items.end() ? SecretReply{SecretStatus::NotFound, {}, {}} : SecretReply{SecretStatus::Ok, it->second, {}};
    }
    SecretReply store(const QString& t, const QByteArray& s) override {
        items[t] = QByteArray(s.constData(), s.size());  // a copy: the store wipes its own
        return {SecretStatus::Ok, {}, {}};
    }
    SecretReply clear(const QString& t) override { return {items.erase(t) > 0 ? SecretStatus::Ok : SecretStatus::NotFound, {}, {}}; }
};

// The check of the real stores, and three faults.
class MemoryStore : public CredentialStore {
public:
    std::map<QString, QString> items;
    bool failWrite = false, loseWrite = false, failRemove = false;
    std::optional<QString> read(const QString& t) const override {
        const auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        const auto v = validateStoredSecret(t, s);
        if (!v.ok()) return Result<bool>::fail(v.error().code, v.error().message);
        if (failWrite) return Result<bool>::fail("cred.write_failed", "the store refused the write (test)");
        if (!loseWrite) items[t] = v.value();
        return true;
    }
    Result<bool> remove(const QString& t) override {
        if (failRemove) return Result<bool>::fail("cred.delete_failed", "the store refused the delete (test)");
        return items.erase(t) > 0;
    }
    QString backendName() const override { return "memory (test)"; }
};

struct Rig {
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    AiAccountService account{store, "t"};
    ProviderSettings settings;
    Rig() { settings.limits.maxOutputTokens = 16384; }
    // Saves the address with the token, as the settings page will; the saved settings are the next ones.
    LocalConnectionSave save(const QString& address, const QString& token, const QString& model = "model-a") {
        const auto r = account.updateLocalConnection(settings, address, model, 66048, token);
        if (!r.ok()) {
            QTest::qFail(r.error().message.c_str(), __FILE__, __LINE__);
            return {};
        }
        settings = r.value().settings;
        return r.value();
    }
    QString tokenFor(const QString& address) const { return store->read(compatibleTokenTarget(address)).value_or(QString()); }
};
QString codeOf(const Result<bool>& r) { return r.ok() ? QString("ok") : QString::fromStdString(r.error().code); }
}  // namespace

class TestCompatibleToken : public QObject {
    Q_OBJECT
private slots:
    void everyStoreHasTheSameCheck();
    void failedStoreKeepsTheOldToken();
    void newTokenIsStoredBeforeTheOldOneGoes();
    void namesOfOneServer();
    void removeDeletesEveryName();
};

// A token of 1 to 512 characters is stored and read back by every store; a Claude key keeps its 20 characters.
// Planted faults: 4613-key-check-for-tokens (secret service, keychain), 4613-windows-key-check.
void TestCompatibleToken::everyStoreHasTheSameCheck() {
    const QString token = compatibleTokenTarget(kServer), key = QString::fromLatin1(kClaudeCredentialTarget);
    const std::shared_ptr<CredentialStore> stores[] = {std::make_shared<SecretServiceCredentialStore>(std::make_shared<MemoryBackend>()),
                                                       std::make_shared<KeychainCredentialStore>(std::make_shared<MemoryBackend>()),
                                                       std::make_shared<MemoryStore>()};
    // MG-4741: with MG_NO_LIVE_CALLS=1 the platform stores refuse a server-token name whatever is behind them, after the token's
    // check: a good token then meets the guard (cred.live_refused), a bad one still the check (cred.token_invalid).
    const bool guarded = mg::ai::noLiveCalls();
    for (const auto& s : stores) {
        const bool platform = !std::dynamic_pointer_cast<MemoryStore>(s);
        const QString accepted = guarded && platform ? QString("cred.live_refused") : QString("ok");
        for (const QString& good : {QString("s"), QString("secret"), QString(512, 'a'), QString("!~\"\\/")}) {
            const QString kept = accepted == "ok" ? good : QString();
            QCOMPARE(codeOf(s->write(token, good)), accepted);
            QCOMPARE(s->read(token).value_or(QString()), kept);
            QCOMPARE(codeOf(writeCompatibleToken(*s, kServer, " " + good + " ")), accepted);
            QCOMPARE(s->read(token).value_or(QString()), kept);
        }
        for (const QString& bad : {QString(), QString("  "), QString(513, 'a'), QString("two words"), QString("two\nlines"), QString::fromUtf8("caf\xc3\xa9")}) {
            QCOMPARE(codeOf(s->write(token, bad)), QString("cred.token_invalid"));
            QCOMPARE(codeOf(writeCompatibleToken(*s, kServer, bad)), QString("cred.token_invalid"));
        }
        QCOMPARE(s->read(token).value_or(QString()), accepted == "ok" ? QString("!~\"\\/") : QString());  // the refusals kept the stored one
        QCOMPARE(codeOf(s->write(key, "secret")), QString("cred.too_short"));
        QVERIFY(!s->read(key).has_value());
    }
    const auto windowsCalls = std::make_shared<mgtest::CountingWindowsApi>();  // in memory: the person's key store is never asked
    WindowsCredentialStore windows(windowsCalls);
    QCOMPARE(codeOf(windows.write("MidiGenesis/compatible-token/mg4613.test:1", QString(513, 'a'))), QString("cred.token_invalid"));
    QCOMPARE(codeOf(windows.write("MidiGenesis/compatible-token/mg4613.test:1", "a b")), QString("cred.token_invalid"));
    QCOMPARE(windowsCalls->calls(), 0);  // refused before Windows is asked
}

// A store that refuses the write, one that loses it, and a token that is not allowed: at a new address the old connection
// stays whole, at the same address the other fields are saved; the old token is there each time.
// Planted fault: 4613-old-token-first.
void TestCompatibleToken::failedStoreKeepsTheOldToken() {
    for (const QString& fault : {QString("refused"), QString("lost"), QString("not allowed")}) {
        for (const QString& address : {kOther, kServer, QString("http://localhost:1234/v1")}) {
            Rig r;
            QVERIFY(r.save(kServer, kOld).tokenStored);
            r.store->failWrite = fault == "refused";
            r.store->loseWrite = fault == "lost";
            const auto s = r.save(address, fault == "not allowed" ? QString("two words") : kNew, "model-b");
            const QByteArray where = (fault + ", " + address).toUtf8();
            QVERIFY2(!s.tokenStored, where.constData());
            QCOMPARE(QString::fromStdString(s.tokenRefusal), QString(fault == "not allowed" ? "cred.token_invalid" : "cred.write_failed"));
            QVERIFY(s.tokenRemovedFor.isEmpty() && s.tokenLeftFor.isEmpty());
            QCOMPARE(r.store->items.size(), std::size_t(1));
            QCOMPARE(r.tokenFor(kServer), kOld);
            QCOMPARE(s.oldConnectionKept, address != kServer);
            QCOMPARE(r.settings.localEndpoint, kServer);
            QCOMPARE(r.settings.localModel, QString(address == kServer ? "model-b" : "model-a"));
            QVERIFY(r.account.hasLocalToken(r.settings));
        }
    }
}

void TestCompatibleToken::newTokenIsStoredBeforeTheOldOneGoes() {
    Rig r;
    QVERIFY(r.save(kServer, kOld).tokenStored);
    auto s = r.save(kOther, kNew);
    QVERIFY(s.tokenStored && !s.oldConnectionKept);
    QCOMPARE(s.tokenRemovedFor, compatibleTokenTarget(kServer));
    QCOMPARE(r.store->items.size(), std::size_t(1));
    QCOMPARE(r.tokenFor(kOther), kNew);
    // The old one cannot be deleted: the new one is stored, and the result names what is left.
    r.store->failRemove = true;
    s = r.save(kServer, kOld);
    QVERIFY(s.tokenStored && s.tokenRemovedFor.isEmpty());
    QCOMPARE(s.tokenLeftFor, compatibleTokenTarget(kOther));
    QCOMPARE(r.tokenFor(kServer), kOld);
}

void TestCompatibleToken::namesOfOneServer() {
    const QString p = "MidiGenesis/compatible-token/";
    QCOMPARE(compatibleTokenTargets("http://LocalHost:1234/v1"), QStringList({p + "localhost:1234", p + "127.0.0.1:1234", p + "::1:1234"}));
    QCOMPARE(compatibleTokenTargets("http://[::1]:1234/v1"), QStringList({p + "::1:1234", p + "127.0.0.1:1234", p + "localhost:1234"}));
    QCOMPARE(compatibleTokenTargets("http://127.0.0.2:1234/v1"), QStringList(p + "127.0.0.2:1234"));
    QCOMPARE(compatibleTokenTargets("https://llm.example.org/v1"), QStringList(p + "llm.example.org:443"));
    // Another spelling of the same server: an empty field deletes nothing; a new token replaces the old spelling's.
    Rig r;
    QVERIFY(r.save("http://localhost:1234/v1", kOld).tokenStored);
    auto s = r.save(kServer, QString());
    QVERIFY(s.tokenRemovedFor.isEmpty());
    QCOMPARE(r.tokenFor("http://localhost:1234/v1"), kOld);
    QVERIFY(r.save(kServer, kNew).tokenStored);
    QCOMPARE(r.store->items.size(), std::size_t(1));
    QCOMPARE(r.tokenFor(kServer), kNew);
}

// Planted fault: 4613-typed-name-only.
void TestCompatibleToken::removeDeletesEveryName() {
    const QString names[] = {"http://localhost:1234/v1", kServer, "http://[::1]:1234/v1"};
    for (const QString& address : names) {
        Rig r;
        r.save(address, QString());
        for (const QString& n : names) r.store->items[compatibleTokenTarget(n)] = kOld;
        r.store->items[compatibleTokenTarget(kOther)] = kNew;  // another server
        r.store->items["t"] = "the Claude key";
        TokenRemoval t = TokenRemoval::None;
        r.store->failRemove = true;
        auto s = r.account.removeLocalConnection(r.settings, &t);
        QVERIFY(t == TokenRemoval::StillStored && s.localEndpoint == address);
        r.store->failRemove = false;
        s = r.account.removeLocalConnection(s, &t);
        QVERIFY(t == TokenRemoval::Deleted && s.localEndpoint.isEmpty());
        QCOMPARE(r.store->items.size(), std::size_t(2));
        QVERIFY(r.store->items.count(compatibleTokenTarget(kOther)) && r.store->items.count("t"));
    }
}

MG_QTEST_GUILESS_MAIN(test_compatible_token, TestCompatibleToken)
#include "test_compatible_token.moc"
