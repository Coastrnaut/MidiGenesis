// MG-1302 (backlog CAP-0016 AC-1): the key store of the computer does not take the key, and the person keeps the key for this
// session only. The key is in the memory of the window's store object alone; after a restart no key is known, no file holds it,
// and a key that a store gives later is used only after the person's yes. Every provider here is a MOCK: the keyring backend and
// the model list are scripted, nothing is sent, no real key is used (the canary contains "fake"). Not proved here: what a keyring that
// is missing or locked answers. The guard of the test run refuses before it is asked (see FixedKeyring).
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
#include "midigenesis/qt/usersettings.h"
#include "midigenesis/workspace/consent_store.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {
const QString kCanary = QStringLiteral("sk-ant-api03-fake-session-canary-5b1e8d0000");
const QString kStoredKey = QStringLiteral("sk-ant-api03-fake-stored-later-key-00000000");
const QString kTarget = QString::fromLatin1(kClaudeCredentialTarget);

// MOCK keyring behind the real store object of Linux. In a test run (MG_NO_LIVE_CALLS=1) that object refuses the name of the real key
// with cred.live_refused before it asks any keyring, so these two stand for "a store that refuses before it is asked"; the fixed status
// is never read. A store that is asked and refuses is RefusingStore.
class FixedKeyring final : public SecretServiceBackend {
public:
    explicit FixedKeyring(SecretStatus status) : status_(status) {}
    SecretReply lookup(const QString&) override { return reply(status_); }
    SecretReply store(const QString&, const QByteArray&) override { return reply(status_); }
    SecretReply clear(const QString&) override { return reply(status_); }

private:
    static SecretReply reply(SecretStatus s) {
        SecretReply r;
        r.status = s;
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

// A store of this test that holds nothing and is asked to take the key, but refuses. (The keyring above is never asked to in a test
// run: MG_NO_LIVE_CALLS=1 keeps the name of the real key from every system store.)
class RefusingStore final : public CredentialStore {
public:
    int writes = 0;
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return ++writes, Result<bool>::fail("cred.write_failed", "the test store takes nothing"); }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return QStringLiteral("the refusing test store"); }
};

// The commit steps of the studio; the program "ends" after step `stopAfter` of an attempt (1 = its begin): nothing of this window goes on.
struct Stopped {};
class StoppingPort final : public StudioConnectCommitPort {
public:
    using StudioConnectCommitPort::StudioConnectCommitPort;
    int stopAfter = 0;  // 0: never
    Status beginSessionOnly() override { return step_ = 0, after(StudioConnectCommitPort::beginSessionOnly()); }
    Status recordConsent(const ListedClaudeModel& m) override { return after(StudioConnectCommitPort::recordConsent(m)); }
    Status applyProfile(const ListedClaudeModel& m) override { return after(StudioConnectCommitPort::applyProfile(m)); }
    Status keepForSession(const std::string& k) override { return after(StudioConnectCommitPort::keepForSession(k)); }

private:
    Status after(Status s) {
        if (++step_ == stopAfter) throw Stopped{};
        return s;
    }
    int step_ = 0;
};

// One studio window over the folder: a store object with the session's place, as MainWindow makes it.
struct Window {
    QString settings;
    std::shared_ptr<CredentialStore> store;
    std::shared_ptr<ConsentStore> consent;
    StoppingPort commit;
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
        // Two stores that the guard of the test run refuses before they are asked, and one that is asked once to take the key and refuses.
        const auto refusing = std::make_shared<RefusingStore>();
        for (const std::shared_ptr<CredentialStore>& store :
             {keyring(SecretStatus::Unavailable), keyring(SecretStatus::Locked), std::shared_ptr<CredentialStore>(refusing)}) {
            const int writesTried = store == refusing ? 1 : 0;
            QTemporaryDir dir;
            {
                Window w(dir.path(), store);
                const auto refused = w.connect();
                QCOMPARE(refusing->writes, writesTried);
                QVERIFY(!refused.connected && refused.offersSession);
                QCOMPARE(refused.error.kind, ConnectErrorKind::StoreFailed);
                QVERIFY(w.code() != "ok");
                const auto kept = w.keep();
                QVERIFY2(kept.connected && kept.sessionOnly, kept.statusText.c_str());
                QCOMPARE(refusing->writes, writesTried);  // FR-003: the key store isn't asked again
                QCOMPARE(kept.notices.front(), std::string(kSessionOnlyKeyText));
                QCOMPARE(w.models.calls, 1);
                const auto key = readClaudeKey(*w.store, kTarget);
                QVERIFY(key.ok());
                QCOMPARE(key.value(), kCanary);
                const AiAccountService account(w.store);
                QCOMPARE(account.keyState(), KeyState::SessionOnly);
                QCOMPARE(keyStateText(account.keyState()), QString::fromLatin1(kSessionOnlyKeyText));
            }
            // After the restart only a file could still hold the key (the key store took nothing).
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

    // Amendment 001 of MG-1302: after a damaged settings file a batch without a note counts as unknown, also when everything was confirmed
    // again. A batch noted afterwards doesn't. In settings that this run only has, a session's batch can't be noted.
    void lostBatchNotesAreUnknown() {
        using Key = SessionOnlyKey::BatchKey;
        QTemporaryDir dir;
        const QString file = dir.filePath("settings.ini"), a(32, QLatin1Char('a')), b(32, QLatin1Char('b')), c(32, QLatin1Char('c'));
        const SessionOnlyKey key(file);
        QVERIFY(key.batchKey(a) == Key::None);
        QVERIFY(key.noteBatch(a, Key::Session).ok() && key.batchKey(a) == Key::Session && key.batchKey(b) == Key::None);
        const auto tear = [&] {
            QFile f(file);
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QByteArray text = f.readAll();
            f.close();
            const auto at = text.indexOf("[sessionKeyBatches]");
            QVERIFY(at >= 0 && f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            QVERIFY(f.write(text.left(at + 6)) == at + 6);
        };
        tear();
        QVERIFY(key.batchKey(a) == Key::Unknown);
        {
            const auto s = openUserSettings(file);
            s->remove(kUnconfirmedKey);  // as after the limits were confirmed and a mode was chosen
            s->remove(kModeLostKey);
        }
        QVERIFY(key.batchKey(a) == Key::Unknown);
        QVERIFY(key.noteBatch(c, Key::Other).ok() && key.batchKey(c) == Key::Other && key.batchKey(a) == Key::Unknown);
        QVERIFY(key.noteBatch(c, Key::None).ok() && key.noteBatch(b, Key::Session).ok() && key.batchKey(b) == Key::Session);
        // A folder in place of the file can't be copied or written anew: a temporary file stands in for it until the program ends.
        QVERIFY(QFile::remove(file) && QDir().mkdir(file));
        QVERIFY(settingsForThisRunOnly(*openUserSettings(file)));
        QVERIFY(!key.noteBatch(b, Key::Session).ok() && key.batchKey(a) == Key::Unknown);
    }

    // The record can't be cleared: the entered key is stored and waits, and the message says what to do.
    void anEnteredKeyWaitsWhileTheRecordStays() {
        QTemporaryDir dir;
        const auto store = std::make_shared<OpenStore>();
        Window w(dir.path(), store);
        const QString record = w.settings + QStringLiteral(".stored");
        QVERIFY(QDir().mkpath(record + QStringLiteral("/in the way")));  // a folder with something in it can't be removed as a file
        AiAccountService account(store);
        const auto r = account.replaceKey(kStoredKey);
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string(kKeyNotConfirmedCode));
        QCOMPARE(QString::fromStdString(r.error().message),
                 QStringLiteral("The new key is stored, but it isn't used yet: a note beside the settings could not be written (%1). Press \"Use the stored key\" to try again.").arg(record));
        QCOMPARE(account.keyState(), KeyState::NotConfirmed);  // the state in which the settings show that button
        QVERIFY(store->sessionKey()->keep(kCanary).ok());
        const auto held = account.replaceKey(kStoredKey);
        QVERIFY(!held.ok() && !QString::fromStdString(held.error().message).contains(QStringLiteral("Press")));
        QCOMPARE(account.keyState(), KeyState::SessionOnly);
        QVERIFY(QDir(record).removeRecursively());
        QVERIFY(account.replaceKey(kStoredKey).ok());
        QCOMPARE(w.code(), std::string("ok"));
    }

    // The program ends after any step of keeping a key for this session: an older stored key still waits for the person's yes.
    void aStopAfterAnyStepNeedsTheYes() {
        for (int step = 1; step <= 4; ++step) {
            QTemporaryDir dir;
            {
                Window w(dir.path(), keyring(SecretStatus::Locked));
                QVERIFY(w.connect().offersSession);
                w.commit.stopAfter = step;
                bool stopped = false;
                try {
                    (void)w.keep();
                } catch (const Stopped&) {
                    stopped = true;
                }
                QVERIFY2(stopped, qPrintable(QStringLiteral("step %1").arg(step)));
            }
            const auto store = std::make_shared<OpenStore>();  // the key store is unlocked at the next start
            store->items[kTarget] = kStoredKey;
            Window next(dir.path(), store);
            QVERIFY2(next.code() == kKeyNotConfirmedCode, qPrintable(QStringLiteral("step %1: %2").arg(step).arg(QString::fromStdString(next.code()))));
            QVERIFY(!makeCredentialSource(store, {})().has_value());  // what a request asks for its key
            QVERIFY(canaryFiles(dir.path()).isEmpty());
        }
    }

    // An attempt that fails and is put back leaves the older stored key as it was: usable, or still waiting for a yes.
    void aFailedAttemptPutsTheRecordBack() {
        for (const bool waited : {false, true}) {
            QTemporaryDir dir;
            {
                Window w(dir.path(), keyring(SecretStatus::Locked));
                QVERIFY(w.connect().offersSession);
                if (waited) QVERIFY(w.store->sessionKey()->setRecord(true).ok());
                int saves = 0;  // the first change fails; taking it back works
                mg::ws::setConsentSavedForTest([&] { return ++saves == 1 ? Status::fail("ws.consent.store_io", "simulated: not saved") : okStatus(); });
                const auto r = w.keep();
                mg::ws::setConsentSavedForTest({});
                QVERIFY2(!r.connected && r.error.reason != "not_put_back", r.statusText.c_str());
                QVERIFY(!w.store->sessionKey()->held());
            }
            const auto store = std::make_shared<OpenStore>();
            store->items[kTarget] = kStoredKey;
            Window next(dir.path(), store);
            QCOMPARE(next.code(), std::string(waited ? kKeyNotConfirmedCode : "ok"));
        }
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
