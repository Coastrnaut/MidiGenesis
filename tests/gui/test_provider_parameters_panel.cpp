// MG-588: the Advanced provider parameters panel and its place in the Connect Claude dialog (offscreen). The models port
// is a scripted MOCK; no provider is contacted.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include "connect_claude_dialog.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/qt/providersettings.h"
#include "provider_parameters_panel.h"

using namespace mg;
using namespace mg::ai;
using mg::gui::ConnectClaudeDialog;
using mg::gui::ProviderParametersPanel;

namespace {
const char* kKeys[] = {"context_tokens", "model_max_output_tokens", "request_output_tokens", "effort", "structured_output",
                       "tool_use", "timeout_seconds", "max_requests_per_session", "session_token_budget"};
const std::string kOpus =
    "{\"id\":\"claude-opus-5-5\",\"display_name\":\"Claude Opus 5.5\",\"created_at\":\"2026-09-21T00:00:00Z\",\"line\":\"opus\","
    "\"max_input_tokens\":1000000,\"max_tokens\":128000,\"capabilities\":{\"structured_outputs\":{\"supported\":true},"
    "\"effort\":{\"supported\":true,\"low\":{\"supported\":true},\"medium\":{\"supported\":true},\"high\":{\"supported\":true},"
    "\"max\":{\"supported\":true},\"xhigh\":{\"supported\":true}}}}";

std::shared_ptr<qt::ProviderParameterStore> connectedStore(const QString& file) {
    {
        QSettings s(file, QSettings::IniFormat);
        auto p = qt::loadProviderSettings(s);
        p.provider = qt::ProviderChoice::Claude;
        p.claudeModel = "claude-opus-5-5";
        qt::saveProviderSettings(s, p);
    }
    auto store = std::make_shared<qt::ProviderParameterStore>(file);
    auto page = parseModelsPage("{\"data\":[" + kOpus + "],\"has_more\":false,\"last_id\":null}", 0);
    (void)store->deriveAndApply(metadataFromListedModel(page.value().models[0]));
    return store;
}

class MemoryStore : public qt::CredentialStore {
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
struct MockModels : ClaudeModelsPort {  // scripted MOCK
    ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        return {ProviderFailure{}, "{\"data\":[" + kOpus + "],\"has_more\":false,\"last_id\":null}"};
    }
    bool isMock() const override { return true; }
};
}  // namespace

class TestProviderParametersPanel : public QObject {
    Q_OBJECT
private slots:
    void everyValueVisibleWithSource();
    void overrideAppliedAndLabelled();
    void invalidOverrideRefused();
    void resetToAutomatic();
    void keyboardAndAccessibility();
    void noModelYet();
    void dialogShowsAdvancedAfterConnect();
    void warnsWhenLocalContextTooSmall();  // MG-2577 AC-1
    void contextRefusedForAChosenLimit();  // MG-4354
    void automaticLimitIsNamed();          // MG-4354
    void applyLeavesTheOtherLimits();      // MG-4354
    void appliedOnlyWhenStored();          // MG-4354
};

void TestProviderParametersPanel::everyValueVisibleWithSource() {
    QTemporaryDir dir;
    ProviderParametersPanel panel(connectedStore(dir.filePath("s.ini")), ProviderKind::Claude);
    QVERIFY(panel.hasModel());
    for (const char* k : kKeys) {
        QVERIFY2(!panel.valueText(k).isEmpty(), k);
        QVERIFY2(!panel.sourceText(k).isEmpty(), k);
    }
    QCOMPARE(panel.valueText("context_tokens"), QString("1,000,000 tokens"));
    QCOMPARE(panel.sourceText("context_tokens"), QString("from the Claude model list"));
    QCOMPARE(panel.valueText("request_output_tokens"), QString("8,192 tokens"));
    QCOMPARE(panel.sourceText("request_output_tokens"), QString("MidiGenesis default"));
    QCOMPARE(panel.valueText("effort"), QString("medium"));
    // Eight editors: every derived value except the model's own output maximum.
    int editors = 0;
    for (const char* k : kKeys) editors += panel.findChild<QWidget*>(QString("paramsEdit_%1").arg(k)) ? 1 : 0;
    QCOMPARE(editors, 8);
}

void TestProviderParametersPanel::overrideAppliedAndLabelled() {
    QTemporaryDir dir;
    const QString file = dir.filePath("s.ini");
    ProviderParametersPanel panel(connectedStore(file), ProviderKind::Claude);
    QSignalSpy spy(&panel, &ProviderParametersPanel::applied);
    panel.findChild<QSpinBox*>("paramsEdit_request_output_tokens")->setValue(16000);
    auto* effort = panel.findChild<QComboBox*>("paramsEdit_effort");
    effort->setCurrentIndex(effort->findData(QString("high")));
    QTest::mouseClick(panel.findChild<QPushButton*>("paramsApply"), Qt::LeftButton);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(panel.valueText("request_output_tokens"), QString("16,000 tokens"));
    QCOMPARE(panel.sourceText("request_output_tokens"), QString("your setting"));
    QCOMPARE(panel.sourceText("effort"), QString("your setting"));
    QCOMPARE(panel.sourceText("context_tokens"), QString("from the Claude model list"));  // untouched values stay automatic
    QSettings s(file, QSettings::IniFormat);
    const auto p = qt::loadProviderSettings(s);
    QCOMPARE(p.limits.maxOutputTokens, 16000);
    QCOMPARE(p.claudeEffort, QString("high"));
}

void TestProviderParametersPanel::invalidOverrideRefused() {
    QTemporaryDir dir;
    const QString file = dir.filePath("s.ini");
    ProviderParametersPanel panel(connectedStore(file), ProviderKind::Claude);
    panel.findChild<QSpinBox*>("paramsEdit_context_tokens")->setValue(5000);  // below the 8,192 output limit
    QVERIFY(!panel.apply());
    QVERIFY(panel.message().startsWith("Not applied"));
    QCOMPARE(panel.valueText("context_tokens"), QString("1,000,000 tokens"));
    QCOMPARE(panel.findChild<QSpinBox*>("paramsEdit_context_tokens")->value(), 1'000'000);  // editors back to the values in effect
    QSettings s(file, QSettings::IniFormat);
    QCOMPARE(qt::loadProviderSettings(s).limits.maxOutputTokens, 8192);
}

void TestProviderParametersPanel::resetToAutomatic() {
    QTemporaryDir dir;
    ProviderParametersPanel panel(connectedStore(dir.filePath("s.ini")), ProviderKind::Claude);
    panel.findChild<QSpinBox*>("paramsEdit_timeout_seconds")->setValue(300);
    QVERIFY(panel.apply());
    QCOMPARE(panel.sourceText("timeout_seconds"), QString("your setting"));
    QTest::mouseClick(panel.findChild<QPushButton*>("paramsReset"), Qt::LeftButton);
    QCOMPARE(panel.valueText("timeout_seconds"), QString("120 s"));
    QCOMPARE(panel.sourceText("timeout_seconds"), QString("MidiGenesis default"));
}

void TestProviderParametersPanel::keyboardAndAccessibility() {
    QTemporaryDir dir;
    ProviderParametersPanel panel(connectedStore(dir.filePath("s.ini")), ProviderKind::Claude);
    for (const char* k : kKeys) {
        if (auto* e = panel.findChild<QWidget*>(QString("paramsEdit_%1").arg(k))) {
            QVERIFY2(!e->accessibleName().isEmpty(), k);
            QVERIFY2(e->focusPolicy() & Qt::TabFocus, k);
        }
        auto* v = panel.findChild<QLabel*>(QString("paramsRow_%1").arg(k));
        auto* s = panel.findChild<QLabel*>(QString("paramsSource_%1").arg(k));
        QVERIFY2(v && !v->accessibleName().isEmpty() && s && !s->accessibleName().isEmpty(), k);
    }
    // Tab order runs through the editors in row order, then Reset and Apply.
    QWidget* w = panel.findChild<QWidget*>("paramsEdit_context_tokens");
    QStringList order;
    for (int i = 0; i < 10 && w; ++i) {
        order << w->objectName();
        w = w->nextInFocusChain();
        while (w && w->objectName().isEmpty()) w = w->nextInFocusChain();  // spin box line edits have no name
    }
    QVERIFY(order.indexOf("paramsEdit_request_output_tokens") > order.indexOf("paramsEdit_context_tokens"));
    QVERIFY(order.indexOf("paramsEdit_effort") > order.indexOf("paramsEdit_request_output_tokens"));
    for (const char* b : {"paramsApply", "paramsReset"}) {
        auto* btn = panel.findChild<QPushButton*>(b);
        QVERIFY(btn && !btn->accessibleName().isEmpty() && !btn->autoDefault());
    }
}

void TestProviderParametersPanel::noModelYet() {
    QTemporaryDir dir;
    ProviderParametersPanel panel(std::make_shared<qt::ProviderParameterStore>(dir.filePath("empty.ini")), ProviderKind::Claude);
    QVERIFY(!panel.hasModel());
    QVERIFY(!panel.isEnabled());
    QVERIFY(panel.message().contains("Connect a model first"));
    QVERIFY(!panel.apply());
}

void TestProviderParametersPanel::dialogShowsAdvancedAfterConnect() {
    QTemporaryDir dir;
    const QString file = dir.filePath("s.ini");
    auto commit = std::make_shared<qt::StudioConnectCommitPort>(std::make_shared<MemoryStore>(),
                                                                std::make_shared<qt::ConsentStore>(dir.filePath("c.ini")), file);
    ConnectClaudeDialog d(std::make_shared<MockModels>(), commit);
    d.setParameterStore(std::make_shared<qt::ProviderParameterStore>(file));
    QVERIFY(d.advancedToggle()->isHidden());  // nothing connected yet
    d.findChild<QLineEdit*>("connectClaudeKey")->setText("sk-ant-api03-fake-panel-dialog-0000000000");
    d.startConnect();
    QTRY_VERIFY(d.isConnected());
    QVERIFY(!d.advancedToggle()->isHidden());
    QVERIFY(d.parametersPanel()->isHidden());  // collapsed by default
    d.advancedToggle()->setChecked(true);
    QVERIFY(!d.parametersPanel()->isHidden());
    QCOMPARE(d.parametersPanel()->valueText("request_output_tokens"), QString("8,192 tokens"));
    QCOMPARE(d.parametersPanel()->valueText("effort"), QString("medium"));
}

// MG-2577 AC-1: a local model loaded with a context too small for one planned request is warned in the message line;
// a context that fits gives no warning, and the value rows are unchanged.
void TestProviderParametersPanel::warnsWhenLocalContextTooSmall() {
    for (const std::int64_t context : {std::int64_t(4096), std::int64_t(32768)}) {
        QTemporaryDir dir;
        auto store = std::make_shared<qt::ProviderParameterStore>(dir.filePath("s.ini"));
        QVERIFY(store->deriveAndApply(metadataFromLocalModel("local-test-model", context)).ok());
        ProviderParametersPanel panel(store, ProviderKind::LocalCompatible);
        QVERIFY(panel.hasModel());
        const bool small = context == 4096;
        QCOMPARE(panel.message().contains("is too small for one planned request"), small);
        if (small) {
            QVERIFY(panel.message().contains("4,096 tokens") && panel.message().contains("2,000 input tokens"));
            QCOMPARE(panel.valueText("context_tokens"), QString("4,096 tokens"));
            panel.setPlannedInputTokens(1000);  // a smaller plan fits
            QVERIFY(!panel.message().contains("too small"));
        }
    }
}

namespace {
// A local model with 65,536 tokens of context; its automatic output limit is 16,384.
std::shared_ptr<qt::ProviderParameterStore> localStore(const QString& file) {
    {
        QSettings s(file, QSettings::IniFormat);
        auto p = qt::loadProviderSettings(s);
        p.provider = qt::ProviderChoice::LocalCompatible;
        p.localModel = "local-test-model";
        qt::saveProviderSettings(s, p);
    }
    auto store = std::make_shared<qt::ProviderParameterStore>(file);
    (void)store->deriveAndApply(metadataFromLocalModel("local-test-model", 65536));
    return store;
}
qt::ProviderSettings storedIn(const QString& file) {
    QSettings s(file, QSettings::IniFormat);
    return qt::loadProviderSettings(s);
}
void storeOutputLimit(const QString& file, int limit) {  // as the Models panel does
    QSettings s(file, QSettings::IniFormat);
    auto p = qt::loadProviderSettings(s);
    p.limits.maxOutputTokens = limit;
    qt::saveProviderSettings(s, p);
}
QMap<QString, QString> contentOf(const QString& file) {
    QSettings s(file, QSettings::IniFormat);
    QMap<QString, QString> all;
    for (const QString& k : s.allKeys()) all[k] = s.value(k).toString();
    return all;
}
}  // namespace

// MG-4354 FR-013, story 5.1: the limit was set in the Models panel, or on this page.
void TestProviderParametersPanel::contextRefusedForAChosenLimit() {
    for (const bool onThisPage : {false, true}) {
        QTemporaryDir dir;
        const QString file = dir.filePath("s.ini");
        auto store = localStore(file);
        if (!onThisPage) storeOutputLimit(file, 16000);
        ProviderParametersPanel panel(store, ProviderKind::LocalCompatible);
        if (onThisPage) {
            panel.findChild<QSpinBox*>("paramsEdit_request_output_tokens")->setValue(16000);
            QVERIFY(panel.apply());
        }
        const auto before = contentOf(file);
        panel.findChild<QSpinBox*>("paramsEdit_context_tokens")->setValue(8192);
        QVERIFY(!panel.apply());
        QCOMPARE(panel.message(), QString("Not applied: the output limit you set (16,000 tokens) does not fit a context of 8,192 tokens. "
                                          "Lower the output limit or keep a larger context."));
        QCOMPARE(contentOf(file), before);
    }
}

// MG-4354 FR-014, story 5.2.
void TestProviderParametersPanel::automaticLimitIsNamed() {
    QTemporaryDir dir;
    const QString file = dir.filePath("s.ini");
    ProviderParametersPanel panel(localStore(file), ProviderKind::LocalCompatible);
    QCOMPARE(storedIn(file).limits.maxOutputTokens, 16384);
    panel.findChild<QSpinBox*>("paramsEdit_context_tokens")->setValue(8192);
    QVERIFY2(panel.apply(), qPrintable(panel.message()));
    QCOMPARE(storedIn(file).local.contextTokens, 8192);
    QCOMPARE(storedIn(file).limits.maxOutputTokens, 6144);  // a quarter of the context stays for the input
    QVERIFY2(panel.message().startsWith("Applied. The output limit changed from 16,384 to 6,144 tokens, because the context is smaller now."),
             qPrintable(panel.message()));
    QCOMPARE(panel.valueText("request_output_tokens"), QString("6,144 tokens"));
    // Every later reader derives the same limit.
    QCOMPARE(qt::ProviderParameterStore(file).current(ProviderKind::LocalCompatible)->requestOutputTokens.value, 6144);
}

// MG-4354 FR-016: a new context and a new timeout change no limit that the person set.
void TestProviderParametersPanel::applyLeavesTheOtherLimits() {
    QTemporaryDir dir;
    const QString file = dir.filePath("s.ini");
    auto store = localStore(file);
    {
        QSettings s(file, QSettings::IniFormat);
        auto p = qt::loadProviderSettings(s);
        p.limits.maxOutputTokens = 5000;
        p.limits.maxRequestsPerSession = 7;
        qt::saveProviderSettings(s, p);
    }
    ProviderParametersPanel panel(store, ProviderKind::LocalCompatible);
    for (const auto& [editor, value] : {std::pair{"paramsEdit_context_tokens", 32768}, std::pair{"paramsEdit_timeout_seconds", 400},
                                        std::pair{"paramsEdit_context_tokens", 6000}}) {
        panel.findChild<QSpinBox*>(editor)->setValue(value);
        QVERIFY2(panel.apply(), qPrintable(panel.message()));
        QCOMPARE(storedIn(file).limits.maxOutputTokens, 5000);
        QCOMPARE(storedIn(file).limits.maxRequestsPerSession, 7);
    }
    // One that does not fit is refused, and the limit stays.
    panel.findChild<QSpinBox*>("paramsEdit_context_tokens")->setValue(4096);
    QVERIFY(!panel.apply());
    QCOMPARE(storedIn(file).limits.maxOutputTokens, 5000);
    QCOMPARE(storedIn(file).local.contextTokens, 6000);
}

// MG-4354 FR-008: the settings file cannot be written: no "Applied.", and the window is not told of a change.
void TestProviderParametersPanel::appliedOnlyWhenStored() {
    QTemporaryDir dir;
    const QString file = dir.filePath("s.ini");
    ProviderParametersPanel panel(connectedStore(file), ProviderKind::Claude);
    QSignalSpy spy(&panel, &ProviderParametersPanel::applied);
    QVERIFY(QFile::setPermissions(file, QFile::ReadOwner | QFile::ReadUser));
    panel.findChild<QSpinBox*>("paramsEdit_max_requests_per_session")->setValue(1);
    const bool applied = panel.apply();
    const QString said = panel.message();
    QVERIFY(QFile::setPermissions(file, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser));
    QVERIFY(!applied);
    QVERIFY2(said.startsWith("Not applied") && !said.contains("Applied."), qPrintable(said));
    QCOMPARE(spy.count(), 0);
}

MG_QTEST_MAIN(test_provider_parameters_panel, TestProviderParametersPanel)
#include "test_provider_parameters_panel.moc"
