// MG-989 qt.r7_credential_store: the credential-store seam. On every platform the Secret Service store is driven
// through a mock keyring (round trip, Windows validation codes, unavailable and locked refusals, redacted failure
// detail, invalid stored values, no file holds the key, no provider switch on a missing key). On Windows the platform
// store stays the Windows Credential Manager. The real keyring round trip runs only on Linux with a reachable Secret
// Service, with a mock key that is removed afterwards. Keys here are generated mock values, never real keys.
#include "mg_test_main.h"
#include <QDirIterator>
#include <QFile>
#include <QMap>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUuid>
#include <QtTest>

#include "midigenesis/qt/credentials.h"

using namespace mg::qt;

namespace {
QString mockKey() { return "sk-ant-mock-" + QUuid::createUuid().toString(QUuid::Id128) + "-notreal"; }
QString uniqueTarget() { return "MidiGenesis/test/r7/" + QUuid::createUuid().toString(QUuid::Id128); }

// In-memory keyring. `state` forces a refusal; `failDetail` is echoed as the transport detail of a Failed reply.
class MockKeyring final : public SecretServiceBackend {
public:
    SecretStatus state = SecretStatus::Ok;
    QString failDetail;
    QMap<QString, QByteArray> items;
    int calls = 0;

    SecretReply lookup(const QString& target) override {
        ++calls;
        if (state != SecretStatus::Ok) return refusal();
        SecretReply r;
        if (!items.contains(target)) { r.status = SecretStatus::NotFound; return r; }
        r.status = SecretStatus::Ok;
        r.secret = items.value(target);
        return r;
    }
    SecretReply store(const QString& target, const QByteArray& secret) override {
        ++calls;
        if (state != SecretStatus::Ok) return refusal();
        items.insert(target, secret);  // replace semantics
        SecretReply r;
        r.status = SecretStatus::Ok;
        return r;
    }
    SecretReply clear(const QString& target) override {
        ++calls;
        if (state != SecretStatus::Ok) return refusal();
        SecretReply r;
        r.status = items.remove(target) > 0 ? SecretStatus::Ok : SecretStatus::NotFound;
        return r;
    }

private:
    SecretReply refusal() const {
        SecretReply r;
        r.status = state;
        r.detail = failDetail;
        return r;
    }
};

QString code(const mg::Result<bool>& r) { return r.ok() ? QString() : QString::fromStdString(r.error().code); }
QString message(const mg::Result<bool>& r) { return r.ok() ? QString() : QString::fromStdString(r.error().message); }

// Every file under dir whose bytes contain needle.
QStringList filesContaining(const QString& dir, const QByteArray& needle) {
    QStringList hits;
    QDirIterator it(dir, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        if (f.open(QIODevice::ReadOnly) && f.readAll().contains(needle)) hits << f.fileName();
    }
    return hits;
}
}  // namespace

class TestR7CredentialStore : public QObject {
    Q_OBJECT
private slots:
    void platformStoreIsUnchangedOnWindows() {
        auto store = makePlatformCredentialStore();
        QVERIFY(store);
#ifdef _WIN32
        QCOMPARE(store->backendName(), QStringLiteral("Windows Credential Manager"));
        QVERIFY(dynamic_cast<WindowsCredentialStore*>(store.get()) != nullptr);
#else
        QCOMPARE(store->backendName(), QStringLiteral("Secret Service"));
        QVERIFY(dynamic_cast<SecretServiceCredentialStore*>(store.get()) != nullptr);
#endif
    }

    void mockRoundTrip() {
        auto ring = std::make_shared<MockKeyring>();
        SecretServiceCredentialStore store(ring);
        QCOMPARE(store.backendName(), QStringLiteral("Secret Service"));
        const QString target = uniqueTarget();
        const QString key = mockKey();
        QVERIFY(!store.read(target).has_value());
        auto w = store.write(target, "  " + key + "\n");  // trimmed like the Windows store
        QVERIFY2(w.ok(), qPrintable(message(w)));
        QCOMPARE(ring->items.value(target), key.toUtf8());
        QCOMPARE(store.read(target).value_or(QString()), key);
        const QString key2 = mockKey();
        QVERIFY(store.write(target, key2).ok());  // replace, no duplicate
        QCOMPARE(ring->items.size(), 1);
        QCOMPARE(store.read(target).value_or(QString()), key2);
        QVERIFY(store.remove(target).value());
        QVERIFY(!store.remove(target).value());
        QVERIFY(!store.read(target).has_value());
    }

    void validationCodesMatchWindows() {
        auto ring = std::make_shared<MockKeyring>();
        SecretServiceCredentialStore store(ring);
        const QString t = uniqueTarget();
        QCOMPARE(code(store.write(t, "")), QStringLiteral("cred.empty"));
        QCOMPARE(code(store.write(t, "short")), QStringLiteral("cred.too_short"));
        QCOMPARE(code(store.write(t, QString(600, 'a'))), QStringLiteral("cred.too_long"));
        QCOMPARE(code(store.write(t, "sk-ant-has a space-1234567890")), QStringLiteral("cred.bad_chars"));
        QCOMPARE(ring->calls, 0);  // validated before the keyring is contacted
        QVERIFY(ring->items.isEmpty());
    }

    void unavailableRefusesAndWritesNoFile() {
        QTemporaryDir home;
        QVERIFY(home.isValid());
        const QByteArray oldHome = qgetenv("HOME"), oldConfig = qgetenv("XDG_CONFIG_HOME"), oldData = qgetenv("XDG_DATA_HOME");
        qputenv("HOME", home.path().toUtf8());
        qputenv("XDG_CONFIG_HOME", (home.path() + "/config").toUtf8());
        qputenv("XDG_DATA_HOME", (home.path() + "/data").toUtf8());
        QStandardPaths::setTestModeEnabled(true);

        auto ring = std::make_shared<MockKeyring>();
        ring->state = SecretStatus::Unavailable;
        SecretServiceCredentialStore store(ring);
        const QString target = uniqueTarget();
        const QString key = mockKey();
        auto w = store.write(target, key);
        QCOMPARE(code(w), QStringLiteral("cred.secret_service_unavailable"));
        QVERIFY(message(w).contains("Secret Service"));
        QVERIFY(message(w).contains("GNOME Keyring"));
        QVERIFY(message(w).contains("the key was not saved"));
        QVERIFY(!message(w).contains(key));
        QVERIFY(!store.read(target).has_value());
        QVERIFY(store.remove(target).ok() && !store.remove(target).value());

        // The production backend without a Secret Service client answers Unavailable as well (Windows, Linux without
        // Qt D-Bus); with the platform store on Linux the same refusal applies.
#ifdef _WIN32
        SecretServiceCredentialStore real(makeSecretServiceBackend());
        QCOMPARE(code(real.write(target, key)), QStringLiteral("cred.secret_service_unavailable"));
#endif
        // No file under the temporary home, settings, data or app-data folders holds the key.
        const QStringList dirs = {home.path(), QStandardPaths::writableLocation(QStandardPaths::AppDataLocation),
                                  QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation),
                                  QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation),
                                  QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)};
        for (const auto& d : dirs) {
            if (d.isEmpty()) continue;
            const QStringList hits = filesContaining(d, key.toUtf8());
            QVERIFY2(hits.isEmpty(), qPrintable(hits.join(", ")));
        }
        QStandardPaths::setTestModeEnabled(false);
        qputenv("HOME", oldHome);
        qputenv("XDG_CONFIG_HOME", oldConfig);
        qputenv("XDG_DATA_HOME", oldData);
    }

    void lockedRefusesWithoutPrompt() {
        auto ring = std::make_shared<MockKeyring>();
        ring->state = SecretStatus::Locked;
        SecretServiceCredentialStore store(ring);
        const QString target = uniqueTarget();
        auto w = store.write(target, mockKey());
        QCOMPARE(code(w), QStringLiteral("cred.secret_service_locked"));
        QVERIFY(message(w).contains("locked"));
        QVERIFY(message(w).contains("The key was not saved."));
        QCOMPARE(ring->calls, 1);  // no automatic retry
        QVERIFY(!store.read(target).has_value());
        QCOMPARE(code(store.remove(target)), QStringLiteral("cred.secret_service_locked"));
    }

    void failureDetailIsRedacted() {
        auto ring = std::make_shared<MockKeyring>();
        const QString key = mockKey();
        ring->state = SecretStatus::Failed;
        ring->failDetail = "org.example.Error: rejected " + key + " Bearer abcdefgh";
        SecretServiceCredentialStore store(ring);
        auto w = store.write(uniqueTarget(), key);
        QCOMPARE(code(w), QStringLiteral("cred.write_failed"));
        QVERIFY(message(w).startsWith("the desktop keyring refused to store the key ("));
        QVERIFY(!message(w).contains(key));
        QVERIFY(!message(w).contains("abcdefgh"));
        QVERIFY(message(w).contains(kRedactionMarker));
        auto r = store.remove(uniqueTarget());
        QCOMPARE(code(r), QStringLiteral("cred.delete_failed"));
    }

    void invalidStoredValueIsMissingAndNoSwitch() {
        auto ring = std::make_shared<MockKeyring>();
        const QString target = uniqueTarget();
        ring->items.insert(target, QByteArray("bad key with spaces"));
        auto store = std::make_shared<SecretServiceCredentialStore>(ring);
        QVERIFY(store->read(target).has_value());  // the raw value is returned by the store ...
        CredentialPolicy policy;
        policy.target = target;
        CredentialOrigin origin = CredentialOrigin::CredentialManager;
        auto source = makeCredentialSource(store, policy, &origin);
        QVERIFY(!source().has_value());  // ... but the credential source treats it as missing (as on Windows)
        QCOMPARE(origin, CredentialOrigin::None);
        // Unavailable keyring: not connected, no fallback to another source.
        ring->state = SecretStatus::Unavailable;
        auto source2 = makeCredentialSource(store, policy, &origin);
        QVERIFY(!source2().has_value());
        QCOMPARE(origin, CredentialOrigin::None);
    }

    void realKeyringRoundTripOnLinux() {
#if defined(_WIN32)
        QSKIP("no Secret Service on this machine (Windows uses the Windows Credential Manager)");
#else
        auto backend = makeSecretServiceBackend();
        const QString probe = uniqueTarget();
        if (backend->lookup(probe).status == SecretStatus::Unavailable) QSKIP("no Secret Service on this machine");
        SecretServiceCredentialStore store(backend);
        const QString target = uniqueTarget();
        const QString key = mockKey();
        auto w = store.write(target, key);
        if (code(w) == QStringLiteral("cred.secret_service_locked")) QSKIP("the Secret Service keyring is locked on this machine");
        QVERIFY2(w.ok(), qPrintable(message(w)));
        QCOMPARE(store.read(target).value_or(QString()), key);
        QVERIFY(store.remove(target).value());
        QVERIFY(!store.read(target).has_value());
#endif
    }
};

MG_QTEST_GUILESS_MAIN(test_r7_credential_store, TestR7CredentialStore)
#include "test_r7_credential_store.moc"
