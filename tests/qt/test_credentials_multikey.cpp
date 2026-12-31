// MG-871 multi-key Claude credentials: one entry of the Windows store per key label under an isolated test prefix
// ("MidiGenesis/test/<uuid>/ring/"), fake keys generated here (never real, never in fixtures). The Windows calls are a
// stand-in in memory (MG-4831); the real ones are checked by real.windows_credential_store. No network call is made.
#include "mg_test_main.h"
#include <QUuid>
#include <QtTest>

#include <memory>
#include <vector>

#include "../support/mg4741_counting_stores.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/key_ring_vault.h"

using namespace mg;
using namespace mg::qt;

namespace {
std::string fakeKey() { return "sk-ant-test-" + QUuid::createUuid().toString(QUuid::Id128).toStdString() + "-notreal"; }
}  // namespace

class TestCredentialsMultikey : public QObject {
    Q_OBJECT
private slots:
    void init();
    void threeKeysPerLabelAndRemoval();
    void theStoreSaysWhetherAnythingIsStored();
    void invalidShapesAndLabelsAreRefused();
    void ringSourceFollowsTheActiveLabel();
    void productionPrefixIsTheRingPrefix();

private:
    // Every stored entry whose name starts with `prefix`.
    QStringList targetsWithPrefix(const QString& prefix) const {
        QStringList out;
        for (const auto& [name, key] : api_->items)
            if (name.startsWith(prefix)) out << name;
        return out;
    }
    std::shared_ptr<mgtest::CountingWindowsApi> api_;
    QString base_;
    QString prefix_;
};

void TestCredentialsMultikey::init() {
    api_ = std::make_shared<mgtest::CountingWindowsApi>();
    base_ = "MidiGenesis/test/" + QUuid::createUuid().toString(QUuid::Id128);
    prefix_ = base_ + "/ring/";
}

void TestCredentialsMultikey::threeKeysPerLabelAndRemoval() {
    auto store = std::make_shared<WindowsCredentialStore>(api_);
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

// MG-4683: the store's own answer to "is anything stored", which decides whether a key may be written.
void TestCredentialsMultikey::theStoreSaysWhetherAnythingIsStored() {
    CredentialKeyVault vault(std::make_shared<WindowsCredentialStore>(api_), prefix_);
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
    api_->items[target] = "damaged";
    QVERIFY(!vault.has("k2"));
    QCOMPARE(answer("k2"), 1);
    const auto over = mg::ai::storeNewCredential(vault, "k2", b, mine);
    QVERIFY(!over.ok() && over.error().code == "keyring.label_stored" && !vault.has("k2"));
}

void TestCredentialsMultikey::invalidShapesAndLabelsAreRefused() {
    auto store = std::make_shared<WindowsCredentialStore>(api_);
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
    auto store = std::make_shared<WindowsCredentialStore>(api_);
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
    // MG-4882: a key another ring stored under the label after the preflight is not handed out.
    l.find("k1")->mark = mg::ai::makeKeyMark(a);
    auto marked = makeKeyRingCredentialSource(vault, std::make_shared<mg::ai::KeyRingSession>(l, nullptr));
    QCOMPARE(marked().value_or(QString()).toStdString(), a);
    QVERIFY(vault->put("k1", b).ok());
    QVERIFY(!marked().has_value());
    // A key read through the vault is a registered session secret: redaction masks it.
    QVERIFY(!redactSecrets(QString::fromStdString("echo " + b)).contains(QString::fromStdString(b)));
}

void TestCredentialsMultikey::productionPrefixIsTheRingPrefix() {
    CredentialKeyVault vault(std::make_shared<WindowsCredentialStore>(api_));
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
