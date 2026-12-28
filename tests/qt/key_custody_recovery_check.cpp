// MG-1300 (backlog CAP-0014 AC-1): with the desktop keyring unavailable (or locked), a connect with a pasted key fails
// with the storage error, commits nothing, offers exactly "work offline" and "use a local model", and after the studio
// objects are closed no file of the run folder holds the pasted canary. A planted store that falls back to writing the
// key into the settings file is found by the same search. Every provider here is a MOCK: the keyring backend and the
// model list are scripted, no network call is made, no real key is used (the canary contains "fake"). The keyring
// policy under test is the MG-989 Secret Service store, which runs on every platform over the mock backend.
#include "mg_test_main.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {
const QString kCanary = QStringLiteral("sk-ant-api03-fake-custody-canary-7f3a9c0000");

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

// PLANT: a store that, when the keyring refuses, keeps the key in the plain settings file instead (the forbidden
// plaintext fallback).
class PlaintextFallbackStore final : public CredentialStore {
public:
    PlaintextFallbackStore(std::shared_ptr<CredentialStore> inner, QString settingsFile) : inner_(std::move(inner)), file_(std::move(settingsFile)) {}
    std::optional<QString> read(const QString& t) const override { return inner_->read(t); }
    Result<bool> write(const QString& t, const QString& s) override {
        auto r = inner_->write(t, s);
        if (r.ok()) return r;
        QSettings ini(file_, QSettings::IniFormat);
        ini.setValue(QStringLiteral("providers/claude/apiKey"), s);
        ini.sync();
        return true;
    }
    Result<bool> remove(const QString& t) override { return inner_->remove(t); }
    QString backendName() const override { return QStringLiteral("plaintext fallback (plant)"); }

private:
    std::shared_ptr<CredentialStore> inner_;
    QString file_;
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

QStringList g_log;
void captureMessages(QtMsgType, const QMessageLogContext&, const QString& msg) { g_log << msg; }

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

struct Outcome {
    ConnectResult result;
    QStringList hits;
    int keyringStores = 0;
};

// One studio session: connect with the canary, then "quit" (every studio object closed), then search the run folder.
Outcome runSession(const QString& root, SecretStatus keyring, bool plant) {
    Outcome o;
    const QString settingsFile = QDir(root).filePath(QStringLiteral("studio.ini"));
    const QString consentFile = QDir(root).filePath(QStringLiteral("consent.ini"));
    {
        auto backend = std::make_shared<FixedKeyring>(keyring);
        std::shared_ptr<CredentialStore> store = std::make_shared<SecretServiceCredentialStore>(backend);
        if (plant) store = std::make_shared<PlaintextFallbackStore>(store, settingsFile);
        auto consent = std::make_shared<ConsentStore>(consentFile);
        StudioConnectCommitPort commit(store, consent, settingsFile, QStringLiteral("MidiGenesis/test/cap0014"));
        OnePageModels models;
        ClaudeConnector conn(models, commit);
        std::atomic<bool> cancel{false};
        o.result = conn.connect(kCanary.toStdString(), true, cancel);
        o.keyringStores = backend->stores;
    }  // quit: the connector, commit port, consent store and credential store are all destroyed here
    o.hits = canaryFiles(root);
    return o;
}
}  // namespace

class TestKeyCustodyRecovery : public QObject {
    Q_OBJECT
private slots:
    // MG-4683: before a ring key is stored the store is asked; only "not found" means that the label is free.
    void onlyNotFoundMeansNothingIsStored() {
        const auto ask = [](SecretStatus s) {
            const auto backend = std::make_shared<FixedKeyring>(s);
            const SecretServiceCredentialStore service(backend);
            const KeychainCredentialStore keychain(backend);
            // MG-4741: in a test run a store answers only for a name below MidiGenesis/test/; any other is "nothing stored".
            const QString target = QStringLiteral("MidiGenesis/test/cap0014");
            const auto a = service.holds(target), b = keychain.holds(target);
            if (a.ok() != b.ok()) return -2;
            return a.ok() ? (a.value() && b.value() ? 1 : 0) : -1;
        };
        QCOMPARE(ask(SecretStatus::Ok), 1);
        QCOMPARE(ask(SecretStatus::NotFound), 0);
        for (const auto s : {SecretStatus::Unavailable, SecretStatus::Locked, SecretStatus::Failed}) QCOMPARE(ask(s), -1);
    }
    void initTestCase() { qInstallMessageHandler(captureMessages); }
    void cleanupTestCase() { qInstallMessageHandler(nullptr); }

    void unavailableKeyringOffersRecoveryAndLeavesNoKey() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto o = runSession(dir.path(), SecretStatus::Unavailable, false);
        QVERIFY(!o.result.connected);
        QCOMPARE(o.result.error.kind, ConnectErrorKind::StoreFailed);
        QCOMPARE(o.keyringStores, 0);  // MG-4855: a keyring that can't say what it holds is not written to
        const auto offers = connectRecoveryOffers(o.result.error);
        QCOMPARE(offers.size(), std::size_t(2));
        QCOMPARE(recoveryOfferName(offers[0]), std::string("work_offline"));
        QCOMPARE(recoveryOfferName(offers[1]), std::string("local_model"));
        QVERIFY2(o.hits.isEmpty(), qPrintable(o.hits.join(", ")));
        QVERIFY(QString::fromStdString(o.result.error.message).indexOf(kCanary) < 0);
        QVERIFY(QString::fromStdString(o.result.statusText).indexOf(kCanary) < 0);
        // Nothing committed: no consent grant and no profile in the settings file.
        QSettings ini(QDir(dir.path()).filePath(QStringLiteral("studio.ini")), QSettings::IniFormat);
        QVERIFY2(ini.allKeys().filter(QStringLiteral("providers/")).isEmpty(), qPrintable(ini.allKeys().join(", ")));
        for (const auto& l : g_log) QVERIFY(l.indexOf(kCanary) < 0);
    }

    void lockedKeyringGivesTheSameRecovery() {
        QTemporaryDir dir;
        const auto o = runSession(dir.path(), SecretStatus::Locked, false);
        QVERIFY(!o.result.connected);
        QCOMPARE(o.result.error.kind, ConnectErrorKind::StoreFailed);
        QCOMPARE(connectRecoveryOffers(o.result.error).size(), std::size_t(2));
        QVERIFY(o.hits.isEmpty());
    }

    void recoveryIsOfferedOnlyForStorageFailures() {
        QVERIFY(connectRecoveryOffers(makeConnectError(ConnectErrorKind::InvalidKey)).empty());
        QVERIFY(connectRecoveryOffers(makeConnectError(ConnectErrorKind::KeyFormat)).empty());
        QVERIFY(connectRecoveryOffers(makeConnectError(ConnectErrorKind::Network)).empty());
    }

    void plaintextFallbackPlantIsFound() {
        QTemporaryDir dir;
        const auto o = runSession(dir.path(), SecretStatus::Unavailable, true);
        QVERIFY(o.result.connected);  // the plant hides the storage failure ...
        QCOMPARE(o.hits.size(), 1);   // ... and the search finds the key in the settings file
        QVERIFY(o.hits.front().endsWith(QStringLiteral("studio.ini")));
    }
};

MG_QTEST_GUILESS_MAIN(key_custody_recovery_check, TestKeyCustodyRecovery)
#include "key_custody_recovery_check.moc"
