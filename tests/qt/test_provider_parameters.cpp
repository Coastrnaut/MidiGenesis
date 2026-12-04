// MG-588: automatic provider parameters through the service layer: derivation applied to the provider settings, the
// one-step connect (MG-587, scripted MOCK transport) storing derived values with no manual entry, overrides validated
// and re-validated for a new model, local models (MG-589 interface), and no secret persisted. No real provider call;
// every key-shaped text contains "fake".
#include "mg_test_main.h"
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/qt/provider_profiles.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {
const QString kFakeKey = QStringLiteral("sk-ant-api03-fake-parameters-0000000000000");

class MemoryStore : public CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

ListedClaudeModel listed(const std::string& body) {
    auto p = parseModelsPage("{\"data\":[" + body + "],\"has_more\":false,\"last_id\":null}", 0);
    return p.ok() && !p.value().models.empty() ? p.value().models[0] : ListedClaudeModel{};
}
const std::string kOpus =
    "{\"id\":\"claude-opus-5-5\",\"display_name\":\"Claude Opus 5.5\",\"created_at\":\"2026-09-21T00:00:00Z\",\"line\":\"opus\","
    "\"max_input_tokens\":1000000,\"max_tokens\":128000,\"capabilities\":{\"structured_outputs\":{\"supported\":true},"
    "\"effort\":{\"supported\":true,\"low\":{\"supported\":true},\"medium\":{\"supported\":true},\"high\":{\"supported\":true},"
    "\"max\":{\"supported\":true},\"xhigh\":{\"supported\":true}}}}";
const std::string kSmall = "{\"id\":\"claude-small-x\",\"display_name\":\"Claude Small X\",\"line\":\"opus\",\"max_input_tokens\":50000,"
                           "\"max_tokens\":4000}";

void selectClaude(const QString& file) {
    QSettings s(file, QSettings::IniFormat);
    auto p = loadProviderSettings(s);
    p.provider = ProviderChoice::Claude;
    p.claudeModel = "claude-opus-5-5";
    saveProviderSettings(s, p);
}

// Scripted MOCK models port (no network): one page with the given entries.
struct MockModels : ClaudeModelsPort {
    std::string body;
    ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override { return {ProviderFailure{}, body}; }
    bool isMock() const override { return true; }
};
std::atomic<bool> g_noCancel{false};
}  // namespace

class TestProviderParameters : public QObject {
    Q_OBJECT
private slots:
    void claudeDerivationAppliedToSettings();
    void connectStoresDerivedValuesWithoutManualEntry();
    void overridesValidatedAndPersisted();
    void overridesRevalidatedForNewModel();
    void malformedStoredDataLoadsAsNone();
    void localModelUsesSameDerivation();
    void nothingSecretPersisted();
    void connectReportsResetOverrides();
};

void TestProviderParameters::connectReportsResetOverrides() {
    QTemporaryDir dir;
    const QString file = dir.filePath("studio.ini");
    auto store = std::make_shared<MemoryStore>();
    auto consent = std::make_shared<ConsentStore>(dir.filePath("consent.ini"));
    MockModels models;
    models.body = "{\"data\":[" + kOpus + "],\"has_more\":false,\"last_id\":null}";
    StudioConnectCommitPort commit(store, consent, file);
    ClaudeConnector conn(models, commit);
    QVERIFY(conn.connect(kFakeKey.toStdString(), true, g_noCancel).connected);
    ParameterOverrides o;
    o.requestOutputTokens = 32000;
    QVERIFY(ProviderParameterStore(file).applyOverrides(ProviderKind::Claude, o).ok());
    // Reconnect to a model whose maximum output is 4,000: the override is reset and the person is told.
    models.body = "{\"data\":[" + kSmall + "],\"has_more\":false,\"last_id\":null}";
    const auto r = conn.connect(kFakeKey.toStdString(), true, g_noCancel);
    QVERIFY(r.connected);
    // MG-657: the not-pinned announcement comes first, then the parameter notice.
    QCOMPARE(int(r.notices.size()), 2);
    QCOMPARE(QString::fromStdString(r.notices[0]), QString::fromStdString("model not pinned; using " + r.model.id));
    QVERIFY(QString::fromStdString(r.notices[1]).contains("output limit"));
    QVERIFY(!QString::fromStdString(r.notices[1]).contains(kFakeKey));
    QSettings s(file, QSettings::IniFormat);
    QCOMPARE(loadProviderSettings(s).limits.maxOutputTokens, 4000);
}

void TestProviderParameters::claudeDerivationAppliedToSettings() {
    QTemporaryDir dir;
    const QString file = dir.filePath("studio.ini");
    selectClaude(file);
    ProviderParameterStore store(file);
    auto r = store.deriveAndApply(metadataFromListedModel(listed(kOpus)));
    QVERIFY(r.ok());
    QVERIFY(r.value().notices.isEmpty());
    QSettings s(file, QSettings::IniFormat);
    const auto p = loadProviderSettings(s);
    QCOMPARE(p.limits.maxOutputTokens, kClaudeDefaultRequestOutputTokens);
    QCOMPARE(p.limits.timeoutSeconds, kClaudeDefaultTimeoutSeconds);
    QCOMPARE(p.limits.maxRequestsPerSession, kClaudeDefaultMaxRequestsPerSession);
    QCOMPARE(p.claudeEffort, QString("medium"));
    // The adapter configuration built from settings carries the derived effort (sent as output_config.effort, MG-181).
    const auto cc = claudeConfigFrom(p, {}, {}, {});
    QCOMPARE(cc.effort, QString("medium"));
    QCOMPARE(cc.maxTokens, kClaudeDefaultRequestOutputTokens);
    // Snapshot and metadata saved; current() re-derives without any provider contact.
    QVERIFY(s.value("providers/parameters/claude/derived").toString().contains("models_api"));
    auto cur = store.current(ProviderKind::Claude);
    QVERIFY(cur && cur->contextTokens.value == 1'000'000 && cur->contextTokens.source == ParameterSource::ModelsApi);
    // The session budget is exposed for the request pipeline's budget layer.
    const auto b = budgetLimitsFrom(*cur);
    QCOMPARE(b.maxRequests, 50);
    QCOMPARE(b.maxTotalTokens, qint64(2'000'000));
}

void TestProviderParameters::connectStoresDerivedValuesWithoutManualEntry() {
    QTemporaryDir dir;
    const QString file = dir.filePath("studio.ini");
    auto store = std::make_shared<MemoryStore>();
    auto consent = std::make_shared<ConsentStore>(dir.filePath("consent.ini"));
    MockModels models;
    models.body = "{\"data\":[" + kOpus + "],\"has_more\":false,\"last_id\":null}";
    StudioConnectCommitPort commit(store, consent, file);
    ClaudeConnector conn(models, commit);
    const auto r = conn.connect(kFakeKey.toStdString(), true, g_noCancel);  // the only input: the key
    QVERIFY2(r.connected, r.statusText.c_str());
    QVERIFY(r.mockTransport);
    QSettings s(file, QSettings::IniFormat);
    const auto p = loadProviderSettings(s);
    QCOMPARE(p.claudeModel, QString("claude-opus-5-5"));
    QCOMPARE(p.limits.maxOutputTokens, 8192);
    QCOMPARE(p.limits.maxRequestsPerSession, 50);
    QCOMPARE(p.claudeEffort, QString("medium"));
    // The profile carries the derived output limit; consent still matches the settings the studio will use.
    const auto prof = profileFromSettings(p);
    QVERIFY(prof.ok());
    QCOMPARE(prof.value().caps.maxOutputTokens, 8192);
    QVERIFY(loadProviderProfiles(s).find(prof.value().id) != nullptr);
    QCOMPARE(int(consent->grantFor(consentRequestFor(p))), int(ConsentScope::Persistent));
}

void TestProviderParameters::overridesValidatedAndPersisted() {
    QTemporaryDir dir;
    const QString file = dir.filePath("studio.ini");
    selectClaude(file);
    ProviderParameterStore store(file);
    QVERIFY(store.deriveAndApply(metadataFromListedModel(listed(kOpus))).ok());
    ParameterOverrides o;
    o.requestOutputTokens = 32000;
    o.effort = "high";
    o.maxRequestsPerSession = 200;
    auto r = store.applyOverrides(ProviderKind::Claude, o);
    QVERIFY(r.ok());
    QCOMPARE(int(r.value().requestOutputTokens.source), int(ParameterSource::Override));
    {
        QSettings s(file, QSettings::IniFormat);
        const auto p = loadProviderSettings(s);
        QCOMPARE(p.limits.maxOutputTokens, 32000);
        QCOMPARE(p.claudeEffort, QString("high"));
        QCOMPARE(p.limits.maxRequestsPerSession, 200);
    }
    QCOMPARE(store.overrides(ProviderKind::Claude).requestOutputTokens.value_or(0), 32000);
    // An invalid override is refused and nothing changes.
    ParameterOverrides bad;
    bad.requestOutputTokens = 200000;
    auto refused = store.applyOverrides(ProviderKind::Claude, bad);
    QVERIFY(!refused.ok());
    QCOMPARE(QString::fromStdString(refused.error().code), QString("params.output"));
    {
        QSettings s(file, QSettings::IniFormat);
        QCOMPARE(loadProviderSettings(s).limits.maxOutputTokens, 32000);
    }
    QCOMPARE(store.overrides(ProviderKind::Claude).requestOutputTokens.value_or(0), 32000);
    // Reset returns every value to automatic.
    auto reset = store.reset(ProviderKind::Claude);
    QVERIFY(reset.ok());
    QVERIFY(store.overrides(ProviderKind::Claude).empty());
    QSettings s(file, QSettings::IniFormat);
    QCOMPARE(loadProviderSettings(s).limits.maxOutputTokens, 8192);
    QCOMPARE(loadProviderSettings(s).claudeEffort, QString("medium"));
    // Without a connected model there is nothing to apply.
    QTemporaryDir empty;
    ProviderParameterStore none(empty.filePath("x.ini"));
    QCOMPARE(QString::fromStdString(none.applyOverrides(ProviderKind::Claude, o).error().code), QString("params.no_model"));
}

void TestProviderParameters::overridesRevalidatedForNewModel() {
    QTemporaryDir dir;
    const QString file = dir.filePath("studio.ini");
    selectClaude(file);
    ProviderParameterStore store(file);
    QVERIFY(store.deriveAndApply(metadataFromListedModel(listed(kOpus))).ok());
    ParameterOverrides o;
    o.requestOutputTokens = 32000;  // too large for the small model (maximum 4,000)
    o.timeoutSeconds = 300;         // still fits
    QVERIFY(store.applyOverrides(ProviderKind::Claude, o).ok());
    auto r = store.deriveAndApply(metadataFromListedModel(listed(kSmall)));
    QVERIFY(r.ok());
    QCOMPARE(r.value().notices.size(), 1);
    QVERIFY(r.value().notices[0].contains("output limit"));
    QCOMPARE(r.value().params.requestOutputTokens.value, 4000);  // automatic: the model maximum
    QCOMPARE(r.value().params.timeoutSeconds.value, 300);         // the valid override survives
    const auto kept = store.overrides(ProviderKind::Claude);
    QVERIFY(!kept.requestOutputTokens && kept.timeoutSeconds == 300);
}

void TestProviderParameters::malformedStoredDataLoadsAsNone() {
    QTemporaryDir dir;
    const QString file = dir.filePath("studio.ini");
    {
        QSettings s(file, QSettings::IniFormat);
        s.setValue("providers/parameters/claude/overrides", "{not json");
        s.setValue("providers/parameters/claude/metadata", "{\"kind\":\"nope\"}");
    }
    ProviderParameterStore store(file);
    QVERIFY(store.overrides(ProviderKind::Claude).empty());
    QVERIFY(!store.metadata(ProviderKind::Claude));
    QVERIFY(!store.current(ProviderKind::Claude));
}

void TestProviderParameters::localModelUsesSameDerivation() {
    QTemporaryDir dir;
    const QString file = dir.filePath("studio.ini");
    {
        QSettings s(file, QSettings::IniFormat);
        auto p = loadProviderSettings(s);
        p.provider = ProviderChoice::LocalCompatible;
        p.localModel = "qwen/qwen3.8-27b";
        p.localEndpoint = "http://127.0.0.1:1234/v1";
        saveProviderSettings(s, p);
    }
    ProviderParameterStore store(file);
    auto r = store.deriveAndApply(metadataFromLocalModel("qwen/qwen3.8-27b", 65536));
    QVERIFY(r.ok());
    QSettings s(file, QSettings::IniFormat);
    const auto p = loadProviderSettings(s);
    QCOMPARE(p.local.contextTokens, 65536);
    QCOMPARE(p.local.timeoutSeconds, 469);  // owner follow-up 2026-12-02: 60 s + output / 40 tokens per second
    QVERIFY(p.local.supportsTools && p.local.supportsStructuredOutput);
    QCOMPARE(p.limits.maxOutputTokens, 16384);  // min(max(context/4, 8192), 32768)
    QCOMPARE(p.limits.maxRequestsPerSession, 0);
    QVERIFY(p.claudeEffort.isEmpty());
    QVERIFY(validateLocalModelSettings(p.local, p.limits.maxOutputTokens).ok());
    const auto lc = localConfigFrom(p, {}, {});
    QCOMPARE(lc.contextTokens, 65536);
    QCOMPARE(lc.maxTokens, 16384);
    // A Claude derivation while local is selected leaves the shared limits alone.
    QVERIFY(store.deriveAndApply(metadataFromListedModel(listed(kOpus))).ok());
    QSettings s2(file, QSettings::IniFormat);
    QCOMPARE(loadProviderSettings(s2).limits.maxOutputTokens, 16384);
    QCOMPARE(loadProviderSettings(s2).claudeEffort, QString("medium"));
}

void TestProviderParameters::nothingSecretPersisted() {
    QTemporaryDir dir;
    const QString file = dir.filePath("studio.ini");
    auto store = std::make_shared<MemoryStore>();
    auto consent = std::make_shared<ConsentStore>(dir.filePath("consent.ini"));
    MockModels models;
    models.body = "{\"data\":[" + kOpus + "],\"has_more\":false,\"last_id\":null}";
    StudioConnectCommitPort commit(store, consent, file);
    ClaudeConnector conn(models, commit);
    QVERIFY(conn.connect(kFakeKey.toStdString(), true, g_noCancel).connected);
    ProviderParameterStore params(file);
    ParameterOverrides o;
    o.effort = "low";
    QVERIFY(params.applyOverrides(ProviderKind::Claude, o).ok());
    QFile f(file);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QByteArray all = f.readAll();
    QVERIFY(!all.contains(kFakeKey.toUtf8()));
    QVERIFY(!all.contains("sk-ant"));
    QVERIFY(all.contains("providers"));
}

MG_QTEST_GUILESS_MAIN(test_provider_parameters, TestProviderParameters)
#include "test_provider_parameters.moc"
