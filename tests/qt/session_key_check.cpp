// MG-1302 (backlog CAP-0016 AC-1): the key store of the computer is missing or locked, and the person keeps the key for this
// session only. The key is in the memory of the window's store object alone; after a restart no key is known, no file holds it,
// and a key that a store gives later is used only after the person's yes. Every provider here is a MOCK: the keyring backend and
// the model list are scripted, nothing is sent, no real key is used (the canary contains "fake").
#include "mg_test_main.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>
#include <map>
#include <memory>

#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/qt/ai_account.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/workspace/consent_store.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {
const QString kCanary = QStringLiteral("sk-ant-api03-fake-session-canary-5b1e8d0000");
const QString kStoredKey = QStringLiteral("sk-ant-api03-fake-stored-later-key-00000000");
const QString kTarget = QString::fromLatin1(kClaudeCredentialTarget);

// MOCK keyring that answers one fixed status to every call (Unavailable: no Secret Service; Locked: locked keyring).
class FixedKeyring final : public SecretServiceBackend {
public:
    explicit FixedKeyring(SecretStatus s) : status_(s) {}
    SecretReply lookup(const QString&) override { return reply(); }
    SecretReply store(const QString&, const QByteArray&) override {
        ++stores;
        return reply();
    }
    SecretReply clear(const QString&) override { return reply(); }
    int stores = 0;

private:
    SecretReply reply() const {
        SecretReply r;
        r.status = status_;
        r.detail = QStringLiteral("mock keyring");
        return r;
    }
    SecretStatus status_;
};

// Scripted MOCK model list: one page with one Opus model.
struct OnePageModels final : ClaudeModelsPort {
    int calls = 0;
    ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        ++calls;
        return {ProviderFailure{},
                "{\"data\":[{\"type\":\"model\",\"id\":\"claude-opus-fake\",\"display_name\":\"Claude Opus Fake\",\"created_at\":"
                "\"2026-09-01T00:00:00Z\",\"lifecycle\":\"active\",\"line\":\"opus\",\"max_input_tokens\":200000,\"max_tokens\":64000}],"
                "\"has_more\":false,\"last_id\":null}"};
    }
    bool isMock() const override { return true; }
};

// Files under `root` (recursively, raw bytes, UTF-8 and UTF-16) that contain the canary.
QStringList canaryFiles(const QString& root) {
    QStringList hits;
    const QByteArray utf8 = kCanary.toUtf8();
    const QByteArray utf16(reinterpret_cast<const char*>(kCanary.utf16()), kCanary.size() * 2);
    QDirIterator it(root, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) continue;
        const QByteArray all = f.readAll();
        if (all.contains(utf8) || all.contains(utf16)) hits << path;
    }
    return hits;
}

// A store of this test that takes keys.
class OpenStore final : public CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        const auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override { return items[t] = s, Result<bool>(true); }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return QStringLiteral("the test store"); }
};

// One studio window over the folder: a store object with the session's place, as MainWindow makes it.
struct Window {
    QString settings;
    std::shared_ptr<CredentialStore> store;
    std::shared_ptr<ConsentStore> consent;
    StudioConnectCommitPort commit;
    OnePageModels models;
    ClaudeConnector connector{models, commit};
    ValidationOutcome checked;
    Window(const QString& root, std::shared_ptr<CredentialStore> s)
        : settings(QDir(root).filePath(QStringLiteral("studio.ini"))),
          store(std::move(s)),
          consent(std::make_shared<ConsentStore>(QDir(root).filePath(QStringLiteral("consent.ini")))),
          commit(store, consent, settings) {
        store->useSessionKey(std::make_shared<SessionOnlyKey>(settings));
    }
    ConnectResult connect() {
        std::atomic<bool> cancel{false};
        commit.noteYes();
        checked = connector.validate(kCanary.toStdString(), true, cancel);
        return connector.commit(kCanary.toStdString(), checked);
    }
    ConnectResult keep() { return connector.commit(kCanary.toStdString(), checked, false, KeyCustody::SessionOnly); }
    std::string code() const {
        const auto k = readClaudeKey(*store, kTarget);
        return k.ok() ? "ok" : k.error().code;
    }
};
std::shared_ptr<CredentialStore> keyring(SecretStatus s) { return std::make_shared<SecretServiceCredentialStore>(std::make_shared<FixedKeyring>(s)); }
}  // namespace

class TestSessionKey : public QObject {
    Q_OBJECT
private slots:
    void keptForThisSessionOnly() {
        for (const SecretStatus status : {SecretStatus::Unavailable, SecretStatus::Locked}) {
            QTemporaryDir dir;
            {
                Window w(dir.path(), keyring(status));
                const auto refused = w.connect();
                QVERIFY(!refused.connected && refused.offersSession);
                QCOMPARE(refused.error.kind, ConnectErrorKind::StoreFailed);
                QVERIFY(w.code() != "ok");
                const auto kept = w.keep();
                QVERIFY2(kept.connected && kept.sessionOnly, kept.statusText.c_str());
                QCOMPARE(kept.notices.front(), std::string(kSessionOnlyKeyText));
                QCOMPARE(w.models.calls, 1);
                const auto key = readClaudeKey(*w.store, kTarget);
                QVERIFY(key.ok());
                QCOMPARE(key.value(), kCanary);
                const AiAccountService account(w.store);
                QCOMPARE(account.keyState(), KeyState::SessionOnly);
                QCOMPARE(keyStateText(account.keyState()), QString::fromLatin1(kSessionOnlyKeyText));
            }
            Window again(dir.path(), keyring(status));
            QVERIFY(again.code() != "ok");
            Window emptyStore(dir.path(), std::make_shared<OpenStore>());
            QCOMPARE(emptyStore.code(), std::string("cred.none"));
            QVERIFY2(canaryFiles(dir.path()).isEmpty(), qPrintable(canaryFiles(dir.path()).join(", ")));
        }
    }

    // A key that a store gives after a session-only one waits for the person; also when the record can't be read.
    void aStoredKeyWaitsForAYes() {
        QTemporaryDir dir;
        {
            Window w(dir.path(), keyring(SecretStatus::Unavailable));
            (void)w.connect();
            QVERIFY(w.keep().connected);
        }
        const auto store = std::make_shared<OpenStore>();
        store->items[kTarget] = kStoredKey;
        Window w(dir.path(), store);
        QCOMPARE(w.code(), std::string(kKeyNotConfirmedCode));
        QVERIFY(!makeCredentialSource(store, {})().has_value());  // what a request asks for its key
        AiAccountService account(store);
        QCOMPARE(account.keyState(), KeyState::NotConfirmed);
        int asked = 0;
        QCOMPARE(account.testKey([&](const QString&) { return ++asked, KeyTestResult{}; }).code, QStringLiteral("key.not_confirmed"));
        QCOMPARE(asked, 0);
        QVERIFY(account.confirmStoredKey().ok());
        QCOMPARE(w.code(), std::string("ok"));

        QFile record(w.settings + QStringLiteral(".stored"));
        QVERIFY(record.open(QIODevice::WriteOnly | QIODevice::Truncate));
        QVERIFY(record.write("sess") == 4);
        record.close();
        QCOMPARE(w.code(), std::string(kKeyNotConfirmedCode));
        QVERIFY(account.replaceKey(kStoredKey).ok());  // a key that the person enters is confirmed by that
        QCOMPARE(w.code(), std::string("ok"));
    }

    void forgottenAndReplaced() {
        QTemporaryDir dir;
        Window w(dir.path(), std::make_shared<OpenStore>());
        QVERIFY(w.store->sessionKey()->keep(kStoredKey).ok());
        QVERIFY(w.store->sessionKey()->keep(kCanary).ok());
        QCOMPARE(readClaudeKey(*w.store, kTarget).value(), kCanary);
        AiAccountService account(w.store);
        QVERIFY(account.forgetSessionKey());
        QVERIFY(!account.forgetSessionKey());
        QCOMPARE(w.code(), std::string("cred.none"));
        QVERIFY(w.store->sessionKey()->keep(kCanary).ok());
        QVERIFY(w.connect().connected);  // the store works again: the key is stored, the session's one is gone
        QCOMPARE(account.keyState(), KeyState::Stored);
        QVERIFY(!w.store->sessionKey()->held());
    }

    // A working key store: as before, and no choice. Another reason than the key store: no choice, and the file is named.
    void onlyTheKeyStoreOffersIt() {
        QTemporaryDir dir;
        Window w(dir.path(), std::make_shared<OpenStore>());
        const auto r = w.connect();
        QVERIFY(r.connected && !r.offersSession && !r.sessionOnly);
        QCOMPARE(w.code(), std::string("ok"));

        QTemporaryDir other;
        Window blocked(other.path(), std::make_shared<OpenStore>());
        const QString file = blocked.consent->storePath();
        int saves = 0;
        mg::ws::setConsentSavedForTest([&] { return ++saves == 1 ? Status::fail("ws.consent.store_io", "simulated: not saved") : okStatus(); });
        const auto no = blocked.connect();
        mg::ws::setConsentSavedForTest({});
        QVERIFY(!no.connected && !no.offersSession);
        QVERIFY2(no.statusText.find(QFileInfo(file).fileName().toStdString()) != std::string::npos, no.statusText.c_str());

        // The command line has no window: it can't keep a key for a session.
        StudioConnectCommitPort commandLine(keyring(SecretStatus::Unavailable), blocked.consent, w.settings);
        ClaudeConnector c(w.models, commandLine);
        QVERIFY(!c.commit(kCanary.toStdString(), w.checked).offersSession);
        QVERIFY(!c.commit(kCanary.toStdString(), w.checked, false, KeyCustody::SessionOnly).connected);
    }
};

MG_QTEST_GUILESS_MAIN(session_key_check, TestSessionKey)
#include "session_key_check.moc"
