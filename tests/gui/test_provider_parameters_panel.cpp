// MG-588: the Advanced provider parameters panel and its place in the Connect Claude dialog (offscreen). The models port
// is a scripted MOCK; no provider is contacted.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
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
    void assumedLimitsLabelled();          // MG-1362 AC-1
    void retirementDateShownAndChanged();  // MG-1362 AC-2
};

namespace {
// MG-1362: one model list entry, the way a connect or a refresh hands it to the store.
void connectEntry(qt::ProviderParameterStore& store, const std::string& entry) {
    auto page = parseModelsPage("{\"data\":[" + entry + "],\"has_more\":false,\"last_id\":null}", 0);
    QVERIFY(page.ok() && page.value().models.size() == 1);
    QVERIFY(store.deriveAndApply(metadataFromListedModel(page.value().models[0])).ok());
}
std::string entryWith(const std::string& id, const std::string& name, const std::string& extra) {
    return "{\"id\":\"" + id + "\",\"display_name\":\"" + name + "\",\"created_at\":\"2026-09-21T00:00:00Z\"" + extra + "}";
}
// Every file under a folder with its bytes, to show that nothing in it changed.
std::map<QString, QByteArray> filesUnder(const QString& root) {
    std::map<QString, QByteArray> out;
    QDirIterator it(root, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        QFile f(path);
        out[QDir(root).relativeFilePath(path)] = f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("unreadable");
    }
    return out;
}
}  // namespace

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

// MG-1362 AC-1: a limit nobody stated is labelled assumed, in words, with the working value's source.
void TestProviderParametersPanel::assumedLimitsLabelled() {
    struct Case { const char* name; std::string entry; int assumed; };
    const std::vector<Case> cases = {
        {"unknown family, no limits", entryWith("model-x-1", "Mystery Model X", ""), 2},
        {"fully listed", kOpus, 0},
        {"table family, no limits", entryWith("claude-opus-5-5", "Claude Opus 4.5", ""), 2},
    };
    for (const auto& c : cases) {
        QTemporaryDir dir;
        auto store = std::make_shared<qt::ProviderParameterStore>(dir.filePath("s.ini"));
        connectEntry(*store, c.entry);
        ProviderParametersPanel panel(store, ProviderKind::Claude);
        int assumed = 0;
        for (const char* k : {"context_tokens", "model_max_output_tokens"}) {
            const QString text = panel.sourceText(k);
            const auto* label = panel.findChild<QLabel*>(QString("paramsSource_%1").arg(k));
            QVERIFY(label);
            if (text.startsWith("assumed: ")) {
                ++assumed;
                QVERIFY2(text.size() > 9, qPrintable(text));  // the working value's source follows the word
                QCOMPARE(label->accessibleDescription(), QString("assumed, not stated by the provider"));
            } else {
                QVERIFY2(!text.contains("assumed"), qPrintable(text));
            }
        }
        QVERIFY2(assumed == c.assumed, qPrintable(QString("%1: %2 assumed").arg(c.name).arg(assumed)));
        if (c.assumed == 0) QCOMPARE(panel.sourceText("context_tokens"), QString("from the Claude model list"));
    }
    // The person's own context window reads as their setting, not assumed.
    QTemporaryDir dir;
    auto store = std::make_shared<qt::ProviderParameterStore>(dir.filePath("s.ini"));
    connectEntry(*store, entryWith("model-x-1", "Mystery Model X", ""));
    ProviderParametersPanel panel(store, ProviderKind::Claude);
    panel.findChild<QSpinBox*>("paramsEdit_context_tokens")->setValue(150000);  // not the default, so it is the person's
    QVERIFY(panel.apply());
    QCOMPARE(panel.sourceText("context_tokens"), QString("your setting"));
    QVERIFY(panel.sourceText("model_max_output_tokens").startsWith("assumed: "));
}

// MG-1362 AC-2: the retirement date is shown; a moved date is pointed out until a refresh gives the same date again;
// another model starts clean; nothing outside the provider settings file is written.
void TestProviderParametersPanel::retirementDateShownAndChanged() {
    QTemporaryDir dir;
    const QString project = dir.filePath("project");
    QVERIFY(QDir().mkpath(project + "/songs"));
    {
        QFile f(project + "/songs/song-1.json");
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{\"revision\":\"r1\",\"notes\":[60,62,64]}");
    }
    const auto projectBefore = filesUnder(project);
    auto store = std::make_shared<qt::ProviderParameterStore>(dir.filePath("s.ini"));
    ProviderParametersPanel panel(store, ProviderKind::Claude);
    QCOMPARE(panel.valueText("retirement"), QString());  // no model yet: empty, as the other rows
    const auto at = [](const char* date) { return std::string(",\"lifecycle\":\"deprecated\",\"retires_at\":\"") + date + "T00:00:00Z\""; };
    connectEntry(*store, entryWith("claude-opus-5-5", "Claude Opus 5.5", at("2099-01-15")));
    panel.refresh();
    QCOMPARE(panel.valueText("retirement"), QString("Retires on 2099-01-15 (deprecated)"));
    connectEntry(*store, entryWith("claude-opus-5-5", "Claude Opus 5.5", at("2099-03-01")));
    panel.refresh();
    QCOMPARE(panel.valueText("retirement"), QString("Retires on 2099-03-01, changed from 2099-01-15"));
    connectEntry(*store, entryWith("claude-opus-5-5", "Claude Opus 5.5", at("2099-03-01")));
    panel.refresh();
    QCOMPARE(panel.valueText("retirement"), QString("Retires on 2099-03-01 (deprecated)"));  // the same date again: no note
    connectEntry(*store, entryWith("claude-sonnet-5-6", "Claude Sonnet 5.6", at("2099-06-01")));
    panel.refresh();
    QCOMPARE(panel.valueText("retirement"), QString("Retires on 2099-06-01 (deprecated)"));  // another model: no change note
    connectEntry(*store, entryWith("claude-sonnet-5-6", "Claude Sonnet 5.6", ",\"retires_at\":null"));
    panel.refresh();
    QCOMPARE(panel.valueText("retirement"), QString("No retirement date stated by the provider"));
    const auto* row = panel.findChild<QLabel*>("paramsRetirement");
    QVERIFY(row && row->accessibleName() == "Retirement");
    QVERIFY(filesUnder(project) == projectBefore);  // songs and revisions untouched
    const auto all = filesUnder(dir.path());
    for (const auto& [name, bytes] : all) QVERIFY2(name == "s.ini" || name.startsWith("project/"), qPrintable(name));
}

MG_QTEST_MAIN(test_provider_parameters_panel, TestProviderParametersPanel)
#include "test_provider_parameters_panel.moc"
