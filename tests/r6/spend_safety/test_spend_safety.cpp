// MG-833: spend safety on the studio AI paths (RP-178 F5-04, F5-05, F5-06), offscreen.
// gui.r6_composer_respects_session_limits (slots limit*, flowChain*, saveFailure*): the Provider Studio cost and request
//   limits and prices hold for the composer session (a request over a limit is refused before sending) and for the AI
//   song flow's connection (stricter of each limit; a changed limit rebuilds the chain); a composer session does not
//   start provider work while saving fails.
// gui.r6_cost_panel_shows_spend (slots costPanel*): two scripted priced requests of a composer session are recorded in
//   the song's provider ledger and the Cost and tokens panel shows both and their summed cost; an attempt left open by an
//   earlier run is shown uncertain after reopening; the panel's controls keep keyboard and screen-reader access.
// A mock adapter builder replaces both real adapters (nothing is contacted, not even loopback). Scripted responses only:
// no network, no real provider, 0 USD.
#include "mg_test_main.h"

#include <QAction>
#include <QElapsedTimer>
#include <QCheckBox>
#include <QComboBox>
#include <QDockWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <map>
#include <mutex>

#include "ai_connection.h"
#include "composer_session.h"
#include "cost_token_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/studioprefs.h"
#include "midigenesis/workspace/cost_token_view.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "panels.h"
#include "review_hub.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr const char* kModel = "test-model";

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
    QString backendName() const override { return "memory"; }
};

MainWindow::Options opts(QTemporaryDir& d, bool workspace) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = "MidiGenesis/test-mg833-memory";
    o.shell = QStringLiteral("studio2");
    if (workspace) {
        o.workspaceDir = d.filePath("spend.mgworkspace");
    }
    return o;
}
void settle() { for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(); }

// The person's Provider Studio values (prices for the model, limits; 0 = unlimited).
void writePrefs(const QString& file, int maxRequests, double maxCost) {
    QSettings s(file, QSettings::IniFormat);
    qt::StudioProviderPrefs p;
    p.priceModel = kModel;
    p.inputPerMTok = 3.0;
    p.outputPerMTok = 15.0;
    p.budgetMaxRequests = maxRequests;
    p.budgetMaxCost = maxCost;
    qt::saveStudioProviderPrefs(s, p);
    s.sync();
}

// A local model on this computer (loopback, consent exempt); the adapter is a mock, so nothing is contacted.
void readyForLocal(ModelManager* m) {
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    m->setProvider(qt::ProviderChoice::LocalCompatible);
    QVERIFY(m->setProviderModel(kModel));
    m->setProviderEndpoint("http://127.0.0.1:9/v1");
    m->setEndpoint("http://127.0.0.1:9/v1");
    m->setModelName(kModel);
}

// Scripted adapter: every answer reports 1000 input and 200 output tokens of the priced model (0.006 USD each).
struct Recorder {
    std::atomic<int> sends{0};
    void install(qt::ProviderFactory& f) {
        f.setAdapterBuilder([this](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            ai::StructuredResponse r;
            r.ok = true;
            r.text = "this is a mock reply, not a plan";
            r.stopReason = ai::StopReason::EndTurn;
            r.model = kModel;
            r.usage.reported = true;
            r.usage.inputTokens = 1000;
            r.usage.outputTokens = 200;
            auto caps = spec.kind == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
            caps.toolUse = false;
            caps.maxOutputTokens = spec.claude ? spec.claude->maxTokens : spec.local->maxTokens;
            return std::make_unique<Counting>(
                std::make_unique<ai::ScriptedModelProvider>("mock-adapter", caps, std::vector<ai::StructuredResponse>{r}), sends);
        });
    }
    struct Counting : ai::ModelProvider {
        Counting(std::unique_ptr<ai::ModelProvider> in, std::atomic<int>& n) : inner(std::move(in)), sends(n) {}
        std::string name() const override { return inner->name(); }
        bool isMock() const override { return true; }
        ai::ProviderCapabilities capabilities() const override { return inner->capabilities(); }
        ai::StructuredResponse send(const ai::StructuredRequest& req) override {
            ++sends;
            return inner->send(req);
        }
        void cancel() override { inner->cancel(); }
        void resetCancel() override { inner->resetCancel(); }
        std::unique_ptr<ai::ModelProvider> inner;
        std::atomic<int>& sends;
    };
};

// The first send waits (bounded, 60 s) until the test releases it, so the test can act while a run is in flight.
struct HeldFirstSend {
    std::mutex m;
    std::condition_variable cv;
    bool entered = false, released = false;
    void install(qt::ProviderFactory& f) {
        f.setAdapterBuilder([this](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            ai::StructuredResponse r;
            r.ok = true;
            r.text = "this is a mock reply, not a plan";
            r.stopReason = ai::StopReason::EndTurn;
            r.model = kModel;
            auto caps = spec.kind == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
            caps.toolUse = false;
            caps.maxOutputTokens = spec.claude ? spec.claude->maxTokens : spec.local->maxTokens;
            return std::make_unique<Held>(
                std::make_unique<ai::ScriptedModelProvider>("mock-adapter", caps, std::vector<ai::StructuredResponse>{r}), *this);
        });
    }
    // Polls without processing events, so the test's own wait never refreshes the views.
    bool waitEntered() {
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < 60000) {
            {
                std::lock_guard lock(m);
                if (entered) return true;
            }
            QThread::msleep(10);
        }
        return false;
    }
    void release() {
        {
            std::lock_guard lock(m);
            released = true;
        }
        cv.notify_all();
    }
    struct Held : ai::ModelProvider {
        Held(std::unique_ptr<ai::ModelProvider> in, HeldFirstSend& h) : inner(std::move(in)), hold(h) {}
        std::string name() const override { return inner->name(); }
        bool isMock() const override { return true; }
        ai::ProviderCapabilities capabilities() const override { return inner->capabilities(); }
        ai::StructuredResponse send(const ai::StructuredRequest& req) override {
            {
                std::unique_lock lock(hold.m);
                hold.entered = true;
                hold.cv.wait_for(lock, std::chrono::seconds(60), [this] { return hold.released; });
            }
            return inner->send(req);
        }
        void cancel() override { inner->cancel(); }
        void resetCancel() override { inner->resetCancel(); }
        std::unique_ptr<ai::ModelProvider> inner;
        HeldFirstSend& hold;
    };
};

// Runs one composer session from the brief with the provider, `calls` provider calls, tools off.
bool runComposer(MainWindow& w, int calls, QString* status) {
    auto* p = w.composerSession();
    p->providerCheck()->setChecked(true);
    p->toolsCheck()->setChecked(false);
    p->callsBox()->setValue(calls);
    const bool started = p->startFromBrief();
    auto wait = [p] {
        QElapsedTimer t;
        t.start();
        while (p->isRunning() && t.elapsed() < 120000) QTest::qWait(50);
        settle();
    };
    if (started) wait();
    // The session stops at each staged proposal; the person approves it and the session continues (bounded).
    for (int i = 0; started && i < 8 && !p->isRunning() && p->proposalsTable()->rowCount() > 0; ++i) {
        if (!p->approveRow(p->proposalsTable()->rowCount() - 1)) break;
        wait();
    }
    *status = p->statusText() + QStringLiteral(" | ") + p->logView()->toPlainText();
    return started && !p->isRunning();
}

QWidget* composerTab(MainWindow& w, const char* id) {
    if (auto* sh = w.studioShell(); sh && sh->reviewHub() && sh->reviewHub()->view(QString::fromLatin1(id))) {
        (void)sh->setLevel(mg::shell::Level::Professional);
        (void)sh->openCataloguePanel(QStringLiteral("tab:dockComposer/") + QString::fromLatin1(id));
        QCoreApplication::processEvents();
        return sh->reviewHub()->view(QString::fromLatin1(id));
    }
    auto* dock = w.findChild<QDockWidget*>("dockComposer");
    if (!dock) return nullptr;
    dock->show();
    dock->raise();
    auto* tabs = dock->findChild<QTabWidget*>("composerTabs");
    for (int i = 0; tabs && i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) {
            tabs->setCurrentIndex(i);
            QCoreApplication::processEvents();
            return tabs->widget(i);
        }
    return nullptr;
}
QString studioPeriod(CostTokenPanel* panel) {
    for (int i = 0; i < panel->periodBox()->count(); ++i) {
        const QString label = panel->periodBox()->itemData(i).toString();
        if (label.startsWith(QStringLiteral("studio "))) return label;
    }
    return {};
}
}  // namespace

class TestR6SpendSafety : public QObject {
    Q_OBJECT
private slots:
    // gui.r6_composer_respects_session_limits
    void limitCostRefusedBeforeSending();
    void limitRequestsHoldsExactly();
    void limitUnlimitedControl();
    void flowChainUsesStricterLimits();
    void saveFailurePausesComposer();
    void limitViewsReadNoLiveRun();
    // gui.r6_cost_panel_shows_spend
    void costPanelShowsSummedSpend();
    void costPanelUncertainAfterReopen();
    void costPanelKeyboardAndNames();
};

// US1-1: one request's worst case (400+ output tokens at 15 USD/MTok) is far above 0.000001 USD: nothing is sent.
void TestR6SpendSafety::limitCostRefusedBeforeSending() {
    QTemporaryDir d;
    const auto o = opts(d, false);
    writePrefs(o.settingsFile, 0, 0.000001);
    MainWindow w(o);
    Recorder rec;
    rec.install(w.providerFactory());
    readyForLocal(w.models());
    QString text;
    QVERIFY(runComposer(w, 4, &text));
    QCOMPARE(rec.sends.load(), 0);
    QVERIFY2(text.contains(QStringLiteral("budget.cost")), qPrintable(text));
}

// US1-2: a request limit of 1 with 4 allowed calls: exactly one request reaches the model.
void TestR6SpendSafety::limitRequestsHoldsExactly() {
    QTemporaryDir d;
    const auto o = opts(d, false);
    writePrefs(o.settingsFile, 1, 0);
    MainWindow w(o);
    Recorder rec;
    rec.install(w.providerFactory());
    readyForLocal(w.models());
    QString text;
    QVERIFY(runComposer(w, 4, &text));
    QCOMPARE(rec.sends.load(), 1);
    QVERIFY2(text.contains(QStringLiteral("budget.requests")), qPrintable(text));
}

// US1-3: negative control: without limits the same session sends more than one request.
void TestR6SpendSafety::limitUnlimitedControl() {
    QTemporaryDir d;
    const auto o = opts(d, false);
    writePrefs(o.settingsFile, 0, 0);
    MainWindow w(o);
    Recorder rec;
    rec.install(w.providerFactory());
    readyForLocal(w.models());
    QString text;
    QVERIFY(runComposer(w, 4, &text));
    QVERIFY2(rec.sends.load() > 1, qPrintable(QString::number(rec.sends.load())));
}

// US1-4: the AI song flow's connection takes the Provider Studio request limit (stricter than the derived parameters)
// and is rebuilt for the next request after the limit changes.
void TestR6SpendSafety::flowChainUsesStricterLimits() {
    QTemporaryDir d;
    const auto o = opts(d, false);
    writePrefs(o.settingsFile, 1, 0);
    MainWindow w(o);
    Recorder rec;
    rec.install(w.providerFactory());
    readyForLocal(w.models());
    StudioAiConnection* conn = findStudioAiConnection(&w);
    QVERIFY(conn);
    ai::StructuredRequest req;
    req.content = ai::SongContent::noSong();
    req.model = kModel;
    req.system = "s";
    req.turns = {{"user", "u", {}, {}}};
    req.maxTokens = 64;
    auto r1 = conn->peek(qt::ProviderEntryPoint::StudioComposeLocal);
    QVERIFY2(r1.provider, qPrintable(r1.unavailable));
    QVERIFY(r1.provider->send(req).ok);
    const auto refused = r1.provider->send(req);
    QVERIFY(!refused.ok);
    QCOMPARE(QString::fromStdString(refused.failure.code), QString("budget.requests"));
    QCOMPARE(rec.sends.load(), 1);
    writePrefs(o.settingsFile, 5, 0);
    auto r2 = conn->peek(qt::ProviderEntryPoint::StudioComposeLocal);
    QVERIFY(r2.provider);
    QVERIFY(r2.provider != r1.provider);  // rebuilt with the new limit
    QVERIFY(r2.provider->send(req).ok);
    QCOMPARE(rec.sends.load(), 2);
}

// US1-5 (FR-008): while saving the song fails, a composer session with the provider does not start; nothing is sent.
void TestR6SpendSafety::saveFailurePausesComposer() {
    QTemporaryDir d;
    const auto o = opts(d, true);
    writePrefs(o.settingsFile, 0, 0);
    MainWindow w(o);
    Recorder rec;
    rec.install(w.providerFactory());
    readyForLocal(w.models());
    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&w.document()->workspaceService()->store());
    QVERIFY(sql);
    QVERIFY(w.document()->apply("edit", [](Composition& c) {
        c.title = "spend safety";
        return okStatus();
    }));
    sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
        if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "simulated I/O error"};
        return std::nullopt;
    });
    w.setCloseDecider([] { return 2; });  // cancel the close: the failed store stays reported
    QVERIFY(!w.close());
    QVERIFY(!w.document()->criticalPersistenceAvailable());
    QString text;
    QVERIFY(!runComposer(w, 4, &text));
    QCOMPARE(rec.sends.load(), 0);
    QVERIFY2(text.contains(QStringLiteral("saving")), qPrintable(text));
    sql->setStatementHookForTest({});
    w.retrySaveAction()->trigger();
    QVERIFY(w.document()->criticalPersistenceAvailable());
}

// Regression (windows-ci on 1faa3c1d82: "Caught unhandled exception" in limitCostRefusedBeforeSending). While a run is
// in flight on its worker thread, a refresh of the session views (the panel, the status-bar alerts) must not read the
// live coordinator: its log, findings and proposals grow on that thread, and a concurrent read is a data race that can
// throw or crash. The views keep what they showed when the run started and refresh from the coordinator after it ends.
void TestR6SpendSafety::limitViewsReadNoLiveRun() {
    QTemporaryDir d;
    const auto o = opts(d, false);
    writePrefs(o.settingsFile, 0, 0);
    MainWindow w(o);
    HeldFirstSend hold;
    hold.install(w.providerFactory());
    readyForLocal(w.models());
    auto* p = w.composerSession();
    p->providerCheck()->setChecked(true);
    p->toolsCheck()->setChecked(false);
    p->callsBox()->setValue(4);
    const QString logBefore = p->logView()->toPlainText();
    const auto rowsBefore = p->service()->proposalRows().size();
    QVERIFY(p->startFromBrief());
    const bool entered = hold.waitEntered();
    if (!entered) hold.release();
    QVERIFY2(entered, "the first request never reached the provider");
    QVERIFY(p->isRunning());
    emit p->service()->updated();  // a refresh while the request is in flight (the worker has logged its start by now)
    const QString logDuring = p->logView()->toPlainText();
    const auto rowsDuring = p->service()->proposalRows().size();
    hold.release();
    QTRY_VERIFY_WITH_TIMEOUT(!p->isRunning(), 120000);
    settle();
    QCOMPARE(logDuring, logBefore);
    QCOMPARE(rowsDuring, rowsBefore);
    QVERIFY2(!p->logView()->toPlainText().isEmpty(), "the views refresh from the coordinator once the run ended");
}

// US2-1/2: two scripted requests -> two recorded attempts and their summed cost (2 x 0.006 USD) in the panel.
void TestR6SpendSafety::costPanelShowsSummedSpend() {
    QTemporaryDir d;
    const auto o = opts(d, true);
    writePrefs(o.settingsFile, 0, 0);
    MainWindow w(o);
    Recorder rec;
    rec.install(w.providerFactory());
    readyForLocal(w.models());
    QString text;
    QVERIFY(runComposer(w, 2, &text));
    QCOMPARE(rec.sends.load(), 2);
    auto* panel = qobject_cast<CostTokenPanel*>(composerTab(w, "cost_tokens"));
    QVERIFY(panel);
    panel->refresh();
    const QString label = studioPeriod(panel);
    QVERIFY2(!label.isEmpty(), "the studio's budget period is listed");
    QVERIFY(panel->selectPeriod(label));
    QCOMPARE(panel->attemptTable()->rowCount(), 2);
    const QString sum = QString::fromStdString(ws::formatCostMicros(std::int64_t(12000), "USD"));
    QVERIFY2(panel->totalsText().contains(sum), qPrintable(panel->totalsText() + " | expected " + sum));
    QVERIFY(!panel->totalsText().contains(QStringLiteral("Nothing has been spent")));
    QVERIFY(panel->tableText().contains(QStringLiteral("completed")));
    // FR-009: the rows name the role that made the request (the lead composer plans first), not only the chain.
    QVERIFY2(panel->tableText().contains(QStringLiteral("lead_composer")), qPrintable(panel->tableText()));
}

// US2-3 (FR-007): an attempt left dispatched by an earlier run is uncertain after reopening and still charged.
void TestR6SpendSafety::costPanelUncertainAfterReopen() {
    QTemporaryDir d;
    const auto o = opts(d, true);
    { MainWindow first(o); }  // creates the song workspace
    {
        auto store = ws::SqliteWorkspaceStore::open((o.workspaceDir + "/" + ws::kDatabaseFileName).toStdString(), ws::SqliteOptions{});
        QVERIFY(store.ok());
        ws::ProviderBudgetLedger ledger(*store.value());
        QVERIFY(ledger.openSession("studio 2026-12-04 00:00:00Z", {}).ok());
        ws::ReservationRequest r;
        r.sessionLabel = "studio 2026-12-04 00:00:00Z";
        r.role = "lead_composer";
        r.providerProfile = "local_compatible";
        r.model = kModel;
        r.inputTokens = 100;
        r.outputTokens = 400;
        r.costMicros = 6300;
        auto a = ledger.reserve(r);
        QVERIFY(a.ok());
        QVERIFY(ledger.markDispatched(a.value().id).ok());
    }
    MainWindow w(o);
    Recorder rec;
    rec.install(w.providerFactory());
    auto* panel = qobject_cast<CostTokenPanel*>(composerTab(w, "cost_tokens"));
    QVERIFY(panel);
    panel->refresh();
    QVERIFY(panel->selectPeriod(QStringLiteral("studio 2026-12-04 00:00:00Z")));
    QCOMPARE(panel->attemptTable()->rowCount(), 1);
    QVERIFY2(panel->tableText().contains(QStringLiteral("uncertain")), qPrintable(panel->tableText()));
    QVERIFY(panel->tableText().contains(QString::fromStdString(ws::formatCostMicros(std::int64_t(6300), "USD"))));
    QCOMPARE(rec.sends.load(), 0);  // nothing resent
}

// US2-4: keyboard path and screen-reader names of the panel's controls.
void TestR6SpendSafety::costPanelKeyboardAndNames() {
    QTemporaryDir d;
    MainWindow w(opts(d, true));
    auto* panel = qobject_cast<CostTokenPanel*>(composerTab(w, "cost_tokens"));
    QVERIFY(panel);
    for (QWidget* c : {static_cast<QWidget*>(panel->periodBox()), static_cast<QWidget*>(panel->refreshButton()),
                       static_cast<QWidget*>(panel->capTable()), static_cast<QWidget*>(panel->attemptTable())}) {
        QVERIFY(!c->accessibleName().isEmpty());
        QVERIFY(c->focusPolicy() & Qt::TabFocus);
    }
    panel->refresh();
    QVERIFY(!panel->totalsText().contains(QStringLiteral("Nothing has been spent")));
}

MG_QTEST_MAIN(test_r6_spend_safety, TestR6SpendSafety)
#include "test_spend_safety.moc"
