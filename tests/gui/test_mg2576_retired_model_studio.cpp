// MG-2576 (T013): the one-step connect residual driven from the studio, not only the decision functions.
//   keptAtConnect  - a connect through the studio's commit port keeps the provider's model list with the settings (T012).
//   reopenAnnounces - a reopened studio announces a saved model that the kept list marks retired, sends nothing, and on
//                    No holds the real next AI step (route, Models panel gate) with connect.saved_model_retired; on Yes the
//                    next step uses the offered model (T010, T011).
//   oldRoute       - settings without a kept list: no question, the next step is not held.
//   entries        - File > Connect AI and the settings AI section's "Connect AI..." give the same steps from
//                    connectFlowSteps, consent first; a found model is offered only on a loopback host (T012).
// Offscreen; synthetic model lists, an in-memory key store and a scripted detection: nothing is sent.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <map>
#include <memory>

#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "connect_claude_dialog.h"
#include "mainwindow.h"
#include "panels.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/connect_reopen.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/transport_counters.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

constexpr const char* kHeld = "connect.saved_model_retired";

class MemoryStore : public qt::CredentialStore {  // never the machine's key store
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

// MOCK model list: one page, scripted; counts calls.
struct ScriptedModels : ai::ClaudeModelsPort {
    std::string body;
    std::atomic<int> calls{0};
    ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        ++calls;
        return {{}, body};
    }
    bool isMock() const override { return true; }
};

ai::ListedClaudeModel listed(const std::string& id, const std::string& line, const std::string& lifecycle, std::int64_t epoch, int index) {
    ai::ListedClaudeModel m;
    m.id = id;
    m.displayName = id;
    m.line = line;
    m.lineKnown = true;
    m.lifecycle = lifecycle;
    m.createdEpoch = epoch;
    m.listIndex = index;
    return m;
}
std::vector<ai::ListedClaudeModel> keptWithRetiredOld() {
    return {listed("claude-opus-new", "opus", "active", 300, 0), listed("claude-sonnet-x", "sonnet", "active", 290, 1),
            listed("claude-opus-old", "opus", "retired", 100, 2)};
}

struct Folder {
    QTemporaryDir dir;
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    std::atomic<int> chains{0};
    int prompts = 0;

    QString settingsFile() const { return dir.filePath("settings.ini"); }
    void save(const qt::ProviderSettings& ps) {
        QSettings s(settingsFile(), QSettings::IniFormat);
        qt::saveProviderSettings(s, ps);
    }
    qt::ProviderSettings load() const {
        QSettings s(settingsFile(), QSettings::IniFormat);
        return qt::loadProviderSettings(s);
    }
    void saveRetired(bool keptList) {
        qt::ProviderSettings ps;
        ps.provider = qt::ProviderChoice::Claude;
        ps.claudeModel = QStringLiteral("claude-opus-old");
        ps.claudeHasKeptList = keptList;
        if (keptList) ps.claudeKeptModels = keptWithRetiredOld();
        save(ps);
        store->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] = QStringLiteral("test-key-not-real-0000-mg2576-check");
    }
    std::unique_ptr<MainWindow> open() {
        MainWindow::Options o;
        o.settingsFile = settingsFile();
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.credentialStore = store;
        auto w = std::make_unique<MainWindow>(o);
        w->setConsentPrompter([this](const qt::ConsentRequest&) { return ++prompts, qt::ConsentScope::None; });
        w->providerFactory().setObserver([this](const qt::ChainRecord&) { ++chains; });
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) return nullptr;
        return w;
    }
};

QMessageBox* retiredQuestion(QWidget* w, int waitMs = 3000) {
    for (int i = 0; i < waitMs / 20; ++i) {
        if (auto* b = w->findChild<QMessageBox*>(QStringLiteral("savedModelRetiredQuestion")); b && b->isVisible()) return b;
        QTest::qWait(20);
    }
    return nullptr;
}

bool sameTransport(const qt::TransportCounters& a, const qt::TransportCounters& b) {
    return a.attempts == b.attempts && a.hostLookups == b.hostLookups && a.networkObjects == b.networkObjects;
}

void closeDialogs() {
    for (QWidget* t : QApplication::topLevelWidgets())
        if (auto* d = qobject_cast<QDialog*>(t); d && d->isVisible()) d->reject();
    for (QWidget* t : QApplication::topLevelWidgets())
        for (auto* d : t->findChildren<QDialog*>())
            if (d->isVisible()) d->reject();
    QTest::qWait(50);
}

}  // namespace

class TestMg2576RetiredModelStudio : public QObject {
    Q_OBJECT
private slots:
    void keptAtConnect();
    void reopenAnnounces();
    void oldRoute();
    void entries();
};

// T012 (data): a connect through the studio's commit port keeps the provider's model list with the saved settings.
void TestMg2576RetiredModelStudio::keptAtConnect() {
    Folder f;
    auto models = std::make_shared<ScriptedModels>();
    models->body = R"({"data":[)"
                   R"({"id":"claude-opus-new","display_name":"Claude Opus New","created_at":"2026-11-01T00:00:00Z","line":"opus","lifecycle":"active","type":"model"},)"
                   R"({"id":"claude-opus-old","display_name":"Claude Opus Old","created_at":"2025-01-01T00:00:00Z","line":"opus","lifecycle":"retired","type":"model"}],)"
                   R"("has_more":false,"first_id":"claude-opus-new","last_id":"claude-opus-old"})";
    auto consent = std::make_shared<qt::ConsentStore>(f.settingsFile());
    qt::StudioConnectCommitPort commit(f.store, consent, f.settingsFile());
    ai::ClaudeConnector connector(*models, commit);
    std::atomic<bool> cancel{false};
    const ai::ConnectResult r = connector.connect("test-key-not-real-0000-mg2576-check", true, cancel);
    QVERIFY2(r.connected, r.statusText.c_str());
    QCOMPARE(r.model.id, std::string("claude-opus-new"));
    const qt::ProviderSettings ps = f.load();
    QVERIFY2(ps.claudeHasKeptList, "the connect did not keep the model list with the settings");
    QCOMPARE(int(ps.claudeKeptModels.size()), 2);
    QCOMPARE(ps.claudeKeptModels[1].id, std::string("claude-opus-old"));
    QCOMPARE(ps.claudeKeptModels[1].lifecycle, std::string("retired"));
    QSettings raw(f.settingsFile(), QSettings::IniFormat);
    QVERIFY(!raw.value("providers/claude/keptModelList").toString().contains("test-key-not-real"));  // never key text
    // The kept list is what the studio's reopen check reads: the connected model is current, nothing is announced.
    QCOMPARE(ai::checkSavedModelOnReopen(qt::savedConnectionOf(ps)).state, ai::ReopenState::Current);
    std::printf("keptAtConnect: kept %d models\n", int(ps.claudeKeptModels.size()));
}

// T010 + T011: the studio announces the retired saved model on reopen, sends nothing, holds the real next step on No and
// uses the offered model on Yes.
void TestMg2576RetiredModelStudio::reopenAnnounces() {
    Folder f;
    f.saveRetired(true);
    const QString announcement = QStringLiteral("The saved Claude model claude-opus-old is retired. Nothing was sent. Use claude-opus-new instead?");
    {
        const auto t0 = qt::transportCounters();
        auto w = f.open();
        QVERIFY(w);
        QMessageBox* q = retiredQuestion(w.get());
        QVERIFY2(q, "no reopen announcement");
        QCOMPARE(q->text(), announcement);
        q->button(QMessageBox::No)->click();
        QTest::qWait(50);
        QCOMPARE(f.load().claudeModel, QStringLiteral("claude-opus-old"));  // declined: unchanged
        StudioAiConnection* c = findStudioAiConnection(w.get());
        QVERIFY(c);
        // The real next AI step: held, nothing asked, no chain built, nothing sent.
        const auto route = c->route(qt::ProviderEntryPoint::StudioComposeClaude, QStringLiteral("an AI song"));
        QVERIFY(!route.provider);
        QVERIFY2(route.unavailable.contains(kHeld), qPrintable(route.unavailable));
        QVERIFY(route.unavailable.startsWith(QStringLiteral("The saved Claude model claude-opus-old is retired. Nothing was sent.")));
        QVERIFY(!c->songConnection().provider);
        QVERIFY(!c->peek(qt::ProviderEntryPoint::StudioComposeClaude).provider);
        QVERIFY(w->models());
        QVERIFY2(w->models()->providerGateReason().contains(kHeld), qPrintable(w->models()->providerGateReason()));
        QCOMPARE(f.prompts, 0);
        QCOMPARE(f.chains.load(), 0);
        QVERIFY(sameTransport(t0, qt::transportCounters()));
        QVERIFY(w->close());
    }
    {
        const auto t0 = qt::transportCounters();
        auto w = f.open();
        QVERIFY(w);
        QMessageBox* q = retiredQuestion(w.get());
        QVERIFY2(q, "no announcement on the second reopen after a No");
        q->button(QMessageBox::Yes)->click();
        QTest::qWait(50);
        QCOMPARE(f.load().claudeModel, QStringLiteral("claude-opus-new"));
        StudioAiConnection* c = findStudioAiConnection(w.get());
        const auto next = c->peek(qt::ProviderEntryPoint::StudioComposeClaude);
        QCOMPARE(next.model, QStringLiteral("claude-opus-new"));
        QVERIFY2(!next.unavailable.contains(kHeld), qPrintable(next.unavailable));
        QVERIFY(!w->models()->providerGateReason().contains(kHeld));
        QVERIFY(sameTransport(t0, qt::transportCounters()));
        QVERIFY(w->close());
    }
    auto w = f.open();  // a current model: nothing more is announced
    QVERIFY(w);
    QVERIFY(!retiredQuestion(w.get(), 500));
}

// FR-002: settings from before MG-2576 (no kept list) take the old route.
void TestMg2576RetiredModelStudio::oldRoute() {
    Folder f;
    f.saveRetired(false);
    auto w = f.open();
    QVERIFY(w);
    QVERIFY(!retiredQuestion(w.get(), 500));
    StudioAiConnection* c = findStudioAiConnection(w.get());
    QVERIFY(!c->peek(qt::ProviderEntryPoint::StudioComposeClaude).unavailable.contains(kHeld));
    QVERIFY(!w->models()->providerGateReason().contains(kHeld));
}

// T012: both entry points run the same connect flow built from connectFlowSteps.
void TestMg2576RetiredModelStudio::entries() {
    for (const bool loopback : {true, false}) {
        Folder f;
        auto w = f.open();
        QVERIFY(w);
        StudioAiConnection* c = findStudioAiConnection(w.get());
        QVERIFY(c);
        auto runner = [loopback](const qt::LocalDetectOptions& o, const std::atomic<bool>&) {  // scripted: no socket
            qt::LocalDetectResult r;
            r.trigger = o.trigger;
            r.state = qt::DetectState::Found;
            qt::LocalModelOffer offer;
            offer.model.id = QStringLiteral("test/mock-local");
            offer.model.displayName = QStringLiteral("Mock Local");
            offer.model.loaded = offer.model.loadedKnown = true;
            offer.model.loadedContextTokens = 32768;
            offer.model.baseUrl = loopback ? QStringLiteral("http://127.0.0.1:1234/v1") : QStringLiteral("http://lmstudio.example.invalid:1234/v1");
            offer.params = qt::deriveLocalParameters(offer.model);
            offer.label = QStringLiteral("Use local model Mock Local");
            r.offer = offer;
            return r;
        };
        c->setDetectRunner(runner);
        auto models = std::make_shared<ScriptedModels>();
        c->setModelsPortFactory([models] { return models; });
        auto* wiring = w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"));
        QVERIFY(wiring);
        wiring->setDetectRunner(runner);
        const std::vector<std::string> expected =
            loopback ? std::vector<std::string>{"consent_statement", "local_offer", "connect"} : std::vector<std::string>{"consent_statement", "connect"};
        // File > Connect AI.
        auto* action = w->findChild<QAction*>(QStringLiteral("actionConnectAi"));
        QVERIFY(action);
        action->trigger();
        QTRY_VERIFY(!c->lastConnectFlow().steps.empty());
        const ai::ConnectFlow fromFile = c->lastConnectFlow();
        QCOMPARE(fromFile.entry, ai::ConnectEntry::FileConnectAi);
        QVERIFY2(fromFile.steps == expected, ai::connectFlowToJson(fromFile).dump().c_str());
        if (loopback) QTRY_VERIFY(w->findChild<LocalModelOfferDialog*>() && w->findChild<LocalModelOfferDialog*>()->isVisible());
        else {
            QTRY_VERIFY(w->findChild<ConnectClaudeDialog*>() && w->findChild<ConnectClaudeDialog*>()->isVisible());
            for (auto* d : w->findChildren<LocalModelOfferDialog*>()) QVERIFY2(!d->isVisible(), "a remote server was offered as local");
        }
        closeDialogs();
        QTest::qWait(100);
        // The settings AI section's button.
        std::unique_ptr<AiSettingsPage> page(wiring->createAiSettingsPage(nullptr));
        auto* button = page->findChild<QPushButton*>(QStringLiteral("aiConnectAi"));
        QVERIFY2(button, "the settings AI section has no Connect AI button");
        QCOMPARE(button->text(), action->text());
        button->click();
        QTRY_VERIFY(c->lastConnectFlow().entry == ai::ConnectEntry::SettingsAiSection);
        const ai::ConnectFlow fromSettings = c->lastConnectFlow();
        QCOMPARE(fromSettings.entry, ai::ConnectEntry::SettingsAiSection);
        QVERIFY(fromSettings.steps == fromFile.steps);
        QCOMPARE(fromSettings.steps.front(), std::string("consent_statement"));
        QCOMPARE(models->calls.load(), 0);
        closeDialogs();
        std::printf("entries %s: %s\n", loopback ? "loopback" : "remote", ai::connectFlowToJson(fromSettings).dump().c_str());
    }
}

MG_QTEST_MAIN(test_mg2576_retired_model_studio, TestMg2576RetiredModelStudio)
#include "test_mg2576_retired_model_studio.moc"
