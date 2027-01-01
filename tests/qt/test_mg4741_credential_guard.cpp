// MG-4741: with MG_NO_LIVE_CALLS=1 the Windows, Keychain and Secret Service stores refuse every target that is not a test
// target before they use their backend. Every store here stands over a counting stand-in with invented keys: no real store
// can be reached, also not with a planted fault.
#include "mg_test_main.h"
#include <QtTest>
#include <functional>

#include "../support/mg4741_counting_stores.h"
#include "midigenesis/qt/ai_account.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/key_ring_vault.h"
#include "midigenesis/qt/localserver.h"

using namespace mg;
using namespace mg::qt;

namespace {
const QString kKey = QStringLiteral("sk-ant-api03-FAKE-invented-0123456789abcdefghijklmnop");
const QString kTestTarget = QStringLiteral("MidiGenesis/test/mg4741");

struct Subject {
    std::shared_ptr<CredentialStore> store;
    std::function<int()> calls;
    std::function<void(const QString&)> plant;  // puts a value behind the store, without the store
};

Subject subject(const QString& kind) {
    if (kind == QLatin1String("windows")) {
        auto api = std::make_shared<mgtest::CountingWindowsApi>();
        return {std::make_shared<WindowsCredentialStore>(api), [api] { return api->calls(); }, [api](const QString& t) { api->items[t] = kKey; }};
    }
    auto ring = std::make_shared<mgtest::CountingKeyring>();
    std::shared_ptr<CredentialStore> store;
    if (kind == QLatin1String("keychain")) store = std::make_shared<KeychainCredentialStore>(ring);
    else store = std::make_shared<SecretServiceCredentialStore>(ring);
    return {store, [ring] { return ring->calls(); }, [ring](const QString& t) { ring->items[t] = kKey.toUtf8(); }};
}
}  // namespace

class TestMg4741CredentialGuard : public QObject {
    Q_OBJECT
private slots:
    void init() { qputenv("MG_NO_LIVE_CALLS", "1"); }
    void cleanup() {
        setPlatformCredentialStoreForTests({});
        setComputersCredentialStoreForTests({});
        qputenv("MG_NO_LIVE_CALLS", "1");
    }

    void realTargetIsRefused_data() {
        QTest::addColumn<QString>("kind");
        QTest::addColumn<QString>("target");
        const QString token = compatibleTokenTarget(QStringLiteral("http://127.0.0.1:1234"));
        QVERIFY(token.startsWith(QLatin1String("MidiGenesis/compatible-token/")));
        for (const char* kind : {"windows", "keychain", "secret-service"}) {
            QTest::addRow("%s claude key", kind) << QString(kind) << QString(kClaudeCredentialTarget);
            QTest::addRow("%s ring key", kind) << QString(kind) << QStringLiteral("MidiGenesis/claude-api-key/ring/main");
            QTest::addRow("%s server token", kind) << QString(kind) << token;
            QTest::addRow("%s near test name", kind) << QString(kind) << QStringLiteral("MidiGenesis/test-mg4741");
        }
    }
    void realTargetIsRefused() {
        QFETCH(QString, kind);
        QFETCH(QString, target);
        const Subject s = subject(kind);
        s.plant(target);
        QVERIFY(!s.store->read(target).has_value());
        QVERIFY(s.store->holds(target).ok() && !s.store->holds(target).value());  // MG-4683
        const auto w = s.store->write(target, kKey);
        QVERIFY(!w.ok());
        QCOMPARE(QString::fromStdString(w.error().code), QStringLiteral("cred.live_refused"));
        QVERIFY(!QString::fromStdString(w.error().message).contains(kKey));
        const auto r = s.store->remove(target);
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QStringLiteral("cred.live_refused"));
        QCOMPARE(s.calls(), 0);
        // A malformed key keeps its own code. A server token has its own shape (MG-4613: 1 to 512 characters without spaces), so "short"
        // is a good token there and a token with a space is the malformed one.
        const bool token = target.startsWith(QLatin1String("MidiGenesis/compatible-token/"));
        QCOMPARE(QString::fromStdString(s.store->write(target, token ? QStringLiteral("two words") : QStringLiteral("short")).error().code),
                 token ? QStringLiteral("cred.token_invalid") : QStringLiteral("cred.too_short"));
        // What the callers see: no key.
        QCOMPARE(QString::fromStdString(readClaudeKey(*s.store, target).error().code), QStringLiteral("cred.none"));
        CredentialPolicy policy;
        policy.target = target;
        CredentialOrigin origin = CredentialOrigin::CredentialManager;
        QVERIFY(!makeCredentialSource(s.store, policy, &origin)().has_value());
        QCOMPARE(int(origin), int(CredentialOrigin::None));
        QCOMPARE(s.calls(), 0);
    }

    void testTargetWorks_data() { kinds(); }
    void testTargetWorks() {
        QFETCH(QString, kind);
        const Subject s = subject(kind);
        QVERIFY(s.store->write(kTestTarget, kKey).ok());
        QCOMPARE(s.store->read(kTestTarget).value_or(QString()), kKey);
        QVERIFY(s.store->remove(kTestTarget).value());
        QVERIFY(!s.store->remove(kTestTarget).value());  // nothing left
        QCOMPARE(s.calls(), 4);
    }

    void withoutTheVariableNothingChanges_data() { kinds(); }
    void withoutTheVariableNothingChanges() {
        QFETCH(QString, kind);
        const Subject s = subject(kind);
        const QString target = kClaudeCredentialTarget;  // over a stand-in
        qunsetenv("MG_NO_LIVE_CALLS");
        QVERIFY(s.store->write(target, kKey).ok());
        QCOMPARE(s.store->read(target).value_or(QString()), kKey);
        QVERIFY(s.store->remove(target).value());
        QVERIFY(!s.store->remove(target).value());
        QCOMPARE(s.calls(), 4);
    }

    // The account service that names no store: the platform's store, here a stand-in.
    void accountWithoutAStore() {
        auto api = std::make_shared<mgtest::CountingWindowsApi>();
        api->items[kClaudeCredentialTarget] = kKey;
        setPlatformCredentialStoreForTests([api] { return std::make_shared<WindowsCredentialStore>(api); });
        AiAccountService account(nullptr, kClaudeCredentialTarget);
        QCOMPARE(int(account.keyState()), int(KeyState::None));
        QCOMPARE(QString::fromStdString(account.replaceKey(kKey).error().code), QStringLiteral("cred.live_refused"));
        const auto removed = account.removeKey();
        QVERIFY2(!removed.ok(), "a refused delete must not read as 'nothing was stored'");
        QCOMPARE(QString::fromStdString(removed.error().code), QStringLiteral("cred.live_refused"));
        QCOMPARE(api->calls(), 0);
        qunsetenv("MG_NO_LIVE_CALLS");
        QCOMPARE(int(account.keyState()), int(KeyState::Stored));
        QVERIFY(account.removeKey().value());
        QVERIFY(api->calls() > 0 && api->items.empty());
    }

    // MG-4831: a test run that names no store does not reach the computer's store, also not with a test name. A stand-in lies
    // where the computer's store would be, so a planted fault reaches only that.
    void aTestRunGetsNoRealStore() {
        auto api = std::make_shared<mgtest::CountingWindowsApi>();
        api->items[kTestTarget] = kKey;
        setComputersCredentialStoreForTests([api] { return std::make_shared<WindowsCredentialStore>(api); });
        const auto store = makePlatformCredentialStore();
        QVERIFY(!store->read(kTestTarget).has_value());
        QVERIFY(!store->write(kTestTarget, kKey).ok());
        QVERIFY(store->remove(kTestTarget).ok() && !store->remove(kTestTarget).value());
        const auto held = store->holds(kTestTarget);
        QVERIFY(!held.ok() || !held.value());
        const auto refused = store->write(kClaudeCredentialTarget, kKey);  // MG-4741's refusal stays as it was
        QVERIFY(!refused.ok());
        QCOMPARE(QString::fromStdString(refused.error().code), QStringLiteral("cred.live_refused"));
        AiAccountService account(nullptr, kTestTarget);
        QVERIFY(!account.replaceKey(kKey).ok());
        QCOMPARE(api->calls(), 0);
        // Without the mark of a test run the same call does reach it.
        qunsetenv("MG_NO_LIVE_CALLS");
        QCOMPARE(makePlatformCredentialStore()->read(kTestTarget).value_or(QString()), kKey);
        QCOMPARE(api->calls(), 1);
    }

    // The studio's window for the key ring: no default record in a test run. Only the path is asked for.
    void windowHasNoDefaultRecord() {
        QVERIFY(defaultKeyRingLedgerPath().isEmpty());
        qunsetenv("MG_NO_LIVE_CALLS");
        QVERIFY(defaultKeyRingLedgerPath().endsWith(QLatin1String("/keyring-ledger.json")));
    }

private:
    static void kinds() {
        QTest::addColumn<QString>("kind");
        for (const char* kind : {"windows", "keychain", "secret-service"}) QTest::newRow(kind) << QString(kind);
    }
};

MG_QTEST_GUILESS_MAIN(test_mg4741_credential_guard, TestMg4741CredentialGuard)
#include "test_mg4741_credential_guard.moc"
