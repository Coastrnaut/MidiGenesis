// MG-169 secure API credentials. Uses a uniquely named Windows Credential Manager target per test run and
// deletes it afterwards; the secrets are fake values generated here (never real keys, never stored in fixtures).
// No network call is made: the Claude adapter is pointed at a 127.0.0.1 mock server.
// Chore C47a: off Windows the store cases run against the portable Secret Service store policy over an in-memory
// keyring of this test (no real keyring is touched), and the malformed value is planted through that keyring.
#include "mg_test_main.h"
#include <QDirIterator>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QUuid>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/qt/credentials.h"

#include <memory>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>
#endif

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
// Fake secret generated per run: recognisable, never a real key.
QString fakeKey() { return "sk-ant-test-" + QUuid::createUuid().toString(QUuid::Id128) + "-notreal"; }
QString uniqueTarget() { return "MidiGenesis/test/" + QUuid::createUuid().toString(QUuid::Id128); }

#if !defined(_WIN32)
// In-memory keyring shared by the whole run, so a fresh store object reads what an earlier one wrote.
class MemoryKeyring final : public SecretServiceBackend {
public:
    SecretReply lookup(const QString& target) override {
        SecretReply r;
        r.status = items_.contains(target) ? SecretStatus::Ok : SecretStatus::NotFound;
        r.secret = items_.value(target);
        return r;
    }
    SecretReply store(const QString& target, const QByteArray& secret) override {
        items_.insert(target, secret);
        SecretReply r;
        r.status = SecretStatus::Ok;
        return r;
    }
    SecretReply clear(const QString& target) override {
        SecretReply r;
        r.status = items_.remove(target) > 0 ? SecretStatus::Ok : SecretStatus::NotFound;
        return r;
    }

private:
    QMap<QString, QByteArray> items_;
};
std::shared_ptr<SecretServiceBackend> sharedKeyring() {
    static const auto keyring = std::make_shared<MemoryKeyring>();
    return keyring;
}
#endif

// The store under test: the Windows Credential Manager on Windows (as before); elsewhere see the file comment.
std::shared_ptr<CredentialStore> platformStore() {
#if defined(_WIN32)
    return std::make_shared<WindowsCredentialStore>();
#else
    return std::make_shared<SecretServiceCredentialStore>(sharedKeyring());
#endif
}
}  // namespace

class TestCredentials : public QObject {
    Q_OBJECT
private slots:
    void cleanupTestCase();
    void validationRejectsInvalidKeys();
    void roundTripAndDeleteInCredentialManager();
    void invalidKeyIsNeverStored();
    void deletedKeyMeansCredentialMissingAndNoConnection();
    void devEnvironmentOverrideIsOptIn();
    void redactionCoversKeysAndHeaders();
    void claudeFailureTextIsRedacted();
    void secretNeverPersistedInPlaintext();
    void malformedStoredValueIsIgnored();

private:
    QStringList targets_;
};

void TestCredentials::cleanupTestCase() {
    const auto storePtr = platformStore();
    CredentialStore& store = *storePtr;
    for (const auto& t : targets_) (void)store.remove(t);
    for (const auto& t : targets_) QVERIFY(!store.read(t).has_value());
}

void TestCredentials::validationRejectsInvalidKeys() {
    QCOMPARE(QString::fromStdString(validateApiKey("").error().code), QString("cred.empty"));
    QCOMPARE(QString::fromStdString(validateApiKey("   ").error().code), QString("cred.empty"));
    QCOMPARE(QString::fromStdString(validateApiKey("short").error().code), QString("cred.too_short"));
    QCOMPARE(QString::fromStdString(validateApiKey(QString(600, 'a')).error().code), QString("cred.too_long"));
    QCOMPARE(QString::fromStdString(validateApiKey("sk-ant-has space-0123456789").error().code), QString("cred.bad_chars"));
    QCOMPARE(QString::fromStdString(validateApiKey(QString("sk-ant-tab\t0123456789abcdef")).error().code), QString("cred.bad_chars"));
    QCOMPARE(QString::fromStdString(validateApiKey(QString::fromUtf8("sk-ant-\xc3\xa9\xc3\xa9-0123456789abcdef")).error().code), QString("cred.bad_chars"));
    const QString k = fakeKey();
    QCOMPARE(validateApiKey("  " + k + "\n").value(), k);  // surrounding whitespace is trimmed
}

void TestCredentials::roundTripAndDeleteInCredentialManager() {
    const auto storePtr = platformStore();
    CredentialStore& store = *storePtr;
    const QString target = uniqueTarget();
    targets_ << target;
    const QString key = fakeKey();
    QVERIFY(!store.read(target).has_value());
    auto w = store.write(target, key);
    QVERIFY2(w.ok(), w.ok() ? "" : w.error().message.c_str());
    QCOMPARE(store.read(target).value_or(QString()), key);
    const QString key2 = fakeKey();
    QVERIFY(store.write(target, key2).ok());  // overwrite
    QCOMPARE(store.read(target).value_or(QString()), key2);
    auto d = store.remove(target);
    QVERIFY(d.ok() && d.value());
    QVERIFY(!store.read(target).has_value());
    auto d2 = store.remove(target);  // deleting again is not an error
    QVERIFY(d2.ok() && !d2.value());
}

void TestCredentials::invalidKeyIsNeverStored() {
    const auto storePtr = platformStore();
    CredentialStore& store = *storePtr;
    const QString target = uniqueTarget();
    targets_ << target;
    auto w = store.write(target, "bad key with spaces 12345");
    QVERIFY(!w.ok());
    QCOMPARE(QString::fromStdString(w.error().code), QString("cred.bad_chars"));
    QVERIFY(!store.read(target).has_value());
    QVERIFY(QString::fromStdString(w.error().message).indexOf("bad key") < 0);  // the rejected value is not echoed
}

void TestCredentials::deletedKeyMeansCredentialMissingAndNoConnection() {
    auto store = platformStore();
    const QString target = uniqueTarget();
    targets_ << target;
    const QString key = fakeKey();
    QVERIFY(store->write(target, key).ok());
    MockHttpServer srv;
    srv.body = R"({"type":"message","role":"assistant","model":"m","content":[{"type":"text","text":"ok"}],"stop_reason":"end_turn"})";
    ClaudeConfig cfg;
    cfg.baseUrl = QString("http://127.0.0.1:%1").arg(srv.port());
    cfg.model = "claude-test-model";
    cfg.network.mode = NetworkMode::LocalOnly;
    cfg.consent = [] { return true; };  // MG-171: protocol test opts in explicitly
    CredentialOrigin origin = CredentialOrigin::None;
    cfg.credential = makeCredentialSource(store, {target, false}, &origin);
    QCOMPARE(origin, CredentialOrigin::CredentialManager);
    StructuredRequest req;
    req.turns = {{"user", "hello"}};
    req.maxTokens = 16;
    {
        ClaudeMessagesProvider p(cfg);
        auto r = p.send(req);
        QVERIFY2(r.ok, describeFailure(r.failure).c_str());
        QCOMPARE(srv.lastHeader("authorization"), QByteArray("Bearer ") + key.toUtf8());
    }
    const int before = srv.connections;
    QVERIFY(store->remove(target).value());
    ClaudeMessagesProvider p2(cfg);
    auto r2 = p2.send(req);
    QCOMPARE(r2.failure.kind, FailureKind::CredentialMissing);
    QTest::qWait(150);
    QCOMPARE(srv.connections, before);
    // A target that was never written yields no key and origin None.
    CredentialOrigin o2 = CredentialOrigin::CredentialManager;
    auto src = makeCredentialSource(platformStore(), {uniqueTarget(), false}, &o2);
    QCOMPARE(o2, CredentialOrigin::None);
    QVERIFY(!src().has_value());
}

void TestCredentials::devEnvironmentOverrideIsOptIn() {
    const QString envKey = fakeKey();
    qputenv(kDevKeyEnvironmentVariable, envKey.toUtf8());
    const QString target = uniqueTarget();  // nothing stored here
    CredentialOrigin o = CredentialOrigin::None;
    auto off = makeCredentialSource(platformStore(), {target, false}, &o);
    QVERIFY(!off().has_value());  // default: environment ignored
    QCOMPARE(o, CredentialOrigin::None);
    auto on = makeCredentialSource(platformStore(), {target, true}, &o);
    QCOMPARE(on().value_or(QString()), envKey);
    QCOMPARE(o, CredentialOrigin::DevEnvironment);
    qputenv(kDevKeyEnvironmentVariable, "not a key");
    auto invalid = makeCredentialSource(platformStore(), {target, true}, &o);
    QVERIFY(!invalid().has_value());
    qunsetenv(kDevKeyEnvironmentVariable);
    QVERIFY(!CredentialPolicy{}.allowDevEnvironmentOverride);
}

void TestCredentials::redactionCoversKeysAndHeaders() {
    const QString key = fakeKey();
    QCOMPARE(redactSecrets("key=" + key, {key}), QString("key=[REDACTED]"));
    QVERIFY(!redactSecrets("token sk-ant-api03-ABCDEFghijkl_0123 done").contains("ABCDEF"));
    QCOMPARE(redactSecrets("Authorization: Bearer abc.def-123"), QString("Authorization: Bearer [REDACTED]"));
    QCOMPARE(redactSecrets("x-api-key: secretvalue123"), QString("x-api-key: [REDACTED]"));
    QCOMPARE(redactSecrets("nothing secret here"), QString("nothing secret here"));
    QCOMPARE(redactSecrets("a bc abc", {"bc", "  "}), QString("a bc abc"));  // too short to be a key: never used as a pattern
}

void TestCredentials::claudeFailureTextIsRedacted() {
    // A hostile or buggy server echoes the key back in its error message: the failure text must not carry it.
    const QString key = fakeKey();
    MockHttpServer srv;
    srv.status = 401;
    srv.reason = "Unauthorized";
    srv.body = QByteArray(R"({"type":"error","error":{"type":"authentication_error","message":"invalid x-api-key: )") + key.toUtf8() +
               R"x( (Bearer )x" + key.toUtf8() + R"x()"},"request_id":"req_1"})x";
    ClaudeConfig cfg;
    cfg.baseUrl = QString("http://127.0.0.1:%1").arg(srv.port());
    cfg.model = "claude-test-model";
    cfg.network.mode = NetworkMode::LocalOnly;
    cfg.consent = [] { return true; };  // MG-171: protocol test opts in explicitly
    cfg.credential = [key] { return std::optional<QString>(key); };
    ClaudeMessagesProvider p(cfg);
    StructuredRequest req;
    req.turns = {{"user", "hello"}};
    req.maxTokens = 16;
    auto r = p.send(req);
    QCOMPARE(r.failure.kind, FailureKind::Authentication);
    const std::string d = describeFailure(r.failure);
    QVERIFY2(d.find(key.toStdString()) == std::string::npos, d.c_str());
    QVERIFY(d.find("[REDACTED]") != std::string::npos);
}

void TestCredentials::secretNeverPersistedInPlaintext() {
    // Storing a key touches only the Credential Manager: settings files, the working directory and this
    // process's temp area never contain it.
    QTemporaryDir dir;
    const QString ini = dir.filePath("settings.ini");
    {
        QSettings s(ini, QSettings::IniFormat);
        NetworkSettings n;
        n.mode = NetworkMode::ApprovedRemote;
        n.allowlist = knownProviderEntries();
        saveNetworkSettings(s, n);
        s.sync();
    }
    const auto storePtr = platformStore();
    CredentialStore& store = *storePtr;
    const QString target = uniqueTarget();
    targets_ << target;
    const QString key = fakeKey();
    QVERIFY(store.write(target, key).ok());
    QDirIterator it(dir.path(), QDir::Files, QDirIterator::Subdirectories);
    int files = 0;
    while (it.hasNext()) {
        QFile f(it.next());
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY2(!f.readAll().contains(key.toUtf8()), qPrintable(f.fileName()));
        ++files;
    }
    QVERIFY(files >= 1);
    // Source tree guard: no product code reads keys from QSettings or writes them to files.
    QDirIterator src(QString(MG_FIXTURE_DIR) + "/../../src", {"*.cpp", "*.h"}, QDir::Files, QDirIterator::Subdirectories);
    int scanned = 0;
    while (src.hasNext()) {
        QFile f(src.next());
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray text = f.readAll();
        QVERIFY2(!text.contains("apiKey\"") && !text.contains("api_key\"") && !text.contains("network/apiKey"), qPrintable(f.fileName()));
        ++scanned;
    }
    QVERIFY(scanned > 50);
    QVERIFY(store.remove(target).value());
}

void TestCredentials::malformedStoredValueIsIgnored() {
    // A value edited outside MidiGenesis (here written directly through the Win32 API) that is not a well-formed
    // key is treated as missing and never sent.
    const QString target = uniqueTarget();
    targets_ << target;
    QByteArray blob = "not a valid key";
#if defined(_WIN32)
    CREDENTIALW c{};
    c.Type = CRED_TYPE_GENERIC;
    c.TargetName = const_cast<LPWSTR>(reinterpret_cast<LPCWSTR>(target.utf16()));
    c.CredentialBlobSize = static_cast<DWORD>(blob.size());
    c.CredentialBlob = reinterpret_cast<LPBYTE>(blob.data());
    c.Persist = CRED_PERSIST_LOCAL_MACHINE;
    QVERIFY(CredWriteW(&c, 0));
#else
    QVERIFY(sharedKeyring()->store(target, blob).status == SecretStatus::Ok);  // written past the store's validation
#endif
    auto store = platformStore();
    QVERIFY(store->read(target).has_value());  // something is stored ...
    CredentialOrigin origin = CredentialOrigin::CredentialManager;
    auto src = makeCredentialSource(store, {target, false}, &origin);
    QCOMPARE(origin, CredentialOrigin::None);  // ... but it is not a usable key
    QVERIFY(!src().has_value());
    QVERIFY(store->remove(target).value());
}

MG_QTEST_GUILESS_MAIN(test_credentials, TestCredentials)
#include "test_credentials.moc"
