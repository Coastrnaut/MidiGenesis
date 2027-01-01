// MG-4280: Generate > Compose keeps the person's limits and is entered in the song's cost record.
// The person's way: the studio window offscreen, the Compose dialog's values with "plan with a model" ticked, and a MOCK
// adapter behind the window's real provider chain (setAdapterBuilder), once with Claude and once with a local model. The
// MOCK counts the requests that reach it and reports 1000 input and 200 output tokens for each (0.006 USD at the test
// prices). The key is invented; nothing is contacted. Protocol evidence only, never a real model run.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSettings>
#include <QSpinBox>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>
#include <atomic>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "ai_song_flow.h"
#include "brief_panel.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/studioprefs.h"
#include "midigenesis/shell/notifications.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "notification_area.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr const char* kModel = "test-model";
constexpr const char* kPrompt = "synthwave at 100 bpm in E minor, 1 minute";
const char* kGoodPlan = R"({"title":"Night Drive","genre":"synthwave","tempo":100,"key":{"tonic":4,"scale":"minor"},"meter":[4,4],
 "sections":[{"label":"intro","bars":8,"energy":0.3},{"label":"chorus","bars":16,"energy":0.8}],
 "tracks":[{"role":"drums","engine":"drums_rock"},{"role":"bass","engine":"bass_octave"},{"role":"lead","engine":"contour_wave"}]})";
const char* kNoPlan = "this is a mock reply, not a plan";

enum class Way { Claude, Local };
const char* wayName(Way w) { return w == Way::Claude ? "Claude" : "local model"; }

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

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");  // the person's studio: its notification centre holds the notice
    o.workspaceDir = d.filePath("song.mgworkspace");
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = "MidiGenesis/test-mg4280-memory";
    return o;
}
QString databaseOf(const MainWindow::Options& o) { return o.workspaceDir + "/" + QString::fromLatin1(ws::kDatabaseFileName); }

// What the person entered in the Provider studio (0 = unlimited).
struct Limits {
    int requests = 0;
    qint64 tokens = 0;
    double cost = 0;
    bool priced = true;
};
void enterLimits(const QString& settingsFile, const Limits& l) {
    QSettings s(settingsFile, QSettings::IniFormat);
    qt::StudioProviderPrefs p;
    if (l.priced) {
        p.priceModel = kModel;
        p.inputPerMTok = 3.0;
        p.outputPerMTok = 15.0;
    }
    p.budgetMaxRequests = l.requests;
    p.budgetMaxTotalTokens = l.tokens;
    p.budgetMaxCost = l.cost;
    qt::saveStudioProviderPrefs(s, p);
    s.sync();
}

struct Mock {  // declared before the window in every test: the window's jobs use it until they end
    std::string answer = kGoodPlan;
    std::atomic<int> sends{0};
    std::atomic<bool> held{false};       // while true a request waits inside the MOCK (bounded, 60 s)
    std::function<void()> onSend;        // runs on the job's thread while the request is "on its way"
    void install(MainWindow& w) {
        w.providerFactory().setAdapterBuilder([this](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            auto caps = spec.kind == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
            caps.maxOutputTokens = spec.claude ? spec.claude->maxTokens : spec.local->maxTokens;
            return std::make_unique<Adapter>(caps, *this);
        });
    }
    struct Adapter : ai::ModelProvider {
        Adapter(ai::ProviderCapabilities c, Mock& m) : caps(c), mock(m) {}
        std::string name() const override { return "mock"; }
        bool isMock() const override { return true; }
        ai::ProviderCapabilities capabilities() const override { return caps; }
        ai::StructuredResponse send(const ai::StructuredRequest&) override {
            ++mock.sends;
            if (mock.onSend) mock.onSend();
            for (int i = 0; mock.held && i < 6000; ++i) QThread::msleep(10);
            ai::StructuredResponse r;
            r.ok = true;
            r.text = mock.answer;
            r.stopReason = ai::StopReason::EndTurn;
            r.model = kModel;
            r.usage.reported = true;
            r.usage.inputTokens = 1000;
            r.usage.outputTokens = 200;
            return r;
        }
        ai::ProviderCapabilities caps;
        Mock& mock;
    };
};

void ready(MainWindow& w, Way way) {
    ModelManager* m = w.models();
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    if (way == Way::Claude) {
        m->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(m->setProviderModel(kModel));
        m->setProviderEndpoint("http://127.0.0.1:9");  // never contacted: the adapter is a MOCK
        QVERIFY(m->saveApiKey("sk-ant-api03-" + QString(40, QLatin1Char('F'))));  // invented
        w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    } else {
        m->setProvider(qt::ProviderChoice::LocalCompatible);
        QVERIFY(m->setProviderModel(kModel));
        m->setProviderEndpoint("http://127.0.0.1:9/v1");
        m->setEndpoint("http://127.0.0.1:9/v1");
        m->setModelName(kModel);
    }
}

// Generate > Compose: the dialog's values, with "plan with a model" ticked, then OK. Returns the job.
int pressCompose(MainWindow& w) {
    CompositionWizard dialog;
    w.configureWizard(dialog);
    dialog.promptEdit()->setPlainText(QString::fromLatin1(kPrompt));
    dialog.applyPrompt();
    if (!dialog.llmCheck()->isEnabled()) return -1;
    dialog.llmCheck()->setChecked(true);
    return w.composeFromWizard(dialog);
}
bool finished(MainWindow& w, int id) {
    if (id <= 0 || !w.jobs()->waitFor(id, 60000)) return false;
    QTest::qWait(200);  // the finished handler runs on the window's thread after the job (a queued signal)
    return w.jobs()->state(id) == QLatin1String("done");
}

// The notices that say an AI plan failed and the song was made offline.
std::vector<std::string> planNotices(MainWindow& w) {
    std::vector<std::string> out;
    auto* hub = w.findChild<NotificationHub*>();
    if (!hub) return out;
    for (const auto& n : hub->center().notices()) {
        const std::string t = n.title + " " + n.happened + " " + n.safe + " " + n.notSaved + " " + n.details;
        if (t.find("Compose: the AI plan failed") != std::string::npos) out.push_back(t);
    }
    return out;
}
bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }

// The song's cost record for this window, read over a connection of its own (any thread).
std::vector<ws::ProviderAttemptRecord> songRecord(const QString& database, const std::string& period) {
    auto store = ws::SqliteWorkspaceStore::open(database.toStdString(), ws::SqliteOptions{});
    if (!store.ok()) return {};
    ws::ProviderBudgetLedger ledger(*store.value());
    auto rows = ledger.attempts(period);
    return rows.ok() ? rows.value() : std::vector<ws::ProviderAttemptRecord>{};
}

// One Compose with a limit that its request could cross: nothing is sent, the song is made offline, one notice says why.
void stoppedByLimit(Way way, const Limits& limits, const char* limitWord, bool workspace = true) {
    QTemporaryDir d;
    auto o = opts(d);
    if (!workspace) o.workspaceDir.clear();
    enterLimits(o.settingsFile, limits);
    Mock mock;
    MainWindow w(o);
    mock.install(w);
    ready(w, way);
    if (QTest::currentTestFailed()) return;
    QVERIFY(finished(w, pressCompose(w)));
    QVERIFY2(mock.sends.load() == 0, qPrintable(QString("%1, %2: %3 request(s) reached the model").arg(wayName(way)).arg(limitWord).arg(mock.sends.load())));
    QCOMPARE(w.document()->comp().metadata.at("planProvenance"), std::string("algorithmic"));
    const auto notes = planNotices(w);
    QCOMPARE(notes.size(), std::size_t(1));
    QVERIFY2(has(notes[0], limitWord) && has(notes[0], "0 request(s) were sent") && has(notes[0], "nothing was sent") && has(notes[0], "made offline"),
             notes[0].c_str());
    if (workspace) QCOMPARE(songRecord(databaseOf(o), w.spendPeriod().toStdString()).size(), std::size_t(0));
}

// MG-4842: Compose with AI with a brief and 24 layers; the line about limits and cost beside the number.
AiSongFlowPanel* planStep(MainWindow& w) {
    if (!w.composeWithAi()) return nullptr;
    QCoreApplication::processEvents();
    auto* panel = w.findChild<AiSongFlowPanel*>();
    auto* brief = w.findChild<BriefPanel*>();
    auto* layers = panel ? panel->findChild<QSpinBox*>("aiSongLayers") : nullptr;
    if (!brief || !layers) return nullptr;
    composer::SongBrief b;
    b.prompt = "A wide night piece with slow chords and a long melody.";
    brief->setBrief(b);
    layers->setValue(24);
    QCoreApplication::processEvents();
    return panel;
}
QString costLine(AiSongFlowPanel* panel) {
    auto* info = panel->findChild<QLabel*>("aiSongLayersInfo");
    return info ? info->text() : QString();
}
}  // namespace

class TestMg4280ComposeLimits : public QObject {
    Q_OBJECT
private slots:
    void tokenLimit() {
        for (const Way way : {Way::Claude, Way::Local}) {
            stoppedByLimit(way, {0, 100, 0, true}, "your token limit");
            if (QTest::currentTestFailed()) return;
        }
    }
    void costLimit() {
        for (const Way way : {Way::Claude, Way::Local}) {
            stoppedByLimit(way, {0, 0, 0.000001, true}, "your cost limit");
            if (QTest::currentTestFailed()) return;
        }
    }
    void costLimitWithoutPrice() {
        for (const Way way : {Way::Claude, Way::Local}) {
            stoppedByLimit(way, {0, 0, 5.0, false}, "your cost limit");
            if (QTest::currentTestFailed()) return;
        }
    }

    // MG-4316: a cost limit that cannot be checked because an earlier request has no known price is no crossed limit, and it is
    // not this model's missing price either.
    void earlierUnknownPriceIsNamed() {
        for (const Way way : {Way::Claude, Way::Local}) {
            QTemporaryDir d;
            const auto o = opts(d);
            enterLimits(o.settingsFile, {0, 0, 0, false});
            Mock mock;
            MainWindow w(o);
            mock.install(w);
            ready(w, way);
            if (QTest::currentTestFailed()) return;
            QVERIFY(finished(w, pressCompose(w)));
            QCOMPARE(mock.sends.load(), 1);  // sent without a price: its cost stays unknown
            enterLimits(o.settingsFile, {0, 0, 5.0, true});  // now with a price and a cost limit
            QVERIFY(finished(w, pressCompose(w)));
            QCOMPARE(mock.sends.load(), 1);
            const auto notes = planNotices(w);
            QCOMPARE(notes.size(), std::size_t(1));
            QVERIFY2(has(notes[0], "cannot be checked: an earlier request") && has(notes[0], "has no known price") &&
                         has(notes[0], "Remove the limit") && has(notes[0], "nothing was sent") && !has(notes[0], "could go past"),
                     notes[0].c_str());
        }
    }
    void missingPriceIsNamed() {
        for (const Way way : {Way::Claude, Way::Local}) {
            stoppedByLimit(way, {0, 0, 5.0, false}, "cannot be checked: this model has no price");
            if (QTest::currentTestFailed()) return;
        }
    }

    void tokenLimitWithoutWorkspace() {
        for (const Way way : {Way::Claude, Way::Local}) {
            stoppedByLimit(way, {0, 100, 0, true}, "your token limit", false);
            if (QTest::currentTestFailed()) return;
        }
    }

    // A request limit of 1 and two Compose jobs started one right after the other: one request in all.
    void requestLimitOverTwoComposes() {
        for (const Way way : {Way::Claude, Way::Local}) {
            QTemporaryDir d;
            const auto o = opts(d);
            enterLimits(o.settingsFile, {1, 0, 0, true});
            Mock mock;
            MainWindow w(o);
            mock.install(w);
            ready(w, way);
            if (QTest::currentTestFailed()) return;
            const int first = pressCompose(w), second = pressCompose(w);
            QVERIFY(finished(w, first));
            QVERIFY(finished(w, second));
            QVERIFY2(mock.sends.load() == 1, qPrintable(QString("%1: %2 request(s) with a limit of 1").arg(wayName(way)).arg(mock.sends.load())));
            const auto notes = planNotices(w);
            QCOMPARE(notes.size(), std::size_t(1));
            QVERIFY2(has(notes[0], "your request limit") && has(notes[0], "0 request(s) were sent"), notes[0].c_str());
            // The person raises the limit to 2: what was used still counts, so one more request goes out, then none.
            enterLimits(o.settingsFile, {2, 0, 0, true});
            QVERIFY(finished(w, pressCompose(w)));
            QCOMPARE(mock.sends.load(), 2);
            QVERIFY(finished(w, pressCompose(w)));
            QCOMPARE(mock.sends.load(), 2);
        }
    }

    // The first answer is no plan; the limit stops the repair request. The notice counts the one that was sent.
    void requestLimitStopsRepair() {
        for (const Way way : {Way::Claude, Way::Local}) {
            QTemporaryDir d;
            const auto o = opts(d);
            enterLimits(o.settingsFile, {1, 0, 0, true});
            Mock mock;
            MainWindow w(o);
            mock.answer = kNoPlan;
            mock.install(w);
            ready(w, way);
            if (QTest::currentTestFailed()) return;
            QVERIFY(finished(w, pressCompose(w)));
            QCOMPARE(mock.sends.load(), 1);
            const auto notes = planNotices(w);
            QCOMPARE(notes.size(), std::size_t(1));
            QVERIFY2(has(notes[0], "your request limit") && has(notes[0], "1 request(s) were sent") && has(notes[0], "nothing more was sent"),
                     notes[0].c_str());
        }
    }

    // A job cancelled while another one plans sends nothing.
    void cancelledWaitSendsNothing() {
        QTemporaryDir d;
        const auto o = opts(d);
        Mock mock;
        MainWindow w(o);
        mock.held = true;
        mock.install(w);
        ready(w, Way::Local);
        if (QTest::currentTestFailed()) return;
        const int first = pressCompose(w);
        QTRY_COMPARE_WITH_TIMEOUT(mock.sends.load(), 1, 60000);
        const int second = pressCompose(w);
        QVERIFY(second > 0);
        QTest::qWait(300);
        w.jobs()->cancel(second);
        QTest::qWait(300);
        mock.held = false;
        QVERIFY(finished(w, first));
        QVERIFY(w.jobs()->waitFor(second, 60000));
        QCOMPARE(w.jobs()->state(second), QString("cancelled"));
        QCOMPARE(mock.sends.load(), 1);
    }

    // Without limits both plans are asked for and used, as before.
    void noLimitSendsBoth() {
        for (const Way way : {Way::Claude, Way::Local}) {
            QTemporaryDir d;
            const auto o = opts(d);
            Mock mock;
            MainWindow w(o);
            mock.install(w);
            ready(w, way);
            if (QTest::currentTestFailed()) return;
            QVERIFY(finished(w, pressCompose(w)));
            QVERIFY(finished(w, pressCompose(w)));
            QCOMPARE(mock.sends.load(), 2);
            QVERIFY(w.document()->comp().metadata.at("planProvenance") != std::string("algorithmic"));
            QCOMPARE(planNotices(w).size(), std::size_t(0));
        }
    }

    // The song's record holds the open entry when the request reaches the model, and the reported use afterwards.
    void recordBeforeAndAfter() {
        for (const Way way : {Way::Claude, Way::Local}) {
            QTemporaryDir d;
            const auto o = opts(d);
            enterLimits(o.settingsFile, {});
            std::vector<ws::ProviderAttemptRecord> onTheWay;
            Mock mock;
            MainWindow w(o);
            const std::string period = w.spendPeriod().toStdString();
            mock.onSend = [&] { onTheWay = songRecord(databaseOf(o), period); };
            mock.install(w);
            ready(w, way);
            if (QTest::currentTestFailed()) return;
            QVERIFY(finished(w, pressCompose(w)));
            QCOMPARE(mock.sends.load(), 1);
            QVERIFY2(onTheWay.size() == 1, qPrintable(QString("%1: %2 entries when the request reached the model").arg(wayName(way)).arg(onTheWay.size())));
            QVERIFY(ws::attemptStateOpen(onTheWay[0].state));
            QVERIFY(onTheWay[0].reservedCostMicros.value_or(0) >= 6000);  // the worst case, never less than the use
            const auto after = songRecord(databaseOf(o), period);
            QCOMPARE(after.size(), std::size_t(1));
            QVERIFY(after[0].state == ws::AttemptState::Completed);
            QCOMPARE(after[0].role, std::string("generate_compose"));
            QVERIFY2(after[0].providerProfile.rfind(ai::providerKindName(way == Way::Claude ? ai::ProviderKind::Claude : ai::ProviderKind::LocalCompatible) + ":pp_", 0) == 0,
                     after[0].providerProfile.c_str());  // MG-4650 FR-007: "<kind>:<profile id>"
            QCOMPARE(after[0].inputTokens.value_or(-1), std::int64_t(1000));
            QCOMPARE(after[0].outputTokens.value_or(-1), std::int64_t(200));
            QCOMPARE(after[0].costMicros.value_or(-1), std::int64_t(6000));
        }
    }

    // MG-4842: the plan step shows the very amount that the song's record sets aside when the plan is asked for.
    void planStepShowsWhatIsSetAside() {
        for (const Way way : {Way::Claude, Way::Local}) {
            QTemporaryDir d;
            const auto o = opts(d);
            enterLimits(o.settingsFile, {});
            std::vector<ws::ProviderAttemptRecord> first;
            Mock mock;
            MainWindow w(o);
            const std::string period = w.spendPeriod().toStdString();
            mock.onSend = [&] {
                if (mock.sends == 1) first = songRecord(databaseOf(o), period);
            };
            mock.install(w);
            ready(w, way);
            if (QTest::currentTestFailed()) return;
            // The plan step asks Claude through the studio connection, which reads the key under its own name (ai_connection.cpp); the
            // same invented key goes there too, in this test's memory store.
            if (way == Way::Claude)
                QVERIFY(o.credentialStore->write(QString::fromLatin1(qt::kClaudeCredentialTarget), "sk-ant-api03-" + QString(40, QLatin1Char('F'))).ok());
            AiSongFlowPanel* panel = planStep(w);
            QVERIFY(panel);
            const QString shown = costLine(panel);
            QCOMPARE(mock.sends.load(), 0);
            QVERIFY2(panel->triggerPrimary(), qPrintable(QString(wayName(way)) + ": " + panel->findChild<QLabel*>("aiSongStatus")->text()));
            w.studioShell()->aiSongFlow()->waitForIdle();
            QVERIFY(mock.sends.load() >= 1);
            QCOMPARE(first.size(), std::size_t(1));
            QVERIFY(first[0].reservedCostMicros.has_value());
            const QString amount = QString::number(static_cast<double>(*first[0].reservedCostMicros) / 1e6, 'f', 6);
            QVERIFY2(shown.contains("Set aside for one request: " + amount + " USD (estimated input and the longest possible answer). One repair request may follow."),
                     qPrintable(QString("%1: set aside %2, shown: %3").arg(wayName(way), amount, shown)));
            QVERIFY(!shown.contains("at most"));
        }
    }

    // MG-4842: without a known cost the line gives the reason and no amount; a model on this computer without a price costs nothing.
    void planStepWithoutAKnownCost() {
        for (const int which : {0, 1, 2}) {  // no price; a price, but none for the cached part; a model on this computer
            QTemporaryDir d;
            const auto o = opts(d);
            enterLimits(o.settingsFile, {0, 0, 0, which == 1});
            if (which == 1) {
                QSettings s(o.settingsFile, QSettings::IniFormat);
                auto ps = qt::loadProviderSettings(s);
                ps.cachePrompts = true;
                qt::saveProviderSettings(s, ps);
                s.sync();
            }
            Mock mock;
            MainWindow w(o);
            mock.install(w);
            ready(w, which == 2 ? Way::Local : Way::Claude);
            if (QTest::currentTestFailed()) return;
            AiSongFlowPanel* panel = planStep(w);
            QVERIFY(panel);
            const QString shown = costLine(panel);
            QVERIFY2(shown.contains("24 layers") && shown.endsWith("One repair request may follow.") && !shown.contains("Set aside") && !shown.contains("USD"),
                     qPrintable(shown));
            QCOMPARE(shown.contains("There is no price for test-model yet, so the cost is unknown."), which == 0);
            QCOMPARE(shown.contains("The cost of one request is unknown: no cache-read price"), which == 1);
            QCOMPARE(shown.contains("cost", Qt::CaseInsensitive), which != 2);
            QCOMPARE(mock.sends.load(), 0);
        }
    }

    // The song's record refuses new entries (a trigger in the test database): nothing is sent and the notice says why.
    void recordUnwritableSendsNothing() {
        for (const Way way : {Way::Claude, Way::Local}) {
            QTemporaryDir d;
            const auto o = opts(d);
            enterLimits(o.settingsFile, {});
            Mock mock;
            MainWindow w(o);
            mock.install(w);
            ready(w, way);
            if (QTest::currentTestFailed()) return;
            {
                auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4280"));
                db.setDatabaseName(databaseOf(o));
                QVERIFY(db.open());
                QSqlQuery q(db);
                QVERIFY2(q.exec(QStringLiteral("CREATE TRIGGER mg4280_no_entry BEFORE INSERT ON provider_attempts "
                                               "BEGIN SELECT RAISE(ABORT, 'no entry possible (test)'); END")),
                         qPrintable(q.lastError().text()));
            }
            QSqlDatabase::removeDatabase(QStringLiteral("mg4280"));
            QVERIFY(finished(w, pressCompose(w)));
            QCOMPARE(mock.sends.load(), 0);
            const auto notes = planNotices(w);
            QCOMPARE(notes.size(), std::size_t(1));
            QVERIFY2(has(notes[0], "could not be entered in the song's cost record") && has(notes[0], "nothing was sent") && has(notes[0], "made offline"),
                     notes[0].c_str());
        }
    }
};

MG_QTEST_MAIN(test_mg4280_compose_limits, TestMg4280ComposeLimits)
#include "test_mg4280_compose_limits.moc"
