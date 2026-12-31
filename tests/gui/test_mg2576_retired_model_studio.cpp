// MG-2576 (T013): the one-step connect residual driven from the studio, not only the decision functions.
//   keptAtConnect  - a connect through the studio's commit port keeps the provider's model list with the settings (T012).
//   reopenAnnounces - a reopened studio announces a saved model that the kept list marks retired, sends nothing, and on
//                    No holds the real next AI step (route, Models panel gate) with connect.saved_model_retired; on Yes the
//                    next step uses the offered model (T010, T011).
//   datedModel     - a normal connect with a model whose list entry has a retirement date, and a later day: the warning comes
//                    without the word "retired"; on that day itself it does not (MG-4587 is covered here).
//   answerNotSaved - a Yes that cannot be written is said, with the model that is still saved.
//   retryRefreshes - a check of the key replaces the kept list, never the saved model.
//   oldRoute       - settings without a kept list: no question, the next step is not held.
//   entries        - File > Connect AI and the settings AI section's "Connect AI..." give the same steps from
//                    connectFlowSteps; a found model is offered only on a loopback host (T012, T015).
//   asksBeforeTheLook - File > Connect AI, the settings AI section's button and the start screen's Compose with AI ask before
//                    they look for a model server on this computer: a listener counts 0 connections before the answer and after
//                    No, at least 1 after Yes (T014, T015).
// Offscreen; synthetic model lists, an in-memory key store and a scripted detection; asksBeforeTheLook uses a listener on 127.0.0.1.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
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
#include "connection_status_indicator.h"
#include "mainwindow.h"
#include "panels.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/connect_reopen.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/transport_counters.h"
#include "../support/mock_http_server.h"
#include "start_screen.h"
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

// Two Opus models; the newer one gets `retiresAt` (empty = the list states no date).
std::string listWithDate(const std::string& retiresAt) {
    const std::string date = retiresAt.empty() ? "null" : "\"" + retiresAt + "\"";
    return R"({"data":[{"id":"claude-opus-dated","display_name":"Dated","created_at":"2026-11-01T00:00:00Z","line":"opus","lifecycle":"active","retires_at":)" + date +
           R"(,"type":"model"},{"id":"claude-opus-next","display_name":"Next","created_at":"2026-05-01T00:00:00Z","line":"opus","lifecycle":"active","type":"model"}],)"
           R"("has_more":false,"first_id":"claude-opus-dated","last_id":"claude-opus-next"})";
}
constexpr const char* kRetires = "2031-03-01T00:00:00Z";
std::int64_t at(const char* utc) { return ai::parseRfc3339(utc); }
struct ClockGuard {  // the real time again after each test
    ~ClockGuard() { qt::setSavedModelClockForTests(std::nullopt); }
};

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
    // A normal connect through the studio's commit port with this scripted list; the kept list and the model come from it.
    bool connect(const std::string& body) {
        ScriptedModels models;
        models.body = body;
        auto consent = std::make_shared<qt::ConsentStore>(settingsFile());
        qt::StudioConnectCommitPort commit(store, consent, settingsFile());
        ai::ClaudeConnector connector(models, commit);
        std::atomic<bool> cancel{false};
        return connector.connect("test-key-not-real-0000-mg2576-check", true, cancel).connected;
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
    void initTestCase() { QVERIFY2(mg::ai::noLiveCalls(), "run this test through CTest: MG_NO_LIVE_CALLS=1 is not set"); }
    void keptAtConnect();
    void reopenAnnounces();
    void datedModel();
    void answerNotSaved();
    void retryRefreshes();
    void oldRoute();
    void entries();
    void asksBeforeTheLook();
    void allowCoversOneLook();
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
    QVERIFY(r.model.id == "claude-opus-new");
    const qt::ProviderSettings ps = f.load();
    QVERIFY2(ps.claudeHasKeptList, "the connect did not keep the model list with the settings");
    QCOMPARE(int(ps.claudeKeptModels.size()), 2);
    QVERIFY(ps.claudeKeptModels[1].id == "claude-opus-old");
    QVERIFY(ps.claudeKeptModels[1].lifecycle == "retired");
    QSettings raw(f.settingsFile(), QSettings::IniFormat);
    QVERIFY(!raw.value("providers/claude/keptModelList").toString().contains("test-key-not-real"));  // never key text
    // The kept list is what the studio's reopen check reads: the connected model is current, nothing is announced.
    QVERIFY(ai::checkSavedModelOnReopen(qt::savedConnectionOf(ps), qt::savedModelClock()).state == ai::ReopenState::Current);
    std::printf("keptAtConnect: kept %d models\n", int(ps.claudeKeptModels.size()));
}

// T010 + T011: the studio announces the retired saved model on reopen, sends nothing, holds the real next step on No and
// uses the offered model on Yes.
void TestMg2576RetiredModelStudio::reopenAnnounces() {
    Folder f;
    f.saveRetired(true);
    const QString announcement = QStringLiteral("The saved Claude model claude-opus-old is marked as retired, so it won't be used. Use claude-opus-new instead?");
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
        QVERIFY(route.unavailable.startsWith(QStringLiteral("The saved Claude model claude-opus-old is marked as retired, so it isn't used. Nothing was sent.")));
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

// The state is reached by a connect and the passing of time, not by writing the settings.
void TestMg2576RetiredModelStudio::datedModel() {
    ClockGuard clock;
    Folder f;
    QVERIFY(f.connect(listWithDate(kRetires)));
    QCOMPARE(f.load().claudeModel, QStringLiteral("claude-opus-dated"));
    qt::setSavedModelClockForTests(at("2031-03-01T23:00:00Z"));  // its last day: no warning
    {
        auto w = f.open();
        QVERIFY(w);
        QVERIFY(!retiredQuestion(w.get(), 500));
        QVERIFY(qt::savedModelHold(f.load()).isEmpty());
        QVERIFY(w->close());
    }
    qt::setSavedModelClockForTests(at("2031-03-02T00:00:00Z"));
    const auto t0 = qt::transportCounters();
    auto w = f.open();
    QVERIFY(w);
    QMessageBox* q = retiredQuestion(w.get());
    QVERIFY2(q, "no warning although the model's date has passed");
    QCOMPARE(q->text(), QStringLiteral("The saved Claude model claude-opus-dated was due to retire on 2031-03-01, so it won't be used. Use claude-opus-next instead?"));
    q->button(QMessageBox::No)->click();
    QTest::qWait(50);
    QCOMPARE(f.load().claudeModel, QStringLiteral("claude-opus-dated"));
    const auto next = findStudioAiConnection(w.get())->peek(qt::ProviderEntryPoint::StudioComposeClaude);
    QVERIFY2(next.unavailable.contains(kHeld), qPrintable(next.unavailable));
    QCOMPARE(f.chains.load(), 0);
    QVERIFY(sameTransport(t0, qt::transportCounters()));
    QVERIFY(w->close());
    auto again = f.open();
    QVERIFY(again);
    q = retiredQuestion(again.get());
    QVERIFY(q);
    q->button(QMessageBox::Yes)->click();
    QTest::qWait(50);
    QCOMPARE(f.load().claudeModel, QStringLiteral("claude-opus-next"));
    QVERIFY(qt::savedModelHold(f.load()).isEmpty());
}

void TestMg2576RetiredModelStudio::answerNotSaved() {
    ClockGuard clock;
    Folder f;
    QVERIFY(f.connect(listWithDate(kRetires)));
    qt::setSavedModelClockForTests(at("2031-03-02T00:00:00Z"));
    auto w = f.open();
    QVERIFY(w);
    QMessageBox* q = retiredQuestion(w.get());
    QVERIFY(q);
    const auto before = QFile::permissions(f.settingsFile());
    QVERIFY(QFile::setPermissions(f.settingsFile(), QFileDevice::ReadOwner | QFileDevice::ReadUser));
    q->button(QMessageBox::Yes)->click();
    QTest::qWait(100);
    auto* said = w->findChild<QMessageBox*>(QStringLiteral("savedModelNotSaved"));
    const QString text = said ? said->text() : QString();
    if (said) said->accept();
    QVERIFY(QFile::setPermissions(f.settingsFile(), before));
    QCOMPARE(text, QStringLiteral("Your choice could not be saved, so the saved Claude model is still claude-opus-dated. Nothing was sent."));
    QCOMPARE(f.load().claudeModel, QStringLiteral("claude-opus-dated"));
    QVERIFY2(qt::savedModelHold(f.load()).contains(kHeld), "the next step is not held although the answer was not saved");
}

void TestMg2576RetiredModelStudio::retryRefreshes() {
    ClockGuard clock;
    Folder f;
    QVERIFY(f.connect(listWithDate("")));  // no date known at the connect
    auto models = std::make_shared<ScriptedModels>();
    models->body = listWithDate(kRetires);
    {
        auto w = f.open();
        QVERIFY(w);
        StudioAiConnection* c = findStudioAiConnection(w.get());
        c->setModelsPortFactory([models] { return models; });
        c->noteClaudeAccepted();
        auto* wiring = w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"));
        QVERIFY(wiring && wiring->indicator());
        emit wiring->indicator()->retryRequested(static_cast<int>(ai::ProviderKind::Claude));
        QTRY_COMPARE(models->calls.load(), 1);
        QTRY_VERIFY(!f.load().claudeKeptModels.empty() && f.load().claudeKeptModels[0].retiresAt == kRetires);
        QCOMPARE(f.load().claudeModel, QStringLiteral("claude-opus-dated"));
        // A list that no longer names the saved model does not call it retired.
        models->body = R"({"data":[{"id":"claude-opus-next","display_name":"Next","created_at":"2026-05-01T00:00:00Z","line":"opus","lifecycle":"active","type":"model"}],"has_more":false,"first_id":"claude-opus-next","last_id":"claude-opus-next"})";
        emit wiring->indicator()->retryRequested(static_cast<int>(ai::ProviderKind::Claude));
        QTRY_COMPARE(int(f.load().claudeKeptModels.size()), 1);
        QCOMPARE(f.load().claudeModel, QStringLiteral("claude-opus-dated"));
        QVERIFY(qt::savedModelHold(f.load()).isEmpty());
        QVERIFY(w->close());
    }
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

// T014: nothing goes out, not even to 127.0.0.1, before the person allows the look in this flow.
void TestMg2576RetiredModelStudio::asksBeforeTheLook() {
    enum class Answer { No, Escape, Yes };
    enum class From { FileMenu, SettingsAi, StartScreen };
    for (const From from : {From::FileMenu, From::SettingsAi, From::StartScreen})
        for (const bool requireSetting : {false, true})
            for (const Answer answer : {Answer::No, Answer::Escape, Answer::Yes}) {
                Folder f;
                if (requireSetting) {
                    qt::ProviderSettings ps;
                    ps.loopbackConsent = ai::LoopbackConsent::Require;
                    f.save(ps);
                }
                mgtest::MockHttpServer listener;
                listener.body = R"({"models":[{"type":"llm","key":"test/mock-local","display_name":"Mock Local",
                    "loaded_instances":[{"id":"test/mock-local","config":{"context_length":32768}}]}]})";
                auto w = f.open();
                QVERIFY(w);
                StudioAiConnection* c = findStudioAiConnection(w.get());
                QVERIFY(c);
                c->setDetectPorts({static_cast<int>(listener.server.serverPort())});
                auto models = std::make_shared<ScriptedModels>();
                c->setModelsPortFactory([models] { return models; });
                std::unique_ptr<AiSettingsPage> page;  // never shown: opening it looks for a local model by itself
                if (from == From::StartScreen) {
                    StartScreenDialog* s = w->studioShell()->openStartScreen();
                    QVERIFY(s);
                    s->composeAiButton()->click();
                } else if (from == From::SettingsAi) {
                    auto* wiring = w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"));
                    QVERIFY(wiring);
                    page.reset(wiring->createAiSettingsPage(nullptr));
                    auto* button = page->findChild<QPushButton*>(QStringLiteral("aiConnectAi"));
                    QVERIFY2(button, "the settings AI section has no Connect AI button");
                    button->click();
                } else {
                    auto* action = w->findChild<QAction*>(QStringLiteral("actionConnectAi"));
                    QVERIFY(action);
                    action->trigger();
                }
                QTest::qWait(400);
                QCOMPARE(listener.connections, 0);  // before the answer
                QMessageBox* box = nullptr;
                for (auto* b : w->findChildren<QMessageBox*>(QStringLiteral("localLookQuestion")))
                    if (b->isVisible()) box = b;
                QVERIFY2(box, "the person is not asked before the look");
                QCOMPARE(box->text(), QStringLiteral("Look for an AI model that runs on this computer? Only this computer is checked, and nothing is contacted until "
                                                      "you choose Allow. Allow covers this look only."));
                auto* allow = box->findChild<QPushButton*>(QStringLiteral("localLookAllow"));
                auto* deny = box->findChild<QPushButton*>(QStringLiteral("localLookDeny"));
                QVERIFY(allow && deny);
                QVERIFY(box->defaultButton() == deny && !allow->autoDefault());
                if (answer == Answer::Yes) {
                    allow->click();
                    QTRY_VERIFY(listener.connections >= 1);
                    QTRY_VERIFY(w->findChild<LocalModelOfferDialog*>() && w->findChild<LocalModelOfferDialog*>()->isVisible());
                    QVERIFY((c->lastConnectFlow().steps == std::vector<std::string>{"consent_statement", "local_offer", "connect"}));
                } else {
                    if (answer == Answer::No) deny->click();
                    else QTest::keyClick(box, Qt::Key_Escape);
                    QTRY_VERIFY(w->findChild<ConnectClaudeDialog*>() && w->findChild<ConnectClaudeDialog*>()->isVisible());
                    QTest::qWait(400);
                    QCOMPARE(listener.connections, 0);  // after No
                }
                QCOMPARE(models->calls.load(), 0);
                QVERIFY(f.load().loopbackConsent == (requireSetting ? ai::LoopbackConsent::Require : ai::LoopbackConsent::Exempt));  // nothing stored
                std::printf("asksBeforeTheLook %s%s answer %d: %d connections\n", from == From::StartScreen ? "start screen" : from == From::SettingsAi ? "settings" : "Connect AI",
                            requireSetting ? " (ask setting on)" : "", static_cast<int>(answer), listener.connections);
                closeDialogs();
            }
}

// What the question says: "Allow" is for this one look. Nothing is stored, a found model is offered before it is connected, and the next
// look is asked for again; also with "Ask before contacting model servers on this computer" on.
void TestMg2576RetiredModelStudio::allowCoversOneLook() {
    for (const bool requireSetting : {false, true}) {
        Folder f;
        qt::ProviderSettings before;
        before.loopbackConsent = requireSetting ? ai::LoopbackConsent::Require : ai::LoopbackConsent::Exempt;
        f.save(before);
        mgtest::MockHttpServer listener;
        listener.body = R"({"models":[{"type":"llm","key":"test/mock-local","display_name":"Mock Local",
            "loaded_instances":[{"id":"test/mock-local","config":{"context_length":32768}}]}]})";
        auto w = f.open();
        QVERIFY(w);
        StudioAiConnection* c = findStudioAiConnection(w.get());
        QVERIFY(c);
        c->setDetectPorts({static_cast<int>(listener.server.serverPort())});
        auto models = std::make_shared<ScriptedModels>();
        c->setModelsPortFactory([models] { return models; });
        auto* action = w->findChild<QAction*>(QStringLiteral("actionConnectAi"));
        QVERIFY(action);
        const auto stored = [&f] {
            QSettings s(f.settingsFile(), QSettings::IniFormat);
            QStringList all;
            for (const QString& key : s.allKeys()) all << key + '=' + s.value(key).toStringList().join(',');
            for (const QString& name : QDir(f.dir.path()).entryList({"*consent*"}, QDir::Files)) {
                QFile file(f.dir.filePath(name));
                all << name + ':' + (file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString());
            }
            return all;
        };
        const auto question = [&w]() -> QMessageBox* {
            for (auto* b : w->findChildren<QMessageBox*>(QStringLiteral("localLookQuestion")))
                if (b->isVisible()) return b;
            return nullptr;
        };
        const QStringList settings = stored();

        action->trigger();
        QTRY_VERIFY(question());
        question()->findChild<QPushButton*>(QStringLiteral("localLookAllow"))->click();
        const auto offered = [&w] { auto* d = w->findChild<LocalModelOfferDialog*>(); return d && d->isVisible(); };
        QTRY_VERIFY(offered());
        QVERIFY(!listener.requests.isEmpty());
        for (const QByteArray& r : listener.requests) QVERIFY2(r.startsWith("GET ") && r.contains("models"), r.constData());  // it lists, it runs nothing
        const auto nothingKept = [&] {
            QCOMPARE(stored(), settings);
            QVERIFY(f.load().provider == qt::ProviderChoice::Offline && w->models()->loopbackConsentRequired() == requireSetting);
            qt::ProviderSettings local;
            local.provider = qt::ProviderChoice::LocalCompatible;
            QVERIFY(w->consentStore().grantFor(qt::consentRequestFor(local)) == qt::ConsentScope::None);
            QCOMPARE(f.prompts + f.chains.load() + models->calls.load(), 0);
        };
        nothingKept();
        if (QTest::currentTestFailed()) return;
        closeDialogs();
        QTRY_VERIFY(!offered());
        nothingKept();
        if (QTest::currentTestFailed()) return;

        const int looked = listener.connections;
        action->trigger();
        QTRY_VERIFY(question());  // asked again
        QTest::qWait(400);
        QCOMPARE(listener.connections, looked);
        closeDialogs();
        QCOMPARE(listener.connections, looked);
        closeDialogs();
    }
}

// T012, T015: both entry points run the same connect flow built from connectFlowSteps.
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
        c->setLocalLookAsk([] { return true; });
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
        QVERIFY(fromFile.entry == ai::ConnectEntry::FileConnectAi);
        QVERIFY2(fromFile.steps == expected, ai::connectFlowToJson(fromFile).dump().c_str());
        if (loopback) QTRY_VERIFY(w->findChild<LocalModelOfferDialog*>() && w->findChild<LocalModelOfferDialog*>()->isVisible());
        else {
            QTRY_VERIFY(w->findChild<ConnectClaudeDialog*>() && w->findChild<ConnectClaudeDialog*>()->isVisible());
            for (auto* d : w->findChildren<LocalModelOfferDialog*>()) QVERIFY2(!d->isVisible(), "a remote server was offered as local");
        }
        closeDialogs();
        QTest::qWait(100);
        // The settings AI section's button: the same words and the same steps.
        std::unique_ptr<AiSettingsPage> page(wiring->createAiSettingsPage(nullptr));
        auto* button = page->findChild<QPushButton*>(QStringLiteral("aiConnectAi"));
        QVERIFY2(button, "the settings AI section has no Connect AI button");
        QCOMPARE(button->text(), action->text());
        QCOMPARE(button->accessibleName(), action->statusTip());
        QVERIFY(!button->autoDefault());  // MG-5007: Enter never connects
        button->click();
        QTRY_VERIFY(c->lastConnectFlow().entry == ai::ConnectEntry::SettingsAiSection);
        const ai::ConnectFlow fromSettings = c->lastConnectFlow();
        QVERIFY2(fromSettings.steps == expected, ai::connectFlowToJson(fromSettings).dump().c_str());
        closeDialogs();
        QTest::qWait(100);
        // File > Connect AI after it names its own entry again.
        action->trigger();
        QTRY_VERIFY(c->lastConnectFlow().entry == ai::ConnectEntry::FileConnectAi);
        closeDialogs();
        QTest::qWait(100);
        // While one flow runs, the other button is refused, and the running flow keeps its own entry.
        button->click();
        action->trigger();
        QTRY_VERIFY(c->lastConnectFlow().entry == ai::ConnectEntry::SettingsAiSection);
        closeDialogs();
        QTest::qWait(100);
        action->trigger();
        button->click();
        QTRY_VERIFY(c->lastConnectFlow().entry == ai::ConnectEntry::FileConnectAi);
        QCOMPARE(models->calls.load(), 0);
        closeDialogs();
        std::printf("entries %s: %s\n", loopback ? "loopback" : "remote", ai::connectFlowToJson(fromSettings).dump().c_str());
    }
}

MG_QTEST_MAIN(test_mg2576_retired_model_studio, TestMg2576RetiredModelStudio)
#include "test_mg2576_retired_model_studio.moc"
