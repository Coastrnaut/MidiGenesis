// MG-4318: a settings page changes only what the person changed there.
// The person's way through the studio window offscreen (tests/support/studio_accounts.h): AI settings, the Models panel, the
// provider parameters and the Provider studio. Before each press another place lowers a limit: another page of the window, or a
// second studio program, played by writing the settings file. After the press the stored settings are compared key by key.
// Invented keys, a scripted local model, a MOCK adapter and a stand-in server on 127.0.0.1; no save sends a request.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QtTest>
#include <atomic>
#include <functional>
#include <map>
#include <memory>

#include "../support/studio_accounts.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "connect_claude_dialog.h"
#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/provider_parameters.h"
#include "provider_parameters_panel.h"
#include "settings_window.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
using Stored = std::map<QString, QString>;

// Every stored provider, network and Provider studio setting.
Stored snapshot(const StudioWindow& s) {
    QSettings file(s.ini(), QSettings::IniFormat);
    Stored out;
    for (const QString& k : file.allKeys())
        if (k.startsWith("providers/") || k.startsWith("network/") || k.startsWith("studio/")) out[k] = file.value(k).toString();
    return out;
}
// The names of the settings that differ, sorted.
QStringList changed(const Stored& before, const Stored& after) {
    QStringList out;
    for (const auto& [k, v] : after)
        if (auto it = before.find(k); it == before.end() || it->second != v) out << k;
    for (const auto& [k, v] : before)
        if (!after.count(k)) out << k;
    out.sort();
    return out;
}

// A second studio program of the person stores a change.
void elsewhere(StudioWindow& s, const std::function<void(qt::ProviderSettings&)>& change) {
    QSettings file(s.ini(), QSettings::IniFormat);
    auto p = qt::loadProviderSettings(file);
    change(p);
    qt::saveProviderSettings(file, p);
    file.sync();
}
void elsewhereNetwork(StudioWindow& s, const std::function<void(qt::NetworkSettings&)>& change) {
    QSettings file(s.ini(), QSettings::IniFormat);
    auto n = qt::loadNetworkSettings(file);
    change(n);
    qt::saveNetworkSettings(file, n);
    file.sync();
}
void elsewhereStudio(StudioWindow& s, const std::function<void(qt::StudioProviderPrefs&)>& change) {
    QSettings file(s.ini(), QSettings::IniFormat);
    auto p = qt::loadStudioProviderPrefs(file);
    change(p);
    qt::saveStudioProviderPrefs(file, p);
    file.sync();
}
qt::NetworkSettings storedNetwork(const StudioWindow& s) {
    QSettings file(s.ini(), QSettings::IniFormat);
    return qt::loadNetworkSettings(file);
}
qt::StudioProviderPrefs storedStudio(const StudioWindow& s) {
    QSettings file(s.ini(), QSettings::IniFormat);
    return qt::loadStudioProviderPrefs(file);
}

template <class W>
W* in(QWidget* page, const char* name) {
    auto* w = page ? page->findChild<W*>(QLatin1String(name)) : nullptr;
    if (!w) qFatal("no control %s", name);
    return w;
}
// Types a text and leaves the field.
void type(QWidget* page, const char* field, const QString& text) {
    auto* line = in<QLineEdit>(page, field);
    line->setText(text);
    emit line->editingFinished();
}
void click(QWidget* page, const char* button) { in<QAbstractButton>(page, button)->click(); }
void toggle(QWidget* page, const char* box) { in<QCheckBox>(page, box)->toggle(); }
void set(QWidget* page, const char* box, int value) { in<QSpinBox>(page, box)->setValue(value); }
int shown(QWidget* page, const char* box) { return in<QSpinBox>(page, box)->value(); }
// Key by key: marks the whole number and types `text`. Enter ends it where asked for.
void typeNumber(QWidget* page, const char* box, const QString& text, bool enter = true) {
    auto* number = in<QAbstractSpinBox>(page, box);
    number->selectAll();
    QTest::keyClicks(number, text);
    if (enter) QTest::keyClick(number, Qt::Key_Return);
}
// Key by key: marks the text the field shows and types it again.
void retype(QWidget* page, const char* field) {
    auto* line = in<QLineEdit>(page, field);
    const QString text = line->text();
    line->selectAll();
    QTest::keyClicks(line, text);
}
void retypeAndLeave(QWidget* page, const char* field) {
    retype(page, field);
    emit in<QLineEdit>(page, field)->editingFinished();
}
// Chooses the entry of a list that is shown already.
void chooseAgain(QWidget* page, const char* list) {
    auto* box = in<QComboBox>(page, list);
    emit box->activated(box->currentIndex());
}

// The scripted local model: 32768 tokens of context, 2048 of output. No server is asked.
qt::LocalDetectResult scriptedModel(const qt::LocalDetectOptions& o, const std::atomic<bool>&) {
    qt::LocalModelOffer offer;
    offer.model.id = "local-detected";
    offer.model.baseUrl = "http://127.0.0.1:5678/v1";
    offer.label = "Use local model local-detected";
    offer.params.contextTokens = 32768;
    offer.params.maxOutputTokens = 2048;
    offer.params.timeoutSeconds = 300;
    qt::LocalDetectResult r;
    r.trigger = o.trigger;
    r.state = qt::DetectState::Found;
    r.models = {offer.model};
    r.offer = offer;
    return r;
}
// Settings > AI, with the scripted model found.
AiSettingsPage* aiSettings(StudioWindow& s) {
    auto* wiring = s.w->findChild<AiConnectionWiring*>("aiConnectionWiring");
    if (!wiring) return nullptr;
    wiring->setDetectRunner(scriptedModel);
    auto* page = wiring->openAiSettings();
    if (page) (void)QTest::qWaitFor([&] { return in<QPushButton>(page, "aiLocalUseDetected")->isEnabled(); }, 20000);
    return page;
}
// Settings > AI > Provider parameters, after a Claude model was connected (its limits are then in the Models panel too).
ProviderParametersPanel* parameters(StudioWindow& s) {
    ai::ModelMetadata m;
    m.kind = ai::ProviderKind::Claude;
    m.modelId = kStudioModel;
    m.displayName = "Claude Test Model";
    m.contextTokens = 200000;
    m.maxOutputTokens = 64000;
    m.effortKnown = m.effortSupported = true;
    m.effortLevels = {"low", "medium", "high"};
    if (!qt::ProviderParameterStore(s.ini()).deriveAndApply(m).ok()) return nullptr;
    s.w->models()->reloadProviderSettings();
    if (!aiSettings(s)) return nullptr;
    return qobject_cast<ProviderParametersPanel*>(settingsWindowFor(s.w.get())->page(QStringLiteral("providerParameters")));
}
ai::ParameterOverrides storedParameters(const StudioWindow& s) {
    return qt::ProviderParameterStore(s.ini()).overrides(ai::ProviderKind::Claude);
}
void chooseEffort(ProviderParametersPanel* page, const QString& effort) {
    auto* box = in<QComboBox>(page, "paramsEdit_effort");
    box->setCurrentIndex(box->findData(effort));
}

// The window with a key file of two accounts, and 50 requests per session allowed in the Models panel.
void openStudio(StudioWindow& s) {
    Start how;
    how.file = KeyFile::TwoAccounts;
    how.chosen = kAna;
    how.maxRequests = 100;
    how.maxTokens = 100000;
    how.maxCost = 10;
    s.open(how);
    if (QTest::currentTestFailed()) return;
    set(s.w->models(), "providerMaxRequests", 50);
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 50);
}
// The Models panel shows the limits that are stored.
void modelsShowStoredLimits(StudioWindow& s) {
    const auto l = s.stored().limits;
    QCOMPARE(shown(s.w->models(), "providerMaxRequests"), l.maxRequestsPerSession);
    QCOMPARE(shown(s.w->models(), "providerMaxTokens"), l.maxOutputTokens);
    QCOMPARE(shown(s.w->models(), "providerTimeout"), l.timeoutSeconds);
}
// No save sent a request, and no key is in the settings.
void nothingSentNoKey(StudioWindow& s) {
    QCOMPARE(s.requests.count(), 0);
    QCOMPARE(int(s.server.requests.size()), 0);
    QFile f(s.ini());
    QVERIFY(f.open(QIODevice::ReadOnly));
    QVERIFY2(!f.readAll().contains("sk-ant"), "a key is in the settings file");
}

struct Press {
    const char* name;
    std::function<void(StudioWindow&)> press;
    QStringList settings;  // what this press may change, sorted
};
void addRows(const std::vector<Press>& all) {
    QTest::addColumn<int>("row");
    for (std::size_t i = 0; i < all.size(); ++i) QTest::newRow(all[i].name) << int(i);
}

const std::vector<Press>& aiSettingsPresses() {
    static const auto page = [](StudioWindow& s) -> QWidget* {
        return s.w->findChild<AiConnectionWiring*>("aiConnectionWiring")->openAiSettings();
    };
    static const std::vector<Press> all = {
        {"pinned model", [](StudioWindow& s) { type(page(s), "aiClaudePinnedModel", "claude-test-pin"); }, {"providers/claude/pinnedModel"}},
        {"save local connection",
         [](StudioWindow& s) {
             in<QLineEdit>(page(s), "aiLocalEndpoint")->setText("http://127.0.0.1:5678/v1");
             click(page(s), "aiLocalSave");
         },
         {"providers/local/endpoint"}},
        {"remove local connection", [](StudioWindow& s) { click(page(s), "aiLocalRemove"); }, {"providers/local/endpoint", "providers/local/model"}},
        {"use detected model",
         [](StudioWindow& s) { click(page(s), "aiLocalUseDetected"); },
         {"providers/kind", "providers/local/contextTokens", "providers/local/endpoint", "providers/local/model", "providers/local/timeoutSeconds"}},
    };
    return all;
}

const std::vector<Press>& modelsPresses() {
    static const auto page = [](StudioWindow& s) -> QWidget* { return s.w->models(); };
    static const std::vector<Press> all = {
        {"provider",
         [](StudioWindow& s) {
             auto* box = in<QComboBox>(page(s), "providerKind");
             box->setCurrentIndex(box->findData(int(qt::ProviderChoice::LocalCompatible)));
         },
         {"providers/kind"}},
        {"model", [](StudioWindow& s) { type(page(s), "providerModel", "claude-typed-model"); }, {"providers/claude/model"}},
        {"address", [](StudioWindow& s) { type(page(s), "providerEndpoint", "https://api.anthropic.com"); }, {"providers/claude/endpoint"}},
        {"output limit", [](StudioWindow& s) { set(page(s), "providerMaxTokens", 700); }, {"providers/limits/maxOutputTokens"}},
        {"timeout", [](StudioWindow& s) { set(page(s), "providerTimeout", 90); }, {"providers/limits/timeoutSeconds"}},
        {"requests per session", [](StudioWindow& s) { set(page(s), "providerMaxRequests", 20); }, {"providers/limits/maxRequestsPerSession"}},
        {"workspace id", [](StudioWindow& s) { type(page(s), "claudeWorkspaceId", "wrkspc_01TestTestTestTestTest"); }, {"providers/claude/workspaceId"}},
        {"streaming", [](StudioWindow& s) { toggle(page(s), "providerStreaming"); }, {"providers/claude/stream"}},
        {"cache", [](StudioWindow& s) { toggle(page(s), "providerCachePrompts"); }, {"providers/claude/cachePrompts"}},
        {"batch, in the Provider studio", [](StudioWindow& s) { toggle(s.w->providerStudio(), "studioBatchOptIn"); }, {"providers/claude/batchOptIn"}},
        {"ask for this computer", [](StudioWindow& s) { toggle(page(s), "loopbackConsentRequired"); }, {"providers/consent/loopback"}},
        {"other key file",
         [](StudioWindow& s) {
             const QString other = s.d.filePath("other-accounts.txt");
             QVERIFY(QFile::copy(s.keyFile(), other));
             type(page(s), "keyFilePath", other);
         },
         {"providers/claude/keyFile"}},
        {"stop using the key file", [](StudioWindow& s) { click(page(s), "stopUsingKeyFile"); }, {"providers/claude/account", "providers/claude/keyFile"}},
        {"switch account",
         [](StudioWindow& s) {
             auto* box = in<QComboBox>(page(s), "claudeAccounts");
             box->setCurrentIndex(box->findData(kBob));
             click(page(s), "switchAccount");
         },
         {"providers/claude/account"}},
    };
    return all;
}

const std::vector<Press>& studioPresses() {
    static const auto page = [](StudioWindow& s) -> QWidget* { return s.w->providerStudio(); };
    static const std::vector<Press> all = {
        {"share the title", [](StudioWindow& s) { toggle(page(s), "studioShareTitle"); }, {"studio/shareTitle"}},
        {"share the track names", [](StudioWindow& s) { toggle(page(s), "studioShareTracks"); }, {"studio/shareTrackNames"}},
        {"payload view", [](StudioWindow& s) { toggle(page(s), "providerStudioInspectPayload"); }, {"studio/inspectPayload"}},
        {"unpriced model", [](StudioWindow& s) { toggle(page(s), "studioAllowUnpriced"); }, {"studio/allowUnpricedBillable"}},
        {"wait as asked", [](StudioWindow& s) { toggle(page(s), "studioWaitAsAsked"); }, {"studio/paceFromHeaders"}},
        {"transcripts",  // MG-4173: the person's choice is also their agreement
         [](StudioWindow& s) { set(page(s), "studioRetention", 7); },
         {"studio/transcriptRetentionConfirmedDays", "studio/transcriptRetentionDays"}},
        {"request limit", [](StudioWindow& s) { set(page(s), "studioMaxRequests", 4); }, {"studio/budgetMaxRequests"}},
        {"token limit", [](StudioWindow& s) { set(page(s), "studioMaxTokens", 900); }, {"studio/budgetMaxTotalTokens"}},
        {"cost limit", [](StudioWindow& s) { in<QDoubleSpinBox>(page(s), "studioMaxCost")->setValue(0.25); }, {"studio/budgetMaxCost"}},
        {"prices",
         [](StudioWindow& s) {
             in<QLineEdit>(page(s), "studioInputPrice")->setText("4");
             click(page(s), "studioApplyPrices");
         },
         {"studio/inputPerMTok"}},
        {"demo mode",
         [](StudioWindow& s) {
             auto* box = in<QComboBox>(page(s), "studioMode");
             box->setCurrentIndex(box->findData(int(ProviderStudio::Mode::Mock)));
         },
         {"providers/kind", "studio/mockMode"}},
    };
    return all;
}

// What the person chooses or types once more although the page shows it already. `elsewhere` is what another program stored since.
struct Again {
    const char* name;
    std::function<void(StudioWindow&)> elsewhere;
    std::function<void(StudioWindow&)> press;
    const char* key;
};
void putElsewhere(StudioWindow& s, const char* key, const QVariant& value) {
    QSettings file(s.ini(), QSettings::IniFormat);
    file.setValue(QLatin1String(key), value);
    file.sync();
}
const std::vector<Again>& againPresses() {
    using P = qt::ProviderSettings;
    using W = qt::StudioProviderPrefs;
    static const auto models = [](StudioWindow& s) -> QWidget* { return s.w->models(); };
    static const auto studio = [](StudioWindow& s) -> QWidget* { return s.w->providerStudio(); };
    static const std::vector<Again> all = {
        {"requests per session", [](StudioWindow& s) { elsewhere(s, [](P& p) { p.limits.maxRequestsPerSession = 90; }); },
         [](StudioWindow& s) { typeNumber(models(s), "providerMaxRequests", "5"); }, "providers/limits/maxRequestsPerSession"},
        {"output limit", [](StudioWindow& s) { elsewhere(s, [](P& p) { p.limits.maxOutputTokens = 5000; }); },
         [](StudioWindow& s) { typeNumber(models(s), "providerMaxTokens", "6"); }, "providers/limits/maxOutputTokens"},
        {"timeout", [](StudioWindow& s) { elsewhere(s, [](P& p) { p.limits.timeoutSeconds = 500; }); },
         [](StudioWindow& s) { typeNumber(models(s), "providerTimeout", "7"); }, "providers/limits/timeoutSeconds"},
        {"model", [](StudioWindow& s) { elsewhere(s, [](P& p) { p.claudeModel = "claude-elsewhere"; }); },
         [](StudioWindow& s) { retypeAndLeave(models(s), "providerModel"); }, "providers/claude/model"},
        {"address", [](StudioWindow& s) { elsewhere(s, [](P& p) { p.claudeEndpoint = "https://llm-elsewhere.example.org"; }); },
         [](StudioWindow& s) { retypeAndLeave(models(s), "providerEndpoint"); }, "providers/claude/endpoint"},
        {"workspace id", [](StudioWindow& s) { elsewhere(s, [](P& p) { p.workspaceId = "wrkspc_01ElsewhereElsewhere"; }); },
         [](StudioWindow& s) { retypeAndLeave(models(s), "claudeWorkspaceId"); }, "providers/claude/workspaceId"},
        {"pinned model in AI settings", [](StudioWindow& s) { elsewhere(s, [](P& p) { p.claudePinnedModel = "claude-elsewhere"; }); },
         [](StudioWindow& s) { retypeAndLeave(s.w->findChild<AiConnectionWiring*>("aiConnectionWiring")->openAiSettings(), "aiClaudePinnedModel"); },
         "providers/claude/pinnedModel"},
        {"address of the local server in AI settings", [](StudioWindow& s) { elsewhere(s, [](P& p) { p.localEndpoint = "http://127.0.0.1:5999/v1"; }); },
         [](StudioWindow& s) {
             QWidget* page = s.w->findChild<AiConnectionWiring*>("aiConnectionWiring")->openAiSettings();
             retype(page, "aiLocalEndpoint");
             click(page, "aiLocalSave");
         },
         "providers/local/endpoint"},
        {"model of the local server in AI settings", [](StudioWindow& s) { elsewhere(s, [](P& p) { p.localModel = "local-elsewhere"; }); },
         [](StudioWindow& s) {
             QWidget* page = s.w->findChild<AiConnectionWiring*>("aiConnectionWiring")->openAiSettings();
             retype(page, "aiLocalModel");
             click(page, "aiLocalSave");
         },
         "providers/local/model"},
        {"context length in AI settings", [](StudioWindow& s) { elsewhere(s, [](P& p) { p.local.contextTokens = 16384; }); },
         [](StudioWindow& s) {
             QWidget* page = s.w->findChild<AiConnectionWiring*>("aiConnectionWiring")->openAiSettings();
             typeNumber(page, "aiLocalContext", "8192", /*enter=*/false);
             click(page, "aiLocalSave");
         },
         "providers/local/contextTokens"},
        {"studio request limit", [](StudioWindow& s) { elsewhereStudio(s, [](W& p) { p.budgetMaxRequests = 90; }); },
         [](StudioWindow& s) { typeNumber(studio(s), "studioMaxRequests", "3"); }, "studio/budgetMaxRequests"},
        {"studio token limit", [](StudioWindow& s) { elsewhereStudio(s, [](W& p) { p.budgetMaxTotalTokens = 90000; }); },
         [](StudioWindow& s) { typeNumber(studio(s), "studioMaxTokens", "8"); }, "studio/budgetMaxTotalTokens"},
        {"studio cost limit", [](StudioWindow& s) { elsewhereStudio(s, [](W& p) { p.budgetMaxCost = 90; }); },
         [](StudioWindow& s) { typeNumber(studio(s), "studioMaxCost", "2"); }, "studio/budgetMaxCost"},
        // MG-4173: no transcripts exist, so nothing is asked.
        {"transcripts", [](StudioWindow& s) { putElsewhere(s, "studio/transcriptRetentionDays", 90); },
         [](StudioWindow& s) { typeNumber(studio(s), "studioRetention", "7"); }, "studio/transcriptRetentionDays"},
    };
    return all;
}
void addAgainRows() {
    QTest::addColumn<int>("row");
    for (std::size_t i = 0; i < againPresses().size(); ++i) QTest::newRow(againPresses()[i].name) << int(i);
}

QStringList hostsOf(const qt::NetworkSettings& n) {
    QStringList out;
    for (const auto& e : n.allowlist) out << e.host;
    out.sort();
    return out;
}
QStringList serversOf(const qt::NetworkSettings& n) {
    QStringList out;
    for (const auto& p : n.localProfiles) out << p.host;
    out.sort();
    return out;
}
void selectRow(QListWidget* list, const QString& host) {
    for (int i = 0; i < list->count(); ++i)
        if (list->item(i)->text().startsWith(host + ":")) return list->setCurrentRow(i);
    QFAIL(qPrintable("not in the list: " + host));
}
}  // namespace

class TestMg4318SettingsKeepNewer : public QObject {
    Q_OBJECT
private slots:
    void aiSettingsKeepNewer_data() { addRows(aiSettingsPresses()); }
    void aiSettingsKeepNewer();
    void localSaveChangedFieldOnly();
    void detectedLimitMustFit();
    void modelsPanelKeepsNewer_data() { addRows(modelsPresses()); }
    void modelsPanelKeepsNewer();
    void hostListsKeepNewer();
    void modelForTheProviderShown();
    void newerAccountUsed();
    void localValuesSurviveTyping();
    void parametersShownInModelsPanel();
    void parametersKeepNewer_data();
    void parametersKeepNewer();
    void resetSetsAllLimits();
    void parametersOfAnotherProvider_data();
    void parametersOfAnotherProvider();
    void providerStudioKeepsNewer_data() { addRows(studioPresses()); }
    void providerStudioKeepsNewer();
    void lastPressWins();
    void otherPressKeepsRetention();
    void appliedPricesAsAWhole();
    void typedPricesStay();
    void detectAsksFirst();
    void receiverFollowsTheProvider();
    void typedModelThenReplaceKey();
    void localAddressFollows();
    void providerChosenAgain_data();
    void providerChosenAgain();
    void typedAgainIsStored_data() { addAgainRows(); }
    void typedAgainIsStored();
    void passingThroughStoresNothing();
    void parametersTypedAgain();
};

// AI settings is open; in the Models panel the person lowers two limits and types another model. Then a save in AI settings.
void TestMg4318SettingsKeepNewer::aiSettingsKeepNewer() {
    QFETCH(int, row);
    const Press& p = aiSettingsPresses()[std::size_t(row)];
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    QVERIFY(aiSettings(s));
    set(s.w->models(), "providerMaxRequests", 5);
    set(s.w->models(), "providerMaxTokens", 600);
    type(s.w->models(), "providerModel", "claude-newer-model");
    const Stored before = snapshot(s);
    p.press(s);
    QCOMPARE(changed(before, snapshot(s)), p.settings);
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 5);
    QCOMPARE(s.stored().limits.maxOutputTokens, 600);
    QCOMPARE(s.stored().claudeModel, QString("claude-newer-model"));
    modelsShowStoredLimits(s);
    nothingSentNoKey(s);
}

// Save local connection stores the address the person changed; the model another program stored stays, and the page shows it. A
// pinned model that is typed and not saved yet stays in its field.
void TestMg4318SettingsKeepNewer::localSaveChangedFieldOnly() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    auto* page = aiSettings(s);
    QVERIFY(page);
    in<QLineEdit>(page, "aiClaudePinnedModel")->setText("claude-not-saved-yet");
    elsewhere(s, [](qt::ProviderSettings& p) {
        p.localModel = "local-elsewhere";
        p.limits.maxRequestsPerSession = 5;
    });
    const Stored before = snapshot(s);
    in<QLineEdit>(page, "aiLocalEndpoint")->setText("http://127.0.0.1:5678/v1");
    click(page, "aiLocalSave");
    QCOMPARE(changed(before, snapshot(s)), QStringList{"providers/local/endpoint"});
    QCOMPARE(in<QLineEdit>(page, "aiLocalModel")->text(), QString("local-elsewhere"));
    QCOMPARE(in<QLineEdit>(page, "aiLocalEndpoint")->text(), QString("http://127.0.0.1:5678/v1"));
    QCOMPARE(in<QLineEdit>(page, "aiClaudePinnedModel")->text(), QString("claude-not-saved-yet"));
    nothingSentNoKey(s);
}

// Control: an output limit that does not fit the detected model's context is not kept.
void TestMg4318SettingsKeepNewer::detectedLimitMustFit() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    auto* page = aiSettings(s);
    QVERIFY(page);
    elsewhere(s, [](qt::ProviderSettings& p) { p.limits.maxOutputTokens = 40000; });
    click(page, "aiLocalUseDetected");
    QCOMPARE(s.stored().localModel, QString("local-detected"));
    QCOMPARE(s.stored().limits.maxOutputTokens, 2048);
    QCOMPARE(s.stored().local.contextTokens, 32768);
    nothingSentNoKey(s);
}

// Another program lowers the limits, pins a model and turns the network off. Then one press in the Models panel.
void TestMg4318SettingsKeepNewer::modelsPanelKeepsNewer() {
    QFETCH(int, row);
    const Press& p = modelsPresses()[std::size_t(row)];
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    elsewhere(s, [](qt::ProviderSettings& n) {
        n.limits.maxRequestsPerSession = 5;
        n.limits.maxOutputTokens = 500;
        n.limits.timeoutSeconds = 45;
        n.claudePinnedModel = "claude-pinned-elsewhere";
    });
    elsewhereNetwork(s, [](qt::NetworkSettings& n) { n.mode = qt::NetworkMode::Offline; });
    const Stored before = snapshot(s);
    p.press(s);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(changed(before, snapshot(s)), p.settings);
    modelsShowStoredLimits(s);
    QCOMPARE(in<QComboBox>(s.w->models(), "networkMode")->currentData().toInt(), int(qt::NetworkMode::Offline));
    nothingSentNoKey(s);
}

// Hosts and servers another program stored, and its network mode, stay when the person adds or removes an entry. The entry that
// was selected is removed, although the list has changed. A mode picked here is stored, also the one that is shown already.
void TestMg4318SettingsKeepNewer::hostListsKeepNewer() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    QWidget* page = s.w->models();
    const auto addHost = [&](const QString& host) {
        in<QLineEdit>(page, "customProviderHost")->setText(host);
        click(page, "addCustomProvider");
    };
    const auto addServer = [&](const QString& host) {
        in<QLineEdit>(page, "localProfileHost")->setText(host);
        click(page, "addLocalProfile");
    };
    const auto newer = [&](const QString& host, const QString& server) {
        elsewhereNetwork(s, [&](qt::NetworkSettings& n) {
            n.mode = qt::NetworkMode::Offline;
            n.allowlist.insert(n.allowlist.begin(), qt::AllowlistEntry{host, 443, "elsewhere", false});
            n.localProfiles.insert(n.localProfiles.begin(), qt::LocalProfile{server, 1234, "elsewhere"});
        });
    };
    addHost("llm-first.example.org");
    addServer("192.168.1.20");
    QCOMPARE(hostsOf(storedNetwork(s)), QStringList{"llm-first.example.org"});
    QCOMPARE(serversOf(storedNetwork(s)), QStringList{"192.168.1.20"});

    newer("llm-newer.example.org", "192.168.1.30");
    Stored before = snapshot(s);
    addHost("llm-added.example.org");
    QCOMPARE(changed(before, snapshot(s)), QStringList{"network/allowlist"});
    QCOMPARE(hostsOf(storedNetwork(s)), (QStringList{"llm-added.example.org", "llm-first.example.org", "llm-newer.example.org"}));
    QCOMPARE(in<QComboBox>(page, "networkMode")->currentData().toInt(), int(qt::NetworkMode::Offline));
    before = snapshot(s);
    addServer("192.168.1.40");
    QCOMPARE(changed(before, snapshot(s)), QStringList{"network/localProfiles"});
    QCOMPARE(serversOf(storedNetwork(s)), (QStringList{"192.168.1.20", "192.168.1.30", "192.168.1.40"}));

    selectRow(in<QListWidget>(page, "providerAllowlist"), "llm-first.example.org");
    selectRow(in<QListWidget>(page, "localProfiles"), "192.168.1.20");
    if (QTest::currentTestFailed()) return;
    newer("llm-second.example.org", "192.168.1.50");
    click(page, "removeProvider");
    click(page, "removeLocalProfile");
    QCOMPARE(hostsOf(storedNetwork(s)), (QStringList{"llm-added.example.org", "llm-newer.example.org", "llm-second.example.org"}));
    QCOMPARE(serversOf(storedNetwork(s)), (QStringList{"192.168.1.30", "192.168.1.40", "192.168.1.50"}));

    newer("llm-third.example.org", "192.168.1.60");
    elsewhereNetwork(s, [](qt::NetworkSettings& n) { n.mode = qt::NetworkMode::ApprovedRemote; });
    before = snapshot(s);
    auto* mode = in<QComboBox>(page, "networkMode");
    emit mode->activated(mode->currentIndex());  // picks the entry that is shown: Offline
    QCOMPARE(storedNetwork(s).mode, qt::NetworkMode::Offline);
    QCOMPARE(changed(before, snapshot(s)), QStringList{"network/mode"});
    nothingSentNoKey(s);
}

// Another program chose the local server while the panel shows Claude. A Claude model typed here is stored for Claude.
void TestMg4318SettingsKeepNewer::modelForTheProviderShown() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    elsewhere(s, [](qt::ProviderSettings& p) {
        p.provider = qt::ProviderChoice::LocalCompatible;
        p.localModel = "local-elsewhere";
    });
    Stored before = snapshot(s);
    type(s.w->models(), "providerModel", "claude-typed-model");
    QCOMPARE(changed(before, snapshot(s)), QStringList{"providers/claude/model"});
    QCOMPARE(in<QComboBox>(s.w->models(), "providerKind")->currentData().toInt(), int(qt::ProviderChoice::LocalCompatible));
    QCOMPARE(in<QLineEdit>(s.w->models(), "providerModel")->text(), QString("local-elsewhere"));
    // And the other way round, with an address.
    elsewhere(s, [](qt::ProviderSettings& p) { p.provider = qt::ProviderChoice::Claude; });
    before = snapshot(s);
    type(s.w->models(), "providerEndpoint", "http://127.0.0.1:5678/v1");
    QCOMPARE(changed(before, snapshot(s)), QStringList{"providers/local/endpoint"});
    nothingSentNoKey(s);
}

// The account and the key file another program chose are stored and used after a change of something else.
void TestMg4318SettingsKeepNewer::newerAccountUsed() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.w->models()->activeAccountEmail(), kAna);
    elsewhere(s, [](qt::ProviderSettings& p) { p.selectedAccount = kBob; });
    toggle(s.w->models(), "providerStreaming");
    QCOMPARE(s.stored().selectedAccount, kBob);
    QCOMPARE(s.w->models()->activeAccountEmail(), kBob);
    const QString other = s.d.filePath("other-accounts.txt");
    {
        QFile f(other);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write((kBob + "\n" + keyOf(kBob) + "\n").toLatin1());
    }
    elsewhere(s, [&](qt::ProviderSettings& p) { p.keyFilePath = other; });
    toggle(s.w->models(), "providerCachePrompts");
    QCOMPARE(s.stored().keyFilePath, other);
    QCOMPARE(int(s.w->models()->accountPool()->size()), 1);
    QCOMPARE(s.w->models()->activeAccountEmail(), kBob);
    nothingSentNoKey(s);
}

// Control: an output limit that is too large for the local model for a moment does not lose the local model's values.
void TestMg4318SettingsKeepNewer::localValuesSurviveTyping() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    elsewhere(s, [](qt::ProviderSettings& p) {
        p.local.contextTokens = 8192;
        p.local.timeoutSeconds = 300;
    });
    s.w->models()->reloadProviderSettings();  // as after a detected model was used
    set(s.w->models(), "providerMaxTokens", 12000);
    set(s.w->models(), "providerMaxTokens", 1200);
    QCOMPARE(s.stored().limits.maxOutputTokens, 1200);
    QCOMPARE(s.stored().local.contextTokens, 8192);
    QCOMPARE(s.stored().local.timeoutSeconds, 300);
    nothingSentNoKey(s);
}

// A limit lowered in the provider parameters is shown in the Models panel, and stays when something else is changed there.
void TestMg4318SettingsKeepNewer::parametersShownInModelsPanel() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    auto* page = parameters(s);
    QVERIFY(page);
    QCOMPARE(shown(s.w->models(), "providerMaxRequests"), 50);
    set(page, "paramsEdit_max_requests_per_session", 5);
    click(page, "paramsApply");
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 5);
    modelsShowStoredLimits(s);
    if (QTest::currentTestFailed()) return;
    toggle(s.w->models(), "providerStreaming");
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 5);
    click(page, "paramsReset");
    modelsShowStoredLimits(s);
    nothingSentNoKey(s);
}

void TestMg4318SettingsKeepNewer::parametersKeepNewer_data() {
    QTest::addColumn<bool>("inModelsPanel");
    QTest::newRow("lowered in the Connect window's parameters") << false;
    QTest::newRow("lowered in the Models panel") << true;
}

// The parameters are open while the requests per session are lowered elsewhere. Then only the effort is changed and applied.
void TestMg4318SettingsKeepNewer::parametersKeepNewer() {
    QFETCH(bool, inModelsPanel);
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    auto* page = parameters(s);
    QVERIFY(page);
    if (inModelsPanel) {
        set(s.w->models(), "providerMaxRequests", 5);
    } else {
        std::unique_ptr<ConnectClaudeDialog> connectWindow(findStudioAiConnection(s.w.get())->createConnectDialog(s.w.get()));
        QVERIFY(connectWindow->parametersPanel());
        set(connectWindow->parametersPanel(), "paramsEdit_max_requests_per_session", 5);
        click(connectWindow->parametersPanel(), "paramsApply");
        modelsShowStoredLimits(s);
    }
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 5);
    chooseEffort(page, "high");
    click(page, "paramsApply");
    QCOMPARE(s.stored().claudeEffort, QString("high"));
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 5);
    // A parameter keeps the parameter; a limit of the Models panel does not become one.
    QCOMPARE(storedParameters(s).maxRequestsPerSession.value_or(-1), inModelsPanel ? -1 : 5);
    QCOMPARE(shown(page, "paramsEdit_max_requests_per_session"), inModelsPanel ? 50 : 5);
    nothingSentNoKey(s);
}

// Control: Reset to automatic is about all parameters, the limits too.
void TestMg4318SettingsKeepNewer::resetSetsAllLimits() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    auto* page = parameters(s);
    QVERIFY(page);
    set(s.w->models(), "providerMaxRequests", 5);
    set(s.w->models(), "providerMaxTokens", 700);
    click(page, "paramsReset");
    QCOMPARE(s.stored().limits.maxRequestsPerSession, ai::kClaudeDefaultMaxRequestsPerSession);
    QCOMPARE(s.stored().limits.maxOutputTokens, ai::kClaudeDefaultRequestOutputTokens);
    QVERIFY(storedParameters(s).empty());
    nothingSentNoKey(s);
}

void TestMg4318SettingsKeepNewer::parametersOfAnotherProvider_data() {
    QTest::addColumn<int>("chosen");
    QTest::newRow("offline") << int(qt::ProviderChoice::Offline);
    QTest::newRow("local server") << int(qt::ProviderChoice::LocalCompatible);
}

// The provider parameters are the ones of Claude. While another provider is chosen, Apply and Reset keep the three limits of the Models
// panel; once Claude is chosen, the same presses set them (FR-004). Planted (spec-handover planted-4318-limits-of-another-provider.patch):
// the limits are written whichever provider is chosen.
void TestMg4318SettingsKeepNewer::parametersOfAnotherProvider() {
    QFETCH(int, chosen);
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    auto* page = parameters(s);
    QVERIFY(page);
    auto* provider = in<QComboBox>(s.w->models(), "providerKind");
    const auto limitsAre = [&s](int requests, int tokens, int timeout) {
        const auto l = s.stored().limits;
        QCOMPARE(l.maxRequestsPerSession, requests);
        QCOMPARE(l.maxOutputTokens, tokens);
        QCOMPARE(l.timeoutSeconds, timeout);
        modelsShowStoredLimits(s);
    };
    const auto applyLower = [&] {
        set(page, "paramsEdit_max_requests_per_session", 5);
        set(page, "paramsEdit_request_output_tokens", 700);
        set(page, "paramsEdit_timeout_seconds", 40);
        click(page, "paramsApply");
        QCOMPARE(storedParameters(s).maxRequestsPerSession.value_or(-1), 5);  // the parameters themselves are stored
    };
    provider->setCurrentIndex(provider->findData(chosen));
    QCOMPARE(int(s.stored().provider), chosen);
    set(s.w->models(), "providerMaxRequests", 30);
    set(s.w->models(), "providerMaxTokens", 1500);
    set(s.w->models(), "providerTimeout", 90);
    applyLower();
    if (QTest::currentTestFailed()) return;
    limitsAre(30, 1500, 90);
    if (QTest::currentTestFailed()) return;
    click(page, "paramsReset");
    QVERIFY(storedParameters(s).empty());
    limitsAre(30, 1500, 90);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(int(s.stored().provider), chosen);

    provider->setCurrentIndex(provider->findData(int(qt::ProviderChoice::Claude)));
    limitsAre(30, 1500, 90);  // choosing the provider changes no limit
    if (QTest::currentTestFailed()) return;
    applyLower();
    if (QTest::currentTestFailed()) return;
    limitsAre(5, 700, 40);
    if (QTest::currentTestFailed()) return;
    click(page, "paramsReset");
    QCOMPARE(s.stored().limits.maxRequestsPerSession, ai::kClaudeDefaultMaxRequestsPerSession);
    QCOMPARE(s.stored().limits.maxOutputTokens, ai::kClaudeDefaultRequestOutputTokens);
    modelsShowStoredLimits(s);
    nothingSentNoKey(s);
}

// Another program lowers the three limits of the Provider studio. Then one press there.
void TestMg4318SettingsKeepNewer::providerStudioKeepsNewer() {
    QFETCH(int, row);
    const Press& p = studioPresses()[std::size_t(row)];
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    elsewhereStudio(s, [](qt::StudioProviderPrefs& n) {
        n.budgetMaxRequests = 3;
        n.budgetMaxTotalTokens = 1000;
        n.budgetMaxCost = 0.5;
    });
    const Stored before = snapshot(s);
    p.press(s);
    QCOMPARE(changed(before, snapshot(s)), p.settings);
    const auto now = storedStudio(s);
    QCOMPARE(shown(s.w->providerStudio(), "studioMaxRequests"), now.budgetMaxRequests);
    QCOMPARE(qint64(shown(s.w->providerStudio(), "studioMaxTokens")), now.budgetMaxTotalTokens);
    QCOMPARE(in<QDoubleSpinBox>(s.w->providerStudio(), "studioMaxCost")->value(), now.budgetMaxCost);
    nothingSentNoKey(s);
}

// Control: the same setting changed in two places. The later press is stored.
void TestMg4318SettingsKeepNewer::lastPressWins() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    auto* page = aiSettings(s);
    QVERIFY(page);
    elsewhere(s, [](qt::ProviderSettings& p) {
        p.claudePinnedModel = "claude-pinned-elsewhere";
        p.limits.maxRequestsPerSession = 5;
    });
    elsewhereStudio(s, [](qt::StudioProviderPrefs& p) { p.budgetMaxCost = 0.5; });
    type(page, "aiClaudePinnedModel", "claude-pinned-here");
    QCOMPARE(s.stored().claudePinnedModel, QString("claude-pinned-here"));
    set(s.w->models(), "providerMaxRequests", 20);
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 20);
    in<QDoubleSpinBox>(s.w->providerStudio(), "studioMaxCost")->setValue(0.75);
    QCOMPARE(storedStudio(s).budgetMaxCost, 0.75);
    nothingSentNoKey(s);
}

// Control: only the retention control stores the retention. One stored by another program stays, and so does one that cannot be
// read: it is never turned into "off", which would delete transcripts.
void TestMg4318SettingsKeepNewer::otherPressKeepsRetention() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    elsewhereStudio(s, [](qt::StudioProviderPrefs& p) { p.transcriptRetentionDays = 30; });
    toggle(s.w->providerStudio(), "studioShareTitle");
    QCOMPARE(storedStudio(s).transcriptRetentionDays, 30);
    QCOMPARE(shown(s.w->providerStudio(), "studioRetention"), 30);
    {
        QSettings file(s.ini(), QSettings::IniFormat);
        file.setValue("studio/transcriptRetentionDays", "seven");
        file.sync();
    }
    const Stored before = snapshot(s);
    toggle(s.w->providerStudio(), "studioShareTracks");
    QCOMPARE(changed(before, snapshot(s)), QStringList{"studio/shareTrackNames"});
    QCOMPARE(snapshot(s)["studio/transcriptRetentionDays"], QString("seven"));
    nothingSentNoKey(s);
}

// Control: another program stored other prices. The row applied here is stored as the page shows it, and the limits stay.
void TestMg4318SettingsKeepNewer::appliedPricesAsAWhole() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    elsewhereStudio(s, [](qt::StudioProviderPrefs& p) {
        p.priceModel = "other-model";
        p.inputPerMTok = 1.0;
        p.outputPerMTok = 2.0;
        p.cacheWritePerMTok = 1.5;
        p.cacheReadPerMTok = 0.5;
        p.currency = "EUR";
        p.budgetMaxCost = 0.5;
    });
    in<QLineEdit>(s.w->providerStudio(), "studioInputPrice")->setText("4");
    click(s.w->providerStudio(), "studioApplyPrices");
    const auto now = storedStudio(s);
    QCOMPARE(now.priceModel, QString(kStudioModel));
    QCOMPARE(now.inputPerMTok.value_or(-1), 4.0);
    QCOMPARE(now.outputPerMTok.value_or(-1), 15.0);
    QVERIFY(!now.cacheWritePerMTok.has_value() && !now.cacheReadPerMTok.has_value());
    QCOMPARE(now.currency, QString("USD"));
    QCOMPARE(now.budgetMaxCost, 0.5);
    nothingSentNoKey(s);
}

// Prices that are typed and not applied stay when something else is pressed, here or in the Models panel. They are not used, and
// the page says so. A refused price stores nothing and stays in its field.
void TestMg4318SettingsKeepNewer::typedPricesStay() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    QWidget* page = s.w->providerStudio();
    auto* input = in<QLineEdit>(page, "studioInputPrice");
    auto* output = in<QLineEdit>(page, "studioOutputPrice");
    auto* note = page->findChild<QLabel*>("studioPricesNote");
    QVERIFY2(note, "the page has no line for prices that are not applied");
    QVERIFY(note->isHidden());
    input->setText("4");
    QVERIFY(!note->isHidden());
    toggle(page, "studioShareTitle");
    QCOMPARE(input->text(), QString("4"));
    elsewhereStudio(s, [](qt::StudioProviderPrefs& p) { p.outputPerMTok = 20.0; });
    set(page, "studioMaxRequests", 4);
    set(s.w->models(), "providerMaxRequests", 20);
    QCOMPARE(input->text(), QString("4"));
    QCOMPARE(output->text(), QString("15"));  // the row stays as one piece
    QCOMPARE(storedStudio(s).inputPerMTok.value_or(-1), 3.0);
    QCOMPARE(s.w->providerStudio()->prefs().inputPerMTok.value_or(-1), 3.0);
    QVERIFY(!note->isHidden());
    QVERIFY2(note->text().contains("not applied"), qPrintable(note->text()));

    click(page, "studioApplyPrices");
    QCOMPARE(storedStudio(s).inputPerMTok.value_or(-1), 4.0);
    QCOMPARE(storedStudio(s).outputPerMTok.value_or(-1), 15.0);
    QVERIFY(note->isHidden());

    const Stored before = snapshot(s);
    input->setText("5");
    in<QLineEdit>(page, "studioCacheReadPrice")->setText("cheap");
    click(page, "studioApplyPrices");
    QCOMPARE(changed(before, snapshot(s)), QStringList());
    QCOMPARE(input->text(), QString("5"));
    QCOMPARE(in<QLineEdit>(page, "studioCacheReadPrice")->text(), QString("cheap"));
    QVERIFY(!note->isHidden());
    QVERIFY(in<QLabel>(page, "studioCost")->text().startsWith("Rejected"));
    nothingSentNoKey(s);
}

// The person ticks "Ask before contacting model servers on this computer" in the Models panel while AI settings is open. Detect
// then contacts nothing. With that consent asked for, the real detection runs: it stops before any contact.
void TestMg4318SettingsKeepNewer::detectAsksFirst() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    auto* wiring = s.w->findChild<AiConnectionWiring*>("aiConnectionWiring");
    QVERIFY(wiring);
    auto runs = std::make_shared<std::atomic<int>>(0);
    auto contacts = std::make_shared<std::atomic<int>>(0);
    wiring->setDetectRunner([runs, contacts](const qt::LocalDetectOptions& o, const std::atomic<bool>& cancel) {
        ++*runs;
        if (o.consentPolicy.loopback == ai::LoopbackConsent::Require) return qt::detectLocalModels(o, cancel);
        ++*contacts;
        return scriptedModel(o, cancel);
    });
    auto* page = wiring->openAiSettings();
    QVERIFY(page);
    QTRY_VERIFY_WITH_TIMEOUT(in<QPushButton>(page, "aiLocalUseDetected")->isEnabled(), 20000);
    toggle(s.w->models(), "loopbackConsentRequired");
    QCOMPARE(int(s.stored().loopbackConsent), int(ai::LoopbackConsent::Require));
    const int runsBefore = runs->load(), contactsBefore = contacts->load();
    click(page, "aiLocalDetect");
    QTRY_COMPARE_WITH_TIMEOUT(page->localStatus(), qt::detectStateText(qt::DetectState::ConsentRequired), 20000);
    QCOMPARE(runs->load(), runsBefore + 1);
    QCOMPARE(contacts->load(), contactsBefore);
    QVERIFY(!in<QPushButton>(page, "aiLocalUseDetected")->isEnabled());
    nothingSentNoKey(s);
}

// "What is sent and to whom" names the receiver in use at once after a change in the Models panel.
void TestMg4318SettingsKeepNewer::receiverFollowsTheProvider() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    auto* page = aiSettings(s);
    QVERIFY(page);
    auto* provider = in<QComboBox>(s.w->models(), "providerKind");
    QVERIFY2(page->privacyText().contains(kStudioModel), qPrintable(page->privacyText()));
    provider->setCurrentIndex(provider->findData(int(qt::ProviderChoice::Offline)));
    QVERIFY2(page->privacyText().contains("Nothing is sent"), qPrintable(page->privacyText()));
    // MG-4438: no provider is chosen, but Claude Code and a batch from the command line can still send.
    QVERIFY2(page->privacyText().contains("This page does not cover Claude Code or a song batch that was started from the command line; both send to "
                                          "Anthropic."), qPrintable(page->privacyText()));
    QVERIFY2(!page->privacyText().contains("nothing leaves this computer"), qPrintable(page->privacyText()));
    provider->setCurrentIndex(provider->findData(int(qt::ProviderChoice::LocalCompatible)));
    type(s.w->models(), "providerModel", "local-typed-model");
    QVERIFY2(page->privacyText().contains("local-typed-model"), qPrintable(page->privacyText()));
    nothingSentNoKey(s);
}

// A pasted key, then a model id is typed, then Replace key is pressed with the mouse: leaving the field stores the model, the press
// stores the key, and both messages can be read. A model id that is not valid is refused, with the reason still on the page.
void TestMg4318SettingsKeepNewer::typedModelThenReplaceKey() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    auto* page = aiSettings(s);
    QVERIFY(page);
    set(s.w->models(), "providerMaxRequests", 5);
    page->window()->show();
    page->window()->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(page->window()));
    auto* key = in<QLineEdit>(page, "aiKeyInput");
    auto* pin = in<QLineEdit>(page, "aiClaudePinnedModel");
    const auto pasteTypePress = [&](const QString& model) {
        key->setFocus();
        QTest::keyClicks(key, keyOf(kPasted));
        pin->setFocus();
        pin->selectAll();
        QTest::keyClicks(pin, model);
#ifdef Q_OS_MACOS
        QTest::keyClick(pin, Qt::Key_Tab);  // a press does not take the focus there
#endif
        QTest::mouseClick(in<QPushButton>(page, "aiKeyReplace"), Qt::LeftButton);
    };
    const QString target = QString::fromLatin1(qt::kClaudeCredentialTarget);
    pasteTypePress("claude-typed-pin");
    QCOMPARE(s.stored().claudePinnedModel, QString("claude-typed-pin"));
    QVERIFY2(s.keys->items[target] == keyOf(kPasted), "the pasted key is not the stored one");
    QCOMPARE(s.stored().selectedAccount, kCredentialManager);
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 5);
    auto* said = page->findChild<QLabel*>("aiPinnedModelStatus");
    QVERIFY2(said, "the page has no line for the pinned model");
    QVERIFY2(said->text().contains("claude-typed-pin"), qPrintable(said->text()));
    QVERIFY2(page->keyStatus().startsWith("The new key is stored"), qPrintable(page->keyStatus()));

    s.keys->items[target] = keyOf(kStored);
    pasteTypePress("not a model id");
    QCOMPARE(s.stored().claudePinnedModel, QString("claude-typed-pin"));
    QVERIFY2(s.keys->items[target] == keyOf(kPasted), "the pasted key is not the stored one");
    QVERIFY2(said->text().startsWith("The pinned model was not changed"), qPrintable(said->text()));
    QVERIFY2(page->keyStatus().startsWith("The new key is stored"), qPrintable(page->keyStatus()));
    nothingSentNoKey(s);
}

// "Test connection" and local planning use the stored local address and model after each step in AI settings, and none after the
// removal; also when another program made the local server the provider.
void TestMg4318SettingsKeepNewer::localAddressFollows() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    auto* models = s.w->models();
    QVERIFY(!models->approvedLlm().has_value());  // Claude is in use
    elsewhere(s, [](qt::ProviderSettings& p) { p.provider = qt::ProviderChoice::LocalCompatible; });
    toggle(models, "loopbackConsentRequired");
    QVERIFY2(models->approvedLlm().has_value(), qPrintable(models->llmGateReason()));
    QCOMPARE(models->approvedLlm()->baseUrl, s.stored().localEndpoint);

    auto* page = aiSettings(s);
    QVERIFY(page);
    in<QLineEdit>(page, "aiLocalEndpoint")->setText("http://127.0.0.1:5677/v1");
    in<QLineEdit>(page, "aiLocalModel")->setText("local-saved");
    click(page, "aiLocalSave");
    QVERIFY2(models->approvedLlm().has_value(), qPrintable(models->llmGateReason()));
    QCOMPARE(models->approvedLlm()->baseUrl, QString("http://127.0.0.1:5677/v1"));
    QCOMPARE(models->approvedLlm()->model, QString("local-saved"));

    click(page, "aiLocalUseDetected");
    QVERIFY2(models->approvedLlm().has_value(), qPrintable(models->llmGateReason()));
    QCOMPARE(models->approvedLlm()->baseUrl, QString("http://127.0.0.1:5678/v1"));
    QCOMPARE(models->approvedLlm()->model, QString("local-detected"));

    click(page, "aiLocalRemove");
    QVERIFY(!models->approvedLlm().has_value());
    QVERIFY2(models->endpointStatus().startsWith("No endpoint configured"), qPrintable(models->endpointStatus()));
    nothingSentNoKey(s);
}

void TestMg4318SettingsKeepNewer::providerChosenAgain_data() {
    QTest::addColumn<bool>("inProviderStudio");
    QTest::newRow("Models panel") << false;
    QTest::newRow("Provider studio") << true;
}

// The page shows Offline, another program chooses Claude. The person chooses Offline again: it is stored.
void TestMg4318SettingsKeepNewer::providerChosenAgain() {
    QFETCH(bool, inProviderStudio);
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    QWidget* page = inProviderStudio ? static_cast<QWidget*>(s.w->providerStudio()) : s.w->models();
    const char* list = inProviderStudio ? "studioMode" : "providerKind";
    auto* box = in<QComboBox>(page, list);
    box->setCurrentIndex(box->findData(inProviderStudio ? int(ProviderStudio::Mode::Offline) : int(qt::ProviderChoice::Offline)));
    QCOMPARE(int(s.stored().provider), int(qt::ProviderChoice::Offline));
    elsewhere(s, [](qt::ProviderSettings& p) { p.provider = qt::ProviderChoice::Claude; });
    const Stored before = snapshot(s);
    chooseAgain(page, list);
    QCOMPARE(int(s.stored().provider), int(qt::ProviderChoice::Offline));
    QCOMPARE(changed(before, snapshot(s)), QStringList{"providers/kind"});
    QCOMPARE(in<QComboBox>(s.w->models(), "providerKind")->currentData().toInt(), int(qt::ProviderChoice::Offline));
    nothingSentNoKey(s);
}

// Every page shows a value, another program stores a different one, and the person types the shown value once more: it is stored,
// and nothing else changes.
void TestMg4318SettingsKeepNewer::typedAgainIsStored() {
    QFETCH(int, row);
    const Again& a = againPresses()[std::size_t(row)];
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    // Values of one digit: a longer number is a different one while it is typed, and is stored for that reason alone.
    set(s.w->models(), "providerMaxRequests", 5);
    set(s.w->models(), "providerMaxTokens", 6);
    set(s.w->models(), "providerTimeout", 7);
    type(s.w->models(), "providerEndpoint", "https://api.anthropic.com");
    type(s.w->models(), "claudeWorkspaceId", "wrkspc_01TestTestTestTestTest");
    set(s.w->providerStudio(), "studioMaxRequests", 3);
    set(s.w->providerStudio(), "studioMaxTokens", 8);
    in<QDoubleSpinBox>(s.w->providerStudio(), "studioMaxCost")->setValue(2);
    set(s.w->providerStudio(), "studioRetention", 7);
    auto* ai = aiSettings(s);
    QVERIFY(ai);
    type(ai, "aiClaudePinnedModel", "claude-test-pin");
    set(ai, "aiLocalContext", 8192);
    click(ai, "aiLocalSave");
    const Stored shownBefore = snapshot(s);
    QVERIFY2(shownBefore.count(a.key), a.key);
    a.elsewhere(s);
    const Stored before = snapshot(s);
    QCOMPARE(changed(shownBefore, before), QStringList{a.key});
    a.press(s);
    const Stored after = snapshot(s);
    QCOMPARE(after.at(a.key), shownBefore.at(a.key));
    QCOMPARE(changed(shownBefore, after), QStringList());
    nothingSentNoKey(s);
}

// Control: the person leaves the fields without typing, or empties a limit and leaves it. What another program stored stays.
void TestMg4318SettingsKeepNewer::passingThroughStoresNothing() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    elsewhere(s, [](qt::ProviderSettings& p) {
        p.limits.maxRequestsPerSession = 5;
        p.claudeModel = "claude-elsewhere";
    });
    elsewhereStudio(s, [](qt::StudioProviderPrefs& p) { p.budgetMaxRequests = 3; });
    const Stored before = snapshot(s);
    emit in<QLineEdit>(s.w->models(), "providerModel")->editingFinished();
    emit in<QSpinBox>(s.w->models(), "providerMaxRequests")->editingFinished();
    emit in<QSpinBox>(s.w->providerStudio(), "studioMaxRequests")->editingFinished();
    auto* limit = in<QSpinBox>(s.w->models(), "providerMaxRequests");
    limit->selectAll();
    QTest::keyClick(limit, Qt::Key_Delete);
    emit limit->editingFinished();
    QCOMPARE(changed(before, snapshot(s)), QStringList());
    nothingSentNoKey(s);
}

// The parameters show 5 requests per session and low effort; the parameters of the Connect window raise both. The person types 5 and
// chooses low once more and presses Apply: both are stored.
void TestMg4318SettingsKeepNewer::parametersTypedAgain() {
    StudioWindow s;
    openStudio(s);
    if (QTest::currentTestFailed()) return;
    auto* page = parameters(s);
    QVERIFY(page);
    set(page, "paramsEdit_max_requests_per_session", 5);
    chooseEffort(page, "low");
    click(page, "paramsApply");
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 5);
    std::unique_ptr<ConnectClaudeDialog> connectWindow(findStudioAiConnection(s.w.get())->createConnectDialog(s.w.get()));
    QVERIFY(connectWindow->parametersPanel());
    set(connectWindow->parametersPanel(), "paramsEdit_max_requests_per_session", 90);
    chooseEffort(connectWindow->parametersPanel(), "high");
    click(connectWindow->parametersPanel(), "paramsApply");
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 90);
    QCOMPARE(s.stored().claudeEffort, QString("high"));
    QCOMPARE(shown(page, "paramsEdit_max_requests_per_session"), 5);
    typeNumber(page, "paramsEdit_max_requests_per_session", "5", /*enter=*/false);
    chooseAgain(page, "paramsEdit_effort");
    click(page, "paramsApply");
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 5);
    QCOMPARE(storedParameters(s).maxRequestsPerSession.value_or(-1), 5);
    QCOMPARE(s.stored().claudeEffort, QString("low"));
    nothingSentNoKey(s);
}

MG_QTEST_MAIN(test_mg4318_settings_keep_newer, TestMg4318SettingsKeepNewer)
#include "test_mg4318_settings_keep_newer.moc"
