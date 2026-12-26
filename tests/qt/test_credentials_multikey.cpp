// MG-871 multi-key Claude credentials: one Windows Credential Manager entry per key label under an isolated test prefix
// ("MidiGenesis/test/<uuid>/ring/"), fake keys generated here (never real, never in fixtures), removed afterwards.
// No network call is made.
#include "mg_test_main.h"
#include <QUuid>
#include <QtTest>

#include <memory>
#include <vector>

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/key_ring_vault.h"

// Windows-only subject (tests/windows_only.cmake, chore C47a): off Windows the file compiles and every case skips.
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>
#endif

using namespace mg;
using namespace mg::qt;

namespace {
std::string fakeKey() { return "sk-ant-test-" + QUuid::createUuid().toString(QUuid::Id128).toStdString() + "-notreal"; }

// Every generic credential whose target starts with `prefix`.
QStringList targetsWithPrefix(const QString& prefix) {
    QStringList out;
#if defined(_WIN32)
    DWORD count = 0;
    PCREDENTIALW* creds = nullptr;
    const QString filter = prefix + "*";
    if (CredEnumerateW(reinterpret_cast<LPCWSTR>(filter.utf16()), 0, &count, &creds)) {
        for (DWORD i = 0; i < count; ++i) out << QString::fromWCharArray(creds[i]->TargetName);
        CredFree(creds);
    }
#else
    Q_UNUSED(prefix);
#endif
    return out;
}
}  // namespace

class TestCredentialsMultikey : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
#if !defined(_WIN32)
        QSKIP("Windows Credential Manager layout (MG-871); the Linux store is covered by test_r7_credential_store");
#endif
    }
    void init();
    void cleanup();
    void threeKeysPerLabelAndRemoval();
    void theStoreSaysWhetherAnythingIsStored();
    void invalidShapesAndLabelsAreRefused();
    void ringSourceFollowsTheActiveLabel();
    void productionPrefixIsTheRingPrefix();

private:
    QString base_;
    QString prefix_;
};

void TestCredentialsMultikey::init() {
    base_ = "MidiGenesis/test/" + QUuid::createUuid().toString(QUuid::Id128);
    prefix_ = base_ + "/ring/";
}

void TestCredentialsMultikey::cleanup() {
    WindowsCredentialStore store;
    for (const auto& t : targetsWithPrefix(base_)) (void)store.remove(t);
    QVERIFY(targetsWithPrefix(base_).isEmpty());
}

void TestCredentialsMultikey::threeKeysPerLabelAndRemoval() {
    auto store = std::make_shared<WindowsCredentialStore>();
    CredentialKeyVault vault(store, prefix_);
    const std::string a = fakeKey(), b = fakeKey(), c = fakeKey();
    QVERIFY(vault.put("k1", a).ok());
    QVERIFY(vault.put("k2", b).ok());
    QVERIFY(vault.put("k3", c).ok());
    QCOMPARE(vault.read("k1").value_or(QString()).toStdString(), a);
    QCOMPARE(vault.read("k2").value_or(QString()).toStdString(), b);
    QCOMPARE(vault.read("k3").value_or(QString()).toStdString(), c);
    QCOMPARE(targetsWithPrefix(prefix_).size(), 3);
    auto r = vault.remove("k2");
    QVERIFY(r.ok() && r.value());
    QVERIFY(!vault.has("k2"));
    QVERIFY(vault.has("k1") && vault.has("k3"));
    QCOMPARE(targetsWithPrefix(prefix_).size(), 2);
    // Nothing was written outside the test prefix (the production ring prefix is untouched by this test).
    for (const auto& t : targetsWithPrefix(base_)) QVERIFY(t.startsWith(prefix_));
    auto again = vault.remove("k2");
    QVERIFY(again.ok() && !again.value());
}

// MG-4683 T019: the Windows store's own answer to "is anything stored", which decides whether a key may be written.
void TestCredentialsMultikey::theStoreSaysWhetherAnythingIsStored() {
#if defined(_WIN32)
    CredentialKeyVault vault(std::make_shared<WindowsCredentialStore>(), prefix_);
    const auto answer = [&](const char* label) {
        const auto r = vault.stored(label);
        return r.ok() ? (r.value() ? 1 : 0) : -1;
    };
    const std::string a = fakeKey(), b = fakeKey();
    QCOMPARE(answer("k1"), 0);
    std::vector<mg::ai::StoredCredential> mine;
    QVERIFY(mg::ai::storeNewCredential(vault, "k1", a, mine).ok() && mine.size() == 1);
    QCOMPARE(answer("k1"), 1);
    const auto other = mg::ai::storeNewCredential(vault, "k1", b, mine);
    QVERIFY(!other.ok() && other.error().code == "keyring.label_stored" && vault.holdsSecret("k1", a));
    QVERIFY(mg::ai::takeBackCredentials(vault, mine).empty());
    QCOMPARE(answer("k1"), 0);
    // A damaged value, written past the key check: no usable key, but something is there and it stays.
    const QString target = vault.targetFor("k2");
    QVERIFY(target.startsWith("MidiGenesis/test/"));
    QByteArray damaged("damaged");
    CREDENTIALW c{};
    c.Type = CRED_TYPE_GENERIC;
    c.TargetName = const_cast<LPWSTR>(reinterpret_cast<LPCWSTR>(target.utf16()));
    c.CredentialBlobSize = static_cast<DWORD>(damaged.size());
    c.CredentialBlob = reinterpret_cast<LPBYTE>(damaged.data());
    c.Persist = CRED_PERSIST_SESSION;
    QVERIFY(CredWriteW(&c, 0));
    QVERIFY(!vault.has("k2"));
    QCOMPARE(answer("k2"), 1);
    const auto over = mg::ai::storeNewCredential(vault, "k2", b, mine);
    QVERIFY(!over.ok() && over.error().code == "keyring.label_stored" && !vault.has("k2"));
#endif
}

void TestCredentialsMultikey::invalidShapesAndLabelsAreRefused() {
    auto store = std::make_shared<WindowsCredentialStore>();
    CredentialKeyVault vault(store, prefix_);
    QCOMPARE(QString::fromStdString(vault.put("k1", "short").error().code), QString("cred.too_short"));
    QCOMPARE(QString::fromStdString(vault.put("k1", "sk-ant-test with spaces in it 0123").error().code), QString("cred.bad_chars"));
    QCOMPARE(QString::fromStdString(vault.put("k1", std::string("sk-ant-test-\x01\x02-0123456789abcdef")).error().code), QString("cred.bad_chars"));
    QCOMPARE(QString::fromStdString(vault.put("sk-pasted", fakeKey()).error().code), QString("keyring.bad_label"));
    QCOMPARE(QString::fromStdString(vault.put("bad label", fakeKey()).error().code), QString("keyring.bad_label"));
    QVERIFY(targetsWithPrefix(base_).isEmpty());
    // Messages never carry key text.
    const std::string k = "sk-ant-test-0123456789abcdef with space";
    QVERIFY(vault.put("k1", k).error().message.find("0123456789abcdef") == std::string::npos);
}

void TestCredentialsMultikey::ringSourceFollowsTheActiveLabel() {
    auto store = std::make_shared<WindowsCredentialStore>();
    auto vault = std::make_shared<CredentialKeyVault>(store, prefix_);
    const std::string a = fakeKey(), b = fakeKey();
    QVERIFY(vault->put("k1", a).ok());
    QVERIFY(vault->put("k2", b).ok());
    mg::ai::KeyRingLedger l;
    QVERIFY(mg::ai::addKey(l, "k1").ok());
    QVERIFY(mg::ai::addKey(l, "k2").ok());
    auto session = std::make_shared<mg::ai::KeyRingSession>(l, nullptr);
    auto source = makeKeyRingCredentialSource(vault, session);
    QCOMPARE(source().value_or(QString()).toStdString(), a);
    QVERIFY(session->creditExhausted("k1").ok());
    QCOMPARE(session->activeLabel(), std::string("k2"));
    QCOMPARE(source().value_or(QString()).toStdString(), b);
    // A key read through the vault is a registered session secret: redaction masks it.
    QVERIFY(!redactSecrets(QString::fromStdString("echo " + b)).contains(QString::fromStdString(b)));
}

void TestCredentialsMultikey::productionPrefixIsTheRingPrefix() {
    CredentialKeyVault vault(std::make_shared<WindowsCredentialStore>());
    QCOMPARE(vault.targetFor("k1"), QString("MidiGenesis/claude-api-key/ring/k1"));
    // Only the path is asked for; nothing is read. MG-4741: a test run gets none.
    QVERIFY(defaultKeyRingLedgerPath().isEmpty());
    qunsetenv("MG_NO_LIVE_CALLS");
    const QString path = defaultKeyRingLedgerPath();
    qputenv("MG_NO_LIVE_CALLS", "1");
    QVERIFY(path.endsWith("/keyring-ledger.json"));
}

MG_QTEST_GUILESS_MAIN(test_credentials_multikey, TestCredentialsMultikey)
#include "test_credentials_multikey.moc"
