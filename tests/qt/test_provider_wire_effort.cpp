// MG-2577 AC-3 (extends MG-588): the effort on the wire is the effort saved, read from the Claude request body built from
// the saved provider settings (the same body builder the Claude adapter sends), not from the panel's derived value.
// A model that takes no effort gets no effort field; the person's explicit supported level is carried exactly; an
// unsupported explicit level is refused and changes nothing. Planted model lists only: no provider, no key, no network.
#include "mg_test_main.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {
ListedClaudeModel listed(const std::string& entry) {
    auto p = parseModelsPage("{\"data\":[" + entry + "],\"has_more\":false,\"last_id\":null}", 0);
    return p.ok() && !p.value().models.empty() ? p.value().models[0] : ListedClaudeModel{};
}
const std::string kEffortModel =
    "{\"id\":\"claude-opus-wire-test\",\"display_name\":\"Claude Opus Wire Test\",\"created_at\":\"2026-09-21T00:00:00Z\",\"line\":\"opus\","
    "\"max_input_tokens\":1000000,\"max_tokens\":128000,\"capabilities\":{\"effort\":{\"supported\":true,\"low\":{\"supported\":true},"
    "\"medium\":{\"supported\":true},\"high\":{\"supported\":true},\"max\":{\"supported\":true}}}}";
const std::string kNoEffortModel =
    "{\"id\":\"claude-haiku-wire-test\",\"display_name\":\"Claude Haiku Wire Test\",\"created_at\":\"2026-09-21T00:00:00Z\",\"line\":\"haiku\","
    "\"max_input_tokens\":200000,\"max_tokens\":64000,\"capabilities\":{\"effort\":{\"supported\":false}}}";

void selectClaude(const QString& file, const QString& model) {
    QSettings s(file, QSettings::IniFormat);
    auto p = loadProviderSettings(s);
    p.provider = ProviderChoice::Claude;
    p.claudeModel = model;
    saveProviderSettings(s, p);
}

// The body the adapter would send for this request, built from the SAVED settings.
QJsonObject sentBody(const QString& file) {
    QSettings s(file, QSettings::IniFormat);
    const auto p = loadProviderSettings(s);
    StructuredRequest req;
    req.model = p.claudeModel.toStdString();
    req.turns.push_back(ChatTurn{"user", "compose a bass line", {}, {}});
    req.maxTokens = 64;
    return QJsonDocument::fromJson(buildMessagesBody(req, p.claudeModel, false, p.claudeEffort)).object();
}
}  // namespace

class TestProviderWireEffort : public QObject {
    Q_OBJECT
private slots:
    void noEffortModelSendsNoEffort();
    void explicitSupportedEffortIsSent();
    void unsupportedExplicitEffortRefused();
};

void TestProviderWireEffort::noEffortModelSendsNoEffort() {
    QTemporaryDir dir;
    const QString file = dir.filePath("s.ini");
    selectClaude(file, "claude-haiku-wire-test");
    ProviderParameterStore store(file);
    auto out = store.deriveAndApply(metadataFromListedModel(listed(kNoEffortModel)));
    QVERIFY(out.ok());
    QVERIFY(out.value().params.effort.value.empty());
    const QJsonObject body = sentBody(file);
    QCOMPARE(body.value("model").toString(), QString("claude-haiku-wire-test"));
    QVERIFY(!body.value("output_config").toObject().contains("effort"));
}

void TestProviderWireEffort::explicitSupportedEffortIsSent() {
    QTemporaryDir dir;
    const QString file = dir.filePath("s.ini");
    selectClaude(file, "claude-opus-wire-test");
    ProviderParameterStore store(file);
    QVERIFY(store.deriveAndApply(metadataFromListedModel(listed(kEffortModel))).ok());
    QCOMPARE(sentBody(file).value("output_config").toObject().value("effort").toString(), QString("medium"));  // automatic
    ParameterOverrides o;
    o.effort = "high";
    QVERIFY(store.applyOverrides(ProviderKind::Claude, o).ok());
    QCOMPARE(sentBody(file).value("output_config").toObject().value("effort").toString(), QString("high"));
    o.effort = "";  // "model default": nothing is sent
    QVERIFY(store.applyOverrides(ProviderKind::Claude, o).ok());
    QVERIFY(!sentBody(file).value("output_config").toObject().contains("effort"));
}

void TestProviderWireEffort::unsupportedExplicitEffortRefused() {
    QTemporaryDir dir;
    const QString file = dir.filePath("s.ini");
    selectClaude(file, "claude-haiku-wire-test");
    ProviderParameterStore store(file);
    QVERIFY(store.deriveAndApply(metadataFromListedModel(listed(kNoEffortModel))).ok());
    ParameterOverrides o;
    o.effort = "high";
    auto r = store.applyOverrides(ProviderKind::Claude, o);
    QVERIFY(!r.ok());
    QCOMPARE(QString::fromStdString(r.error().code), QString("params.effort"));
    QVERIFY(!sentBody(file).value("output_config").toObject().contains("effort"));
}

MG_QTEST_MAIN(test_provider_wire_effort, TestProviderWireEffort)
#include "test_provider_wire_effort.moc"
