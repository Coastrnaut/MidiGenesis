// MG-1329 (CAP-0043 AC-1): with a key-ring label in the settings, the connect takes its key only from the key ring, also
// when a plain-text key file is there; and a pinned run keeps only answers that name the pinned model. The credential store
// is in memory, both keys are made at run time and marked "fake", the provider is a scripted double: no network, 0 USD.
// Planted routes prove that the checks see a key file that is read and a key from another place.
#include <QFile>
#include <QTemporaryDir>
#include <QUuid>
#include <QtTest>

#include <map>

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/key_ring_vault.h"
#include "midigenesis/qt/keyfile.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "mg_test_main.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {
const QString kPrefix = QStringLiteral("MidiGenesis/test/cap0043/ring/");
const QString kPin = QStringLiteral("claude-pin-a");

QString fakeKey() { return QStringLiteral("sk-ant-api03-fake-") + QUuid::createUuid().toString(QUuid::Id128); }

class MemoryStore : public CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        const auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return QStringLiteral("memory (test)"); }
};

// What the provider double saw: the key of every request, and the model name its next answers carry.
struct Wire {
    QStringList keys;
    std::string served = kPin.toStdString();
};

class Adapter : public ModelProvider {
public:
    Adapter(std::shared_ptr<Wire> wire, CredentialSource key) : wire_(std::move(wire)), key_(std::move(key)) {}
    std::string name() const override { return "mock:cap0043"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override {
        ProviderCapabilities c;
        c.kind = ProviderKind::Mock;
        c.systemPrompt = c.structuredOutput = true;
        return c;
    }
    StructuredResponse send(const StructuredRequest&) override {
        wire_->keys << (key_ ? key_().value_or(QString()) : QString());
        StructuredResponse r;
        r.ok = true;
        r.text = "answer";
        r.stopReason = StopReason::EndTurn;
        r.model = wire_->served;
        r.providerName = name();
        r.isMock = true;
        return r;
    }

private:
    std::shared_ptr<Wire> wire_;
    CredentialSource key_;
};

// How a connect gets its key: the product, or a planted build.
using Connect = std::function<Result<CredentialSource>(const QString& label, std::shared_ptr<CredentialKeyVault>, const std::function<CredentialSource()>& oldRoute)>;

struct Desk {
    QTemporaryDir dir;
    QString ringKey = fakeKey(), fileKey = fakeKey(), managerKey = fakeKey();
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    std::shared_ptr<CredentialKeyVault> vault = std::make_shared<CredentialKeyVault>(store, kPrefix);
    int fileReads = 0;
    std::shared_ptr<Wire> wire = std::make_shared<Wire>();
    ProviderFactory factory;

    Desk() {
        QFile f(dir.filePath(QStringLiteral("keys-of-this-test.txt")));
        if (f.open(QIODevice::WriteOnly)) f.write("person@example.invalid\n" + fileKey.toLatin1() + "\n");
        store->items[QString::fromLatin1(kClaudeCredentialTarget)] = managerKey;
        (void)vault->put("ring-a", ringKey.toStdString());
        (void)vault->put("ring-b", fakeKey().toStdString());
        factory.setAdapterBuilder([w = wire](const AdapterSpec& s) -> std::unique_ptr<ModelProvider> { return std::make_unique<Adapter>(w, s.claude->credential); });
    }

    // Today's route: the first account of the key file, read here and counted.
    CredentialSource oldRoute() {
        ++fileReads;
        auto parsed = loadKeyFile(dir.filePath(QStringLiteral("keys-of-this-test.txt")));
        const QString key = parsed.ok() && !parsed.value().accounts.empty() ? QString::fromStdString(parsed.value().accounts[0].key) : QString();
        return [key] { return std::optional<QString>(key); };
    }

    ProviderSettings settings(const QString& label) const {
        ProviderSettings p;
        p.provider = ProviderChoice::Claude;
        p.claudeModel = p.claudePinnedModel = kPin;
        p.keyRingLabel = label;
        return p;
    }

    // One action of the person: connect with the settings, build a chain of this window and send once. Returns the code
    // of the refusal, or "" when the answer was kept.
    std::string act(const ProviderSettings& p, const Connect& connect = connectCredentialSource, StructuredResponse* out = nullptr) {
        auto key = connect(p.keyRingLabel, vault, [this] { return oldRoute(); });
        if (!key.ok()) return key.error().code;
        ProviderChainOptions o;
        o.claude = claudeConfigFrom(p, NetworkSettings{}, key.value(), [] { return true; });
        auto chain = factory.build(std::move(o));
        if (!chain.ok()) return chain.error().code;
        StructuredRequest q;
        q.model = p.claudeModel.toStdString();
        q.system = "s";
        q.turns = {{"user", "hello", {}, {}}};
        q.content = SongContent::noSong();  // MG-4338
        q.maxTokens = 16;
        const auto r = chain.value()->send(q);
        if (out) *out = r;
        return r.ok ? std::string() : r.failure.code;
    }

    bool keyRingOnly() const { return fileReads == 0 && wire->keys == QStringList{ringKey}; }
};
}  // namespace

class TestCap0043KeyRingConnect : public QObject {
    Q_OBJECT
private slots:
    void theKeyComesOnlyFromTheRing() {
        Desk d;
        QCOMPARE(d.act(d.settings("ring-a")), std::string());
        QVERIFY(d.keyRingOnly());
        QCOMPARE(QString::fromStdString(keySourceName(connectKeyPlan("ring-a", true).source)), QString("key-ring"));
    }

    void noLabelKeepsTheOldRoute() {
        Desk d;
        QCOMPARE(d.act(d.settings({})), std::string());
        QCOMPARE(d.fileReads, 1);
        QCOMPARE(d.wire->keys, QStringList{d.fileKey});
    }

    void aMissingKeyOrABadLabelIsRefusedWithNoOtherKey() {
        Desk d;
        QCOMPARE(d.act(d.settings("ring-c")), std::string("connect.ring_key_missing"));
        QCOMPARE(d.act(d.settings(d.fileKey)), std::string("connect.ring_label_invalid"));  // a pasted key as label
        QCOMPARE(d.fileReads, 0);
        QVERIFY(d.wire->keys.isEmpty());
        const auto bad = connectCredentialSource(d.fileKey, d.vault, {});
        QVERIFY(!bad.ok() && !QString::fromStdString(bad.error().message).contains(d.fileKey));
        QVERIFY(!connectCredentialSource("ring-a", nullptr, {}).ok());
    }

    void anAnswerOfAnotherModelIsRefusedAndStopsTheWindow_data() {
        QTest::addColumn<QString>("served");
        QTest::addColumn<QString>("code");
        QTest::newRow("another model") << "claude-other-b" << kPinMismatchCode;
        QTest::newRow("a longer name of the pin") << kPin + "-20260101" << kPinMismatchCode;
        QTest::newRow("no model name") << "" << kPinNotReportedCode;
    }
    void anAnswerOfAnotherModelIsRefusedAndStopsTheWindow() {
        QFETCH(QString, served);
        QFETCH(QString, code);
        Desk d;
        const auto p = d.settings("ring-a");
        QCOMPARE(d.act(p), std::string());
        d.wire->served = served.toStdString();
        StructuredResponse r;
        QCOMPARE(QString::fromStdString(d.act(p, connectCredentialSource, &r)), code);
        QVERIFY(r.text.empty() && !r.failure.retryable);
        QVERIFY(!QString::fromStdString(r.failure.message).contains(d.ringKey));
        // Another action of the same window, with a chain of its own, sends nothing; nor when the provider is right again.
        d.wire->served = kPin.toStdString();
        QCOMPARE(QString::fromStdString(d.act(p)), code);
        QCOMPARE(d.wire->keys.size(), 2);
        d.factory.clearPinStops();  // the person connected again
        QCOMPARE(d.act(p), std::string());
        QCOMPARE(d.wire->keys.size(), 3);
    }

    void changingOrClearingThePinEndsTheStop() {
        Desk d;
        auto p = d.settings("ring-a");
        d.wire->served = "claude-other-b";
        QCOMPARE(d.act(p), std::string(kPinMismatchCode));
        p.claudeModel = p.claudePinnedModel = "claude-other-b";
        QCOMPARE(d.act(p), std::string());
        p.claudePinnedModel.clear();
        d.wire->served = "";
        QCOMPARE(d.act(p), std::string());  // no pin: the answer is kept as before
    }

    void plantedRoutesAreSeen() {
        {  // K1: the key file is read although a label is set
            Desk d;
            (void)d.act(d.settings("ring-a"), [](const QString& l, std::shared_ptr<CredentialKeyVault> v, const std::function<CredentialSource()>& old) {
                (void)old();
                return connectCredentialSource(l, v, old);
            });
            QVERIFY(!d.keyRingOnly());
        }
        {  // K4: a missing ring key falls back to the key file
            Desk d;
            const auto code = d.act(d.settings("ring-c"), [](const QString& l, std::shared_ptr<CredentialKeyVault> v, const std::function<CredentialSource()>& old) {
                auto r = connectCredentialSource(l, v, old);
                return r.ok() ? r : Result<CredentialSource>(old());
            });
            QVERIFY(code != "connect.ring_key_missing" && !d.wire->keys.isEmpty());
        }
    }
};

MG_QTEST_GUILESS_MAIN(cap_0043_key_ring_connect_check, TestCap0043KeyRingConnect)
#include "cap_0043_key_ring_connect_check.moc"
