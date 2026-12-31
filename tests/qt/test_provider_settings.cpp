// MG-172 provider settings: versioned per-user settings, validators, secure migration of legacy layouts,
// capability summary, conversion into the adapter configurations and the optional anthropic-workspace-id
// header. Every exchange is with a 127.0.0.1 mock server; keys are fake. No real network call, no real key.
#include "mg_test_main.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <map>

#include "../support/mock_http_server.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const char* kFakeKey = "test-key-not-real-0000-migr";

// In-memory credential store: the MG-169 contract without touching Windows Credential Manager.
class MemoryStore : public CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        auto v = validateApiKey(s);
        if (!v) return v.error();
        items[t] = v.value();
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory"; }
};

QByteArray fileBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
}  // namespace

class TestProviderSettings : public QObject {
    Q_OBJECT
private slots:
    void defaultsAreOffline();
    void roundTripAndInvalidValues();
    void modelIdValidation();
    void limitsValidation();
    void workspaceIdValidation();
    void migrationMapsLegacyKeys();
    void migrationMovesAndErasesSecrets();
    void migrationNeverOverwritesStoredKey();
    void migrationLosesNoKeyWhenTheStoredValueIsUnusable();
    void migrationLosesNoKeyWhenTheStoreFails();
    void aKeptKeyIsMaskedInTexts();
    void aKeptKeyIsNeverReadAsAModelOrAnAddress();
    void migrationLeavesFutureVersionUntouched();
    void migrationIsIdempotent();
    void capabilitiesPerProvider();
    void adapterConfigurations();
    void localConsentNamesThePlanAndIsAskedAgain();
    void workspaceHeaderOnlyWhenConfigured();
    void invalidWorkspaceRefusedBeforeConnection();
    void noHardcodedModelIdInProductSources();
    void localModelSettingsForLargeModels();
    void grammarOptionsAreOffAndLocalOnly();
};

void TestProviderSettings::defaultsAreOffline() {
    QTemporaryDir d;
    QSettings s(d.filePath("fresh.ini"), QSettings::IniFormat);
    const auto p = loadProviderSettings(s);
    QCOMPARE(p.provider, ProviderChoice::Offline);
    QVERIFY(p.claudeModel.isEmpty());
    QVERIFY(p.localModel.isEmpty());
    QVERIFY(p.workspaceId.isEmpty());
    QCOMPARE(p.limits.maxOutputTokens, 1024);
    QCOMPARE(p.limits.timeoutSeconds, 60);
    QCOMPARE(p.limits.maxRequestsPerSession, 0);
    QCOMPARE(providerChoiceName(p.provider), QString("offline"));
    // The default Claude configuration has no model: nothing could be sent even if everything else were set.
    const auto cfg = claudeConfigFrom(p, {}, {}, {});
    QVERIFY(cfg.model.isEmpty());
    QCOMPARE(cfg.network.mode, NetworkMode::Offline);
}

void TestProviderSettings::roundTripAndInvalidValues() {
    QTemporaryDir d;
    const QString path = d.filePath("p.ini");
    ProviderSettings p;
    p.provider = ProviderChoice::Claude;
    p.claudeModel = "my-model_1.2";
    p.claudeEndpoint = "https://api.anthropic.com";
    p.workspaceId = "wrkspc_01JwQvzr7rXLA5AGx3HKfFUJ";
    p.localModel = "local-model";
    p.localEndpoint = "http://127.0.0.1:1234/v1";
    p.limits = {2048, 90, 25};
    p.claudePinnedModel = "pinned-model_7";  // fix 2026-12-03: pin beside the newest-Opus default
    p.keyRingLabel = "ring-a";  // MG-1329
    {
        QSettings s(path, QSettings::IniFormat);
        saveProviderSettings(s, p);
    }
    {
        QSettings s(path, QSettings::IniFormat);
        const auto q = loadProviderSettings(s);
        QCOMPARE(q.provider, ProviderChoice::Claude);
        QCOMPARE(q.claudeModel, p.claudeModel);
        QCOMPARE(q.claudeEndpoint, p.claudeEndpoint);
        QCOMPARE(q.workspaceId, p.workspaceId);
        QCOMPARE(q.localModel, p.localModel);
        QCOMPARE(q.localEndpoint, p.localEndpoint);
        QCOMPARE(q.limits.maxOutputTokens, 2048);
        QCOMPARE(q.limits.timeoutSeconds, 90);
        QCOMPARE(q.limits.maxRequestsPerSession, 25);
        QCOMPARE(q.claudePinnedModel, QString("pinned-model_7"));
        QCOMPARE(q.keyRingLabel, QString("ring-a"));
        // MG-1329: a text that is no label is not written, and a stored one is not turned into "no label".
        s.setValue("providers/claude/keyRingLabel", "not a label");
        auto bad = loadProviderSettings(s);
        QCOMPARE(bad.keyRingLabel, QString("not a label"));
        saveProviderSettings(s, bad);
        QCOMPARE(s.value("providers/claude/keyRingLabel").toString(), QString("not a label"));
        saveProviderSettings(s, p);
        QCOMPARE(s.value("providers/claude/pinnedModel").toString(), QString("pinned-model_7"));
        QCOMPARE(s.value("providers/version").toInt(), kProviderSettingsVersion);
    }
    {  // wrong types and unknown values load as defaults
        QSettings s(path, QSettings::IniFormat);
        s.setValue("providers/kind", "quantum");
        s.setValue("providers/limits/maxOutputTokens", "lots");
        s.setValue("providers/limits/timeoutSeconds", 100000);
        s.setValue("providers/claude/model", "bad model id");
        s.setValue("providers/claude/workspaceId", "workspace-1");
        s.setValue("providers/claude/pinnedModel", "bad pinned id");
        s.sync();
        const auto q = loadProviderSettings(s);
        QCOMPARE(q.provider, ProviderChoice::Offline);
        QCOMPARE(q.limits.maxOutputTokens, 1024);
        QCOMPARE(q.limits.timeoutSeconds, 60);
        QVERIFY(q.claudeModel.isEmpty());
        QVERIFY(q.workspaceId.isEmpty());
        QVERIFY(q.claudePinnedModel.isEmpty());  // an invalid pin loads as "no pin" (the newest-Opus default)
    }
    {  // settings written before the pin existed load with no pin
        QSettings s(path, QSettings::IniFormat);
        s.remove("providers/claude/pinnedModel");
        s.remove("providers/claude/keyRingLabel");
        QVERIFY(loadProviderSettings(s).keyRingLabel.isEmpty());  // MG-1329: the old key route
        QVERIFY(loadProviderSettings(s).claudePinnedModel.isEmpty());
    }
}

void TestProviderSettings::modelIdValidation() {
    QVERIFY(validateModelId("my-model_1.2:latest").ok());
    QVERIFY(validateModelId("org/model@v2").ok());
    QCOMPARE(validateModelId("  padded  ").value(), QString("padded"));
    QCOMPARE(validateModelId("").error().code, std::string("model.empty"));
    QCOMPARE(validateModelId("has space").error().code, std::string("model.bad_chars"));
    QCOMPARE(validateModelId("http://x").error().code, std::string("model.bad_chars"));
    QCOMPARE(validateModelId("-leading").error().code, std::string("model.bad_chars"));
    QCOMPARE(validateModelId("a\nb").error().code, std::string("model.bad_chars"));
    QCOMPARE(validateModelId(QString(129, 'a')).error().code, std::string("model.too_long"));
    QVERIFY(validateModelId(QString(128, 'a')).ok());
}

void TestProviderSettings::limitsValidation() {
    QVERIFY(validateLimits({1, 1, 0}).ok());
    QVERIFY(validateLimits({64000, 600, 10000}).ok());
    QCOMPARE(validateLimits({0, 60, 0}).error().code, std::string("limits.tokens"));
    QCOMPARE(validateLimits({64001, 60, 0}).error().code, std::string("limits.tokens"));
    QCOMPARE(validateLimits({1024, 0, 0}).error().code, std::string("limits.timeout"));
    QCOMPARE(validateLimits({1024, 601, 0}).error().code, std::string("limits.timeout"));
    QCOMPARE(validateLimits({1024, 60, -1}).error().code, std::string("limits.requests"));
    QCOMPARE(validateLimits({1024, 60, 10001}).error().code, std::string("limits.requests"));
}

void TestProviderSettings::workspaceIdValidation() {
    QCOMPARE(validateWorkspaceId("wrkspc_01JwQvzr7rXLA5AGx3HKfFUJ").value(), QString("wrkspc_01JwQvzr7rXLA5AGx3HKfFUJ"));
    QCOMPARE(validateWorkspaceId(" wrkspc_abc ").value(), QString("wrkspc_abc"));
    for (const QString& bad : {QString("workspace-1"), QString("wrkspc_"), QString("wrkspc_a b"), QString("wrkspc_x\r\nx"),
                              QString("WRKSPC_abc"), QString("wrkspc_a-b"), "wrkspc_" + QString(65, 'a'), QString()})
        QVERIFY2(!validateWorkspaceId(bad).ok(), qPrintable(bad));
    QVERIFY(validateWorkspaceId("wrkspc_" + QString(64, 'a')).ok());
}

void TestProviderSettings::migrationMapsLegacyKeys() {
    QTemporaryDir d;
    const QString path = d.filePath("legacy.ini");
    {
        QSettings s(path, QSettings::IniFormat);
        s.setValue("llm/endpoint", "http://127.0.0.1:1234/v1");
        s.setValue("llm/model", "local-model");
        s.setValue("claude/model", "user-chosen-model");
    }
    QSettings s(path, QSettings::IniFormat);
    MemoryStore store;
    const auto rep = migrateProviderSettings(s, &store, "target");
    QCOMPARE(rep.fromVersion, 0);
    QVERIFY(rep.changed);
    QVERIFY(!rep.unsupported);
    const auto p = loadProviderSettings(s);
    QCOMPARE(p.localEndpoint, QString("http://127.0.0.1:1234/v1"));
    QCOMPARE(p.localModel, QString("local-model"));
    QCOMPARE(p.claudeModel, QString("user-chosen-model"));
    QCOMPARE(p.provider, ProviderChoice::Offline);  // migration never enables a provider
    QCOMPARE(s.value("providers/version").toInt(), 1);
    QVERIFY(!s.contains("llm/endpoint"));
    QVERIFY(!s.contains("llm/model"));
    QVERIFY(!s.contains("claude/model"));
}

void TestProviderSettings::migrationMovesAndErasesSecrets() {
    QTemporaryDir d;
    const QString path = d.filePath("secret.ini");
    {
        QSettings s(path, QSettings::IniFormat);
        s.setValue("claude/apiKey", kFakeKey);                       // valid: moved, then erased
        s.setValue("llm/token", "short");                            // key-named but invalid: erased, not moved
        s.setValue("providers/claude/note", "sk-ant-abcdefgh12345");  // key-like value: erased
        s.setValue("llm/model", "local-model");
    }
    QVERIFY(fileBytes(path).contains(kFakeKey));
    MemoryStore store;
    {
        QSettings s(path, QSettings::IniFormat);
        const auto rep = migrateProviderSettings(s, &store, "target");
        QCOMPARE(rep.secretsMoved, 1);
        QCOMPARE(rep.secretsErased, 3);
        for (const auto& a : rep.actions) {
            QVERIFY2(!a.contains(kFakeKey), qPrintable(a));
            QVERIFY2(!a.contains("sk-ant-abcdefgh"), qPrintable(a));
        }
    }
    QCOMPARE(store.read("target").value_or(QString()), QString(kFakeKey));
    const QByteArray raw = fileBytes(path);  // independent oracle: raw bytes on disk
    QVERIFY(!raw.contains(kFakeKey));
    QVERIFY(!raw.contains("sk-ant-abcdefgh"));
    QVERIFY(!raw.contains("short"));
    QSettings s(path, QSettings::IniFormat);
    QCOMPARE(loadProviderSettings(s).localModel, QString("local-model"));
}

void TestProviderSettings::migrationNeverOverwritesStoredKey() {
    QTemporaryDir d;
    const QString path = d.filePath("both.ini");
    {
        QSettings s(path, QSettings::IniFormat);
        s.setValue("claude/apiKey", kFakeKey);
    }
    MemoryStore store;
    QVERIFY(store.write("target", "test-key-already-stored-0001").ok());
    QSettings s(path, QSettings::IniFormat);
    const auto rep = migrateProviderSettings(s, &store, "target");
    QCOMPARE(rep.secretsMoved, 0);
    QCOMPARE(rep.secretsErased, 1);
    QCOMPARE(store.read("target").value_or(QString()), QString("test-key-already-stored-0001"));
    s.sync();
    QVERIFY(!fileBytes(path).contains(kFakeKey));
    // Without any store the secret is still erased.
    QSettings s2(d.filePath("nostore.ini"), QSettings::IniFormat);
    s2.setValue("llm/apiKey", kFakeKey);
    const auto rep2 = migrateProviderSettings(s2, nullptr, "target");
    QCOMPARE(rep2.secretsErased, 1);
    s2.sync();
    QVERIFY(!fileBytes(d.filePath("nostore.ini")).contains(kFakeKey));
}

// MG-4962: a stored value that isn't a usable key is no reason to erase the usable one in the file, and it isn't overwritten.
void TestProviderSettings::migrationLosesNoKeyWhenTheStoredValueIsUnusable() {
    class CountingStore : public MemoryStore {
    public:
        int writes = 0;
        Result<bool> write(const QString& t, const QString& s) override {
            ++writes;
            return MemoryStore::write(t, s);
        }
    };
    const QString unusable = "not a key", saved = "test-key-saved-later-0001";
    QVERIFY(!validateClaudeApiKey(unusable).ok());
    QVERIFY(validateClaudeApiKey(saved).ok());
    for (const bool personSaves : {true, false}) {  // else the person removes the stored value
        QTemporaryDir d;
        const QString path = d.filePath("old.ini");
        {
            QSettings s(path, QSettings::IniFormat);
            s.setValue("claude/apiKey", kFakeKey);
            s.setValue("llm/token", "short");  // not usable: erased as before
        }
        CountingStore store;
        store.items["target"] = unusable;
        for (int start = 0; start < 2; ++start) {  // it stays at every start until the person does something
            QSettings s(path, QSettings::IniFormat);
            const auto rep = migrateProviderSettings(s, &store, "target");
            QCOMPARE(rep.secretsKept, 1);
            QCOMPARE(rep.secretsMoved, 0);
            QCOMPARE(rep.secretsErased, start == 0 ? 1 : 0);
            QCOMPARE(rep.actions.filter("left the secret in claude/apiKey").size(), 1);
            const QString said = rep.actions.join('\n');
            QVERIFY2(!said.contains(kFakeKey) && !said.contains(unusable), qPrintable(said));
        }
        QCOMPARE(store.writes, 0);
        QCOMPARE(store.items["target"], unusable);
        QVERIFY(fileBytes(path).contains(kFakeKey));
        QVERIFY(!fileBytes(path).contains("short"));
        if (personSaves) store.items["target"] = saved;
        else store.items.erase("target");
        {
            QSettings s(path, QSettings::IniFormat);
            const auto rep = migrateProviderSettings(s, &store, "target");
            QCOMPARE(rep.secretsKept, 0);
            QCOMPARE(rep.secretsMoved, personSaves ? 0 : 1);
            QCOMPARE(rep.secretsErased, 1);
        }
        QCOMPARE(store.items["target"], personSaves ? saved : QString(kFakeKey));
        QVERIFY(!fileBytes(path).contains(kFakeKey));
    }
}

// MG-4962: whatever the store can't do, neither its key nor the one in the file is lost, and a later start finishes the move.
void TestProviderSettings::migrationLosesNoKeyWhenTheStoreFails() {
    enum Fault { None, CannotSay, Damaged, RefusesWrite };
    class FaultyStore : public MemoryStore {
    public:
        Fault fault = None;
        int writes = 0;
        std::optional<QString> read(const QString& t) const override {
            return fault == CannotSay || fault == Damaged ? std::nullopt : MemoryStore::read(t);
        }
        Result<bool> holds(const QString& t) const override {
            if (fault == CannotSay) return Result<bool>::fail("cred.read_failed", "the store could not be asked (test)");
            return items.count(t) > 0;
        }
        Result<bool> write(const QString& t, const QString& s) override {
            ++writes;
            if (fault == RefusesWrite) return Result<bool>::fail("cred.write_failed", "refused " + s.toStdString());
            return MemoryStore::write(t, s);
        }
    };
    const QString earlier = "test-key-already-stored-0001";
    int n = 0;
    for (const Fault fault : {CannotSay, Damaged, RefusesWrite}) {
        for (const bool stored : {false, true}) {
            if ((fault == Damaged) != stored && fault != CannotSay) continue;  // damaged: something is there; refused write: nothing is
            QTemporaryDir d;
            const QString path = d.filePath(QString("old%1.ini").arg(++n));
            {
                QSettings s(path, QSettings::IniFormat);
                s.setValue("claude/apiKey", kFakeKey);
                s.setValue("llm/token", "short");  // not usable: erased as before
            }
            FaultyStore store;
            if (stored) store.items["target"] = earlier;
            store.fault = fault;
            {
                QSettings s(path, QSettings::IniFormat);
                const auto rep = migrateProviderSettings(s, &store, "target");
                QCOMPARE(rep.secretsKept, 1);
                QCOMPARE(rep.secretsMoved, 0);
                QCOMPARE(rep.secretsErased, 1);
                QCOMPARE(rep.actions.filter("left the secret in claude/apiKey").size(), 1);
                QVERIFY2(!rep.actions.join(' ').contains(kFakeKey), qPrintable(rep.actions.join('\n')));
            }
            QCOMPARE(store.writes, fault == RefusesWrite ? 1 : 0);
            QCOMPARE(store.items.count("target"), std::size_t(stored ? 1 : 0));
            if (stored) QCOMPARE(store.items["target"], earlier);
            QVERIFY(fileBytes(path).contains(kFakeKey));
            QVERIFY(!fileBytes(path).contains("short"));
            // The next start, with a store that works: the file is clean, and the store holds the earlier key or this one.
            store.fault = None;
            {
                QSettings s(path, QSettings::IniFormat);
                const auto rep = migrateProviderSettings(s, &store, "target");
                QCOMPARE(rep.secretsKept, 0);
                QCOMPARE(rep.secretsMoved, stored ? 0 : 1);
                QCOMPARE(rep.secretsErased, 1);
            }
            QCOMPARE(store.items["target"], stored ? earlier : QString(kFakeKey));
            QVERIFY(!fileBytes(path).contains(kFakeKey));
        }
    }
    QCOMPARE(n, 4);
    // Two keys stay for two reasons: the store refuses the first one, and can't be asked for the second. The refusal still counts.
    class RefusingThenSilentStore : public MemoryStore {
    public:
        bool refused = false;
        Result<bool> holds(const QString&) const override {
            return refused ? Result<bool>::fail("cred.read_failed", "the store could not be asked (test)") : Result<bool>(false);
        }
        Result<bool> write(const QString&, const QString&) override {
            refused = true;
            return Result<bool>::fail("cred.write_failed", "refused (test)");
        }
    };
    QTemporaryDir d;
    QSettings s(d.filePath("two.ini"), QSettings::IniFormat);
    s.setValue("claude/apiKey", kFakeKey);
    s.setValue("llm/apiKey", earlier);
    RefusingThenSilentStore store;
    const auto rep = migrateProviderSettings(s, &store, "target");
    QCOMPARE(rep.secretsKept, 2);
    QVERIFY(store.refused && rep.storeRefused);
    for (const QString& name : {QString("claude/apiKey"), QString("llm/apiKey")}) {  // the notice ends with the last key, not before
        QVERIFY(keptKeyInFile(s, rep));
        s.setValue(name, "something-else");
    }
    QVERIFY(!keptKeyInFile(s, rep));
}

// MG-4962: the old key stays under one of the three names that an old file's model ids and address are taken over from, or under
// their names of today. It stays where it is, and nothing reads it as a model id or an address.
// MG-4962 (FR-004): the program knows a key that stays in the file as a secret, so no later message shows it. The keys have no
// prefix by which a text would be masked anyway.
void TestProviderSettings::aKeptKeyIsMaskedInTexts() {
    class SilentStore : public MemoryStore {
    public:
        bool silent = false;
        std::optional<QString> read(const QString& t) const override { return silent ? std::nullopt : MemoryStore::read(t); }
        Result<bool> holds(const QString& t) const override {
            if (silent) return Result<bool>::fail("cred.read_failed", "the store could not be asked (test)");
            return items.count(t) > 0;
        }
    };
    for (const bool silent : {true, false}) {  // the store can't say, or holds a value that is no usable key
        const QString key = silent ? "test-key-kept-silent-store-0001" : "test-key-kept-unusable-value-0002";
        const QString text = "the provider answered: " + key + " is unknown";
        QCOMPARE(redactSecrets(text), text);
        QTemporaryDir d;
        QSettings s(d.filePath("old.ini"), QSettings::IniFormat);
        s.setValue("claude/apiKey", key);
        SilentStore store;
        store.silent = silent;
        if (!silent) store.items["target"] = "not a key";
        QCOMPARE(migrateProviderSettings(s, &store, "target").secretsKept, 1);
        QCOMPARE(s.value("claude/apiKey").toString(), key);
        QVERIFY(!redactSecrets(text).contains(key));
    }
}

void TestProviderSettings::aKeptKeyIsNeverReadAsAModelOrAnAddress() {
    class SilentStore : public MemoryStore {
    public:
        bool silent = true;
        std::optional<QString> read(const QString& t) const override { return silent ? std::nullopt : MemoryStore::read(t); }
        Result<bool> holds(const QString& t) const override {
            if (silent) return Result<bool>::fail("cred.read_failed", "the store could not be asked (test)");
            return items.count(t) > 0;
        }
    };
    const QString key = "sk-ant-api03-FAKE-made-up-old-key-0000000000000";
    const QStringList old{"claude/model", "llm/model", "llm/endpoint"};
    const QStringList today{"providers/claude/model", "providers/local/model", "providers/local/endpoint", "providers/claude/pinnedModel", "providers/claude/endpoint"};
    for (const QString& name : old + today) {
        QTemporaryDir d;
        const QString path = d.filePath("old.ini");
        {
            QSettings s(path, QSettings::IniFormat);
            if (old.contains(name))
                for (const QString& other : old) s.setValue(other, "ordinary-" + other.section('/', 0, 0));
            else saveProviderSettings(s, ProviderSettings{});
            s.setValue(name, key);
        }
        SilentStore store;
        {
            QSettings s(path, QSettings::IniFormat);
            const auto rep = migrateProviderSettings(s, &store, "target");
            QCOMPARE(rep.secretsKept, 1);
            QVERIFY2(!rep.actions.join(' ').contains(key), qPrintable(rep.actions.join('\n')));
            QCOMPARE(s.value(name).toString(), key);
            for (const QString& other : s.allKeys()) QVERIFY2(other == name || !s.value(other).toString().contains(key), qPrintable(name + " -> " + other));
            const ProviderSettings p = loadProviderSettings(s);
            for (const QString& shown : {p.claudeModel, p.claudePinnedModel, p.claudeEndpoint, p.localModel, p.localEndpoint})
                QVERIFY2(!shown.contains(key), qPrintable(name));
            if (old.contains(name)) {  // the two others are taken over as before
                QCOMPARE(p.claudeModel, name == old[0] ? QString() : QString("ordinary-claude"));
                QCOMPARE(p.localModel, name == old[1] ? QString() : QString("ordinary-llm"));
                QCOMPARE(p.localEndpoint, name == old[2] ? QString() : QString("ordinary-llm"));
            }
            saveProviderSettings(s, p);  // the window saves its settings, for example at a new limit: the key is still there
            QCOMPARE(s.value(name).toString(), key);
        }
        store.silent = false;  // the next start
        QSettings s(path, QSettings::IniFormat);
        QCOMPARE(migrateProviderSettings(s, &store, "target").secretsMoved, 1);
        QCOMPARE(store.items["target"], key);
        s.sync();
        QVERIFY2(!fileBytes(path).contains(key.toUtf8()), qPrintable(name));
    }
}

void TestProviderSettings::migrationLeavesFutureVersionUntouched() {
    QTemporaryDir d;
    const QString path = d.filePath("future.ini");
    {
        QSettings s(path, QSettings::IniFormat);
        s.setValue("providers/version", 2);
        s.setValue("providers/kind", "claude");
        s.setValue("providers/claude/model", "future-model");
    }
    const QByteArray before = fileBytes(path);
    QSettings s(path, QSettings::IniFormat);
    MemoryStore store;
    const auto rep = migrateProviderSettings(s, &store, "target");
    QVERIFY(rep.unsupported);
    QVERIFY(!rep.changed);
    QCOMPARE(rep.fromVersion, 2);
    QVERIFY(rep.actions.join(' ').contains("2"));
    s.sync();
    QCOMPARE(fileBytes(path), before);
    QCOMPARE(loadProviderSettings(s).provider, ProviderChoice::Offline);  // unsupported version stays offline
}

void TestProviderSettings::migrationIsIdempotent() {
    QTemporaryDir d;
    const QString path = d.filePath("twice.ini");
    {
        QSettings s(path, QSettings::IniFormat);
        s.setValue("llm/model", "m1");
        s.setValue("claude/apiKey", kFakeKey);
    }
    MemoryStore store;
    {
        QSettings s(path, QSettings::IniFormat);
        QVERIFY(migrateProviderSettings(s, &store, "target").changed);
    }
    const QByteArray after1 = fileBytes(path);
    QSettings s(path, QSettings::IniFormat);
    const auto rep = migrateProviderSettings(s, &store, "target");
    QVERIFY(!rep.changed);
    QCOMPARE(rep.fromVersion, 1);
    s.sync();
    QCOMPARE(fileBytes(path), after1);
    // Schema keys whose names merely contain "token" (maxOutputTokens) are not treated as secrets.
    {
        QSettings v1(d.filePath("v1.ini"), QSettings::IniFormat);
        ProviderSettings p;
        p.limits.maxOutputTokens = 2000;
        saveProviderSettings(v1, p);
        QVERIFY(!migrateProviderSettings(v1, &store, "target").changed);
        QCOMPARE(loadProviderSettings(v1).limits.maxOutputTokens, 2000);
    }
    // A fresh, empty file is not rewritten either.
    QSettings e(d.filePath("empty.ini"), QSettings::IniFormat);
    const auto r2 = migrateProviderSettings(e, &store, "target");
    QVERIFY(!r2.changed);
    QCOMPARE(r2.fromVersion, -1);
}

void TestProviderSettings::capabilitiesPerProvider() {
    ProviderSettings p;
    auto c = capabilitiesFor(p);
    QCOMPARE(c.kind, ProviderKind::Offline);
    QVERIFY(!c.remote);
    p.provider = ProviderChoice::Claude;
    p.limits.maxOutputTokens = 3000;
    c = capabilitiesFor(p);
    QCOMPARE(c.kind, ProviderKind::Claude);
    QVERIFY(c.remote && c.toolUse && c.structuredOutput && c.requiresCredential && c.requiresConsent);
    QCOMPARE(c.maxOutputTokens, 3000);
    const QString text = describeCapabilities(c);
    for (const char* w : {"remote", "tool use", "structured output", "API key", "consent"}) QVERIFY2(text.contains(w), qPrintable(text));
    QVERIFY2(text.contains("declared"), qPrintable(text));  // fix 2026-12-03: declared by the adapter, not probed
    p.provider = ProviderChoice::LocalCompatible;
    p.localEndpoint = "http://127.0.0.1:1234/v1";
    c = capabilitiesFor(p);
    QCOMPARE(c.kind, ProviderKind::LocalCompatible);
    QVERIFY(!c.remote);
    QVERIFY(!c.requiresConsent);
    p.localEndpoint = "https://llm.example.org/v1";
    QVERIFY(capabilitiesFor(p).requiresConsent);
}

void TestProviderSettings::adapterConfigurations() {
    ProviderSettings p;
    p.provider = ProviderChoice::Claude;
    p.claudeModel = "user-model";
    p.workspaceId = "wrkspc_abc";
    p.limits = {500, 30, 7};
    NetworkSettings net;
    net.mode = NetworkMode::ApprovedRemote;
    auto cfg = claudeConfigFrom(p, net, [] { return std::optional<QString>("x"); }, [] { return true; });
    QCOMPARE(cfg.baseUrl, QString(kAnthropicApiBase));  // empty endpoint -> official origin
    QCOMPARE(cfg.model, QString("user-model"));
    QCOMPARE(cfg.maxTokens, 500);
    QCOMPARE(cfg.timeoutMs, 30000);
    QCOMPARE(cfg.workspaceId, QString("wrkspc_abc"));
    QCOMPARE(cfg.network.mode, NetworkMode::ApprovedRemote);
    QVERIFY(cfg.credential && cfg.consent && cfg.consent());
    p.claudeEndpoint = "https://proxy.example.org";
    QCOMPARE(claudeConfigFrom(p, net, {}, {}).baseUrl, QString("https://proxy.example.org"));
    p.localModel = "lm";
    p.localEndpoint = "http://127.0.0.1:1234/v1";
    const auto l = localConfigFrom(p, net, {});
    QCOMPARE(l.baseUrl, p.localEndpoint);
    QCOMPARE(l.model, QString("lm"));
    QCOMPARE(l.maxTokens, 500);
    QCOMPARE(l.timeoutMs, 30000);
    const auto cr = consentRequestFor(p);
    QCOMPARE(cr.model, QString("user-model"));
    QCOMPARE(cr.maxOutputTokensPerRequest, 500);
    QCOMPARE(cr.maxRequestsPerSession, 7);
    QVERIFY(cr.destination.contains("proxy.example.org"));
    QVERIFY(cr.providerName.startsWith("claude@"));
    QVERIFY(!cr.dataCategories.isEmpty());
}

// MG-1196: the consent text of a server on this computer names the whole plan that `studio critique s5a` sends. A grant
// given under the earlier text is not used for it: the window asks again. Claude and approved remote servers have their own text.
void TestProviderSettings::localConsentNamesThePlanAndIsAskedAgain() {
    ProviderSettings p;
    p.provider = ProviderChoice::LocalCompatible;
    p.localEndpoint = "http://127.0.0.1:1234/v1";
    p.localModel = "lm";
    const auto local = consentRequestFor(p);
    const QString text = describeConsentRequest(local);
    for (const char* part : {"studio critique s5a", "whole MGL plan", "comments", "track names", "48000"}) QVERIFY2(text.contains(part), part);

    QTemporaryDir d;
    const QString settings = d.filePath("s.ini");
    ConsentRequest earlier = local;
    earlier.textVersion = 2;  // the text before MG-2528
    ConsentStore(settings).grant(earlier, ConsentScope::Persistent);
    QCOMPARE(ConsentStore(settings).grantFor(earlier), ConsentScope::Persistent);
    QCOMPARE(ConsentStore(settings).grantFor(local), ConsentScope::None);
    ConsentStore(settings).grant(local, ConsentScope::Persistent);
    QCOMPARE(ConsentStore(settings).grantFor(local), ConsentScope::Persistent);
    ConsentStore(settings).revoke(local);
    QCOMPARE(ConsentStore(settings).grantFor(local), ConsentScope::None);

    p.localEndpoint = "https://llm.example.org/v1";
    QCOMPARE(consentRequestFor(p).dataCategories, defaultDataCategories());
    p.provider = ProviderChoice::Claude;
    p.claudeModel = "user-model";
    QCOMPARE(consentRequestFor(p).dataCategories, defaultDataCategories());
    QCOMPARE(consentRequestFor(p).textVersion, mg::ws::kConsentTextVersion);
}

void TestProviderSettings::workspaceHeaderOnlyWhenConfigured() {
    MockHttpServer srv;
    srv.body = R"({"id":"m","type":"message","role":"assistant","model":"m","content":[{"type":"text","text":"ok"}],"stop_reason":"end_turn","usage":{"input_tokens":1,"output_tokens":1}})";
    ProviderSettings p;
    p.provider = ProviderChoice::Claude;
    p.claudeModel = "test-model";
    p.claudeEndpoint = QString("http://127.0.0.1:%1").arg(srv.port());
    NetworkSettings net;
    net.mode = NetworkMode::LocalOnly;
    auto key = [] { return std::optional<QString>("test-key-not-real-0000"); };
    StructuredRequest req;
    req.turns = {{"user", "hi"}};
    req.maxTokens = 10;
    {
        ClaudeMessagesProvider prov(claudeConfigFrom(p, net, key, [] { return true; }));
        QVERIFY(prov.send(req).ok);
        QVERIFY(srv.lastHeader("anthropic-workspace-id").isEmpty());
        QVERIFY(!srv.lastRequest.toLower().contains("anthropic-workspace-id"));
    }
    p.workspaceId = "wrkspc_01JwQvzr7rXLA5AGx3HKfFUJ";
    {
        ClaudeMessagesProvider prov(claudeConfigFrom(p, net, key, [] { return true; }));
        QVERIFY(prov.send(req).ok);
        QCOMPARE(srv.lastHeader("anthropic-workspace-id"), QByteArray("wrkspc_01JwQvzr7rXLA5AGx3HKfFUJ"));
    }
    QCOMPARE(srv.connections, 2);
}

void TestProviderSettings::invalidWorkspaceRefusedBeforeConnection() {
    MockHttpServer srv;
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(srv.port());
    c.model = "test-model";
    c.network.mode = NetworkMode::LocalOnly;
    c.credential = [] { return std::optional<QString>("test-key-not-real-0000"); };
    c.consent = [] { return true; };
    c.workspaceId = "wrkspc_bad\r\ninjected: 1";
    ClaudeMessagesProvider prov(c);
    StructuredRequest req;
    req.turns = {{"user", "hi"}};
    req.maxTokens = 10;
    const auto r = prov.send(req);
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::InvalidRequest);
    QCOMPARE(r.failure.code, std::string("claude.workspace_invalid"));
    QTest::qWait(50);
    QCOMPARE(srv.connections, 0);
}

void TestProviderSettings::noHardcodedModelIdInProductSources() {
    const QString root = QDir::cleanPath(QString(MG_FIXTURE_DIR) + "/../..");
    const QRegularExpression modelId(QStringLiteral(R"(claude-(opus|sonnet|haiku|fable|mythos|instant)-?\d)"),
                                     QRegularExpression::CaseInsensitiveOption);
    int scanned = 0;
    QStringList hits;
    for (const char* sub : {"src", "include"}) {
        QDirIterator it(root + "/" + sub, {"*.cpp", "*.h", "*.hpp", "*.json"}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString f = it.next();
            ++scanned;
            if (modelId.match(QString::fromUtf8(fileBytes(f))).hasMatch()) hits << f;
        }
    }
    QVERIFY(scanned > 50);
    QVERIFY2(hits.isEmpty(), qPrintable(hits.join(", ")));
}

// MG-172 x MG-178 integration: the large-local-model settings persist, survive migration (contextTokens is a
// schema key, not a secret), reach the adapter configuration and refuse oversized requests before sending.
void TestProviderSettings::localModelSettingsForLargeModels() {
    QTemporaryDir d;
    const QString path = d.filePath("local.ini");
    ProviderSettings p;
    p.provider = ProviderChoice::LocalCompatible;
    p.localModel = "local-model";
    p.localEndpoint = "http://127.0.0.1:1234/v1";
    p.limits = {1000, 60, 0};
    p.local = {32768, 600, false, true};
    QVERIFY(validateLocalModelSettings(p.local, 1000).ok());
    QCOMPARE(validateLocalModelSettings({500, 0, true, true}, 1000).error().code, std::string("local.context"));
    QCOMPARE(validateLocalModelSettings({0, 901, true, true}, 1000).error().code, std::string("local.timeout"));
    QCOMPARE(kMaxLocalTimeoutSeconds * 1000, kMaxCompatibleTimeoutMs);
    {
        QSettings s(path, QSettings::IniFormat);
        saveProviderSettings(s, p);
        const auto rep = migrateProviderSettings(s, nullptr, "unused");
        QCOMPARE(rep.secretsErased, 0);  // providers/local/contextTokens is never mistaken for a secret
    }
    {
        QSettings s(path, QSettings::IniFormat);
        const auto q = loadProviderSettings(s);
        QCOMPARE(q.local.contextTokens, 32768);
        QCOMPARE(q.local.timeoutSeconds, 600);
        QVERIFY(!q.local.supportsTools);
        QVERIFY(q.local.supportsStructuredOutput);
        QVERIFY(!capabilitiesFor(q).toolUse);
        QVERIFY(capabilitiesFor(q).structuredOutput);
        NetworkSettings net;
        net.mode = NetworkMode::LocalOnly;
        int tokenReads = 0;
        const auto c = localConfigFrom(q, net, {}, [&tokenReads] { ++tokenReads; return std::optional<QString>(); });
        QCOMPARE(c.timeoutMs, 600000);  // local override beyond the general 600 s limit
        QCOMPARE(c.contextTokens, 32768);
        QVERIFY(!c.supportsTools);
        QVERIFY(c.supportsStructuredOutput);
        QVERIFY(c.apiToken);
        QCOMPARE(tokenReads, 0);  // read on demand only
    }
    {  // MG-4430: a damaged value alone goes back to its default, stored or given
        QSettings s(path, QSettings::IniFormat);
        s.setValue("providers/local/contextTokens", "many");
        auto q = loadProviderSettings(s);
        QCOMPARE(q.local.contextTokens, 0);
        QCOMPARE(q.local.timeoutSeconds, 600);
        QVERIFY(!q.local.supportsTools);
        q.local.contextTokens = 32768;
        q.local.timeoutSeconds = kMaxLocalTimeoutSeconds + 1;
        saveProviderSettings(s, q);
        QCOMPARE(s.value("providers/local/timeoutSeconds").toInt(), 0);
        QCOMPARE(s.value("providers/local/contextTokens").toInt(), 32768);
        QCOMPARE(s.value("providers/local/supportsTools").toString(), QString("false"));
    }
    // The configured context length refuses an oversized request before any connection.
    MockHttpServer srv;
    p.localEndpoint = srv.url("/v1");
    p.local = {1200, 0, true, true};
    NetworkSettings net;
    net.mode = NetworkMode::LocalOnly;
    OpenAiCompatibleProvider prov(localConfigFrom(p, net, {}));
    StructuredRequest req;
    req.turns = {{"user", std::string(4000, 'a')}};
    req.maxTokens = 1000;
    const auto r = prov.send(req);
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::ContextExhausted);
    QTest::qWait(50);
    QCOMPARE(srv.connections, 0);
    // MG-4430: an output limit that does not fit is stored with the connection as it is, and its requests are not sent.
    p.limits.maxOutputTokens = 9000;
    p.local = {8192, 600, false, true};
    QSettings s(path, QSettings::IniFormat);
    saveProviderSettings(s, p);
    const auto q = loadProviderSettings(s);
    QCOMPARE(q.local.contextTokens, 8192);
    QCOMPARE(q.local.timeoutSeconds, 600);
    QVERIFY(!q.local.supportsTools);
    OpenAiCompatibleProvider misfit(localConfigFrom(q, net, {}));
    req.turns = {{"user", "hello"}};
    req.maxTokens = q.limits.maxOutputTokens;
    const auto refused = misfit.send(req);
    QVERIFY(!refused.ok);
    QCOMPARE(refused.failure.kind, FailureKind::ContextExhausted);
    QVERIFY2(refused.failure.message.find("9000") != std::string::npos && refused.failure.message.find("8192") != std::string::npos,
             refused.failure.message.c_str());
    QTest::qWait(50);
    QCOMPARE(srv.connections, 0);
}

// MG-1254: both off by default; stored only while on; only the local server gets the capability.
void TestProviderSettings::grammarOptionsAreOffAndLocalOnly() {
    QTemporaryDir d;
    QSettings s(d.filePath("grammar.ini"), QSettings::IniFormat);
    ProviderSettings p;
    p.provider = ProviderChoice::LocalCompatible;
    p.localEndpoint = "http://127.0.0.1:8080/v1";
    p.localModel = "test-model";
    saveProviderSettings(s, p);
    QVERIFY(!s.contains("providers/local/supportsGrammar") && !s.contains("providers/local/constrainPlans"));
    QVERIFY(!capabilitiesFor(p).grammarConstrained);
    QVERIFY(!localConfigFrom(p, {}, {}).supportsGrammar);
    p.local.supportsGrammar = true;
    p.local.constrainPlans = true;
    saveProviderSettings(s, p);
    const auto q = loadProviderSettings(s);
    QVERIFY(q.local.supportsGrammar && q.local.constrainPlans);
    QVERIFY(capabilitiesFor(q).grammarConstrained);
    QCOMPARE(capabilitiesFor(q).grammarFormat, std::string("gbnf"));
    QVERIFY(localConfigFrom(q, {}, {}).supportsGrammar);
    for (const char* elsewhere : {"http://192.168.1.20:8080/v1", "https://models.example.test/v1"}) {  // FR-007: not on this computer
        auto other = q;
        other.localEndpoint = elsewhere;
        QVERIFY2(!capabilitiesFor(other).grammarConstrained && capabilitiesFor(other).grammarFormat.empty(), elsewhere);
        QVERIFY2(!OpenAiCompatibleProvider(localConfigFrom(other, {}, {})).capabilities().grammarConstrained, elsewhere);
    }
    QVERIFY(OpenAiCompatibleProvider(localConfigFrom(q, {}, {})).capabilities().grammarConstrained);
    auto claude = q;
    claude.provider = ProviderChoice::Claude;
    QVERIFY(!capabilitiesFor(claude).grammarConstrained);
}

MG_QTEST_GUILESS_MAIN(test_provider_settings, TestProviderSettings)
#include "test_provider_settings.moc"
