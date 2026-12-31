// MG-4287: every request follows the person's limits and is entered in the song's cost record, or the cost view says that it is not.
// The person's way through the studio window offscreen (tests/support/studio_accounts.h): the Composer session, the
// Provider studio's status check and batch, the Models panel's connection test and the view "Cost and tokens". Invented
// keys, a MOCK adapter behind the window's real provider chain and a stand-in server on 127.0.0.1; nothing reaches a provider.
#include "mg_test_main.h"
#include <QFileInfo>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTimeZone>
#include <QtTest>
#include <map>

#include "../support/studio_accounts.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/workspace/cost_token_view.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
const char* wayName(Way w) { return w == Way::Claude ? "Claude" : "local model"; }

Start start(Way way, int maxRequests = 0) {
    Start s;
    s.way = way;
    s.maxRequests = maxRequests;
    return s;
}
QString pressCheck(StudioWindow& s) {
    auto* studio = s.w->providerStudio();
    studio->findChild<QPushButton*>("studioCheck")->click();
    return studio->findChild<QLabel*>("studioLastCheck")->text();
}
QString pressTest(StudioWindow& s) {
    s.w->models()->findChild<QPushButton*>("testLlmConnection")->click();
    return s.w->models()->findChild<QLabel*>("llmTestResult")->text();
}
QString sessionLog(StudioWindow& s) { return s.w->composerSession()->logView()->toPlainText(); }

// One press: the entry is open when the request reaches the MOCK and completed with the reported use afterwards.
void enteredOnce(StudioWindow& s, Way way, const char* role, QString (*press)(StudioWindow&)) {
    std::vector<ws::ProviderAttemptRecord> onTheWay;
    const std::string period = s.w->spendPeriod().toStdString();
    s.requests.onSend = [&] { onTheWay = s.songRecord(period); };
    const QString said = press(s);
    s.requests.onSend = nullptr;
    QVERIFY2(s.requests.count() == 1, qPrintable(said));
    QVERIFY2(onTheWay.size() == 1, qPrintable(QString("%1: %2 entries when the request was sent").arg(wayName(way)).arg(onTheWay.size())));
    QVERIFY(ws::attemptStateOpen(onTheWay[0].state));
    const auto after = s.songRecord();
    QCOMPARE(after.size(), std::size_t(1));
    QVERIFY(after[0].state == ws::AttemptState::Completed);
    QCOMPARE(after[0].role, std::string(role));
    QVERIFY2(after[0].providerProfile.rfind(ai::providerKindName(way == Way::Claude ? ai::ProviderKind::Claude : ai::ProviderKind::LocalCompatible) + ":pp_", 0) == 0,
             after[0].providerProfile.c_str());  // MG-4650 FR-007: "<kind>:<profile id>"
    QCOMPARE(after[0].inputTokens.value_or(-1), std::int64_t(1000));
    QCOMPARE(after[0].outputTokens.value_or(-1), std::int64_t(200));
    QCOMPARE(after[0].costMicros.value_or(-1), std::int64_t(6000));
}

// The song's cost record refuses new entries: one press sends nothing and says why.
void unwritable(StudioWindow& s, QString (*press)(StudioWindow&)) {
    s.refuseEntries();
    if (QTest::currentTestFailed()) return;
    const QString said = press(s);
    QVERIFY2(s.requests.count() == 0, qPrintable(said));
    QVERIFY2(said.contains("could not be entered in the song's cost record") && said.contains("nothing was sent"), qPrintable(said));
}
}  // namespace

class TestMg4287EverySendBooked : public QObject {
    Q_OBJECT
private slots:
    void sessionLimitOverRuns();
    void sessionCancelledRunCounts();
    void sessionCountGoesOnInSong();
    void noLimitRunsBoth();
    void statusCheckEntered();
    void statusCheckUnwritable();
    void connectionTestLimited();
    void connectionTestEntered();
    void connectionTestUnwritable();
    void noSongNoEntry();
    void costViewNamesBatches();
    void planRetryKeepsConsent();
    void planRetryKeepsLimit();
    void sameSecondWindowsApart();
    void sameSecondReopenKeepsRecords();
};

// A request limit of 1 holds over two runs. Raised to 2, it allows one more request. The other way has a count of its own.
void TestMg4287EverySendBooked::sessionLimitOverRuns() {
    for (const Way way : {Way::Claude, Way::Local}) {
        StudioWindow s;
        s.open(start(way, 1));
        if (QTest::currentTestFailed()) return;
        s.runSession();
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.requests.count(), 1);
        s.runSession();
        if (QTest::currentTestFailed()) return;
        QVERIFY2(s.requests.count() == 1, qPrintable(QString("%1: %2 requests with a limit of 1").arg(wayName(way)).arg(s.requests.count())));
        QVERIFY2(sessionLog(s).contains("budget.requests"), qPrintable(sessionLog(s)));
        s.setLimits(start(way, 2));
        s.runSession();
        s.runSession();
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.requests.count(), 2);
        QCOMPARE(s.songRecord().size(), std::size_t(2));
        if (way == Way::Local) continue;
        s.w->models()->setProvider(qt::ProviderChoice::LocalCompatible);
        s.setLimits(start(Way::Local, 1));
        s.sessionNoticesTheNewAi();
        if (QTest::currentTestFailed()) return;
        s.runSession();
        s.runSession();
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.requests.count(), 3);
    }
}

// The person cancels while the request is on its way. It counts: the next run sends nothing.
void TestMg4287EverySendBooked::sessionCancelledRunCounts() {
    StudioWindow s;
    s.open(start(Way::Claude, 1));
    if (QTest::currentTestFailed()) return;
    s.requests.onSend = [&s] {
        QMetaObject::invokeMethod(s.w.get(), [&s] { s.w->composerSession()->cancel(); }, Qt::BlockingQueuedConnection);
    };
    s.runSession();
    if (QTest::currentTestFailed()) return;
    s.requests.onSend = nullptr;
    QCOMPARE(s.requests.count(), 1);
    s.runSession();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 1);
}

// A song is opened after a run without one: the count goes on, and the next request is entered in that song.
void TestMg4287EverySendBooked::sessionCountGoesOnInSong() {
    StudioWindow s;
    Start how = start(Way::Claude, 2);
    how.workspace = false;
    s.open(how);
    if (QTest::currentTestFailed()) return;
    s.runSession();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 1);
    const Status opened = s.w->document()->attachWorkspace(QFileInfo(s.database()).path(), QStringLiteral("Song"));
    QVERIFY2(opened.ok(), opened.ok() ? "" : opened.error().message.c_str());
    s.runSession();
    s.runSession();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 2);
    QCOMPARE(s.songRecord().size(), std::size_t(1));
}

// Control: without a limit both runs send, and both requests are in the record, each under the role of the composer that
// asked (MG-833; "composer_session" stands only for a request without a role).
void TestMg4287EverySendBooked::noLimitRunsBoth() {
    for (const Way way : {Way::Claude, Way::Local}) {
        StudioWindow s;
        s.open(start(way));
        if (QTest::currentTestFailed()) return;
        s.runSession();
        s.runSession();
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.requests.count(), 2);
        const auto record = s.songRecord();
        QCOMPARE(record.size(), std::size_t(2));
        for (const auto& r : record) QVERIFY2(orch::findRoleProfile(r.role), r.role.c_str());
    }
}

void TestMg4287EverySendBooked::statusCheckEntered() {
    for (const Way way : {Way::Claude, Way::Local}) {
        StudioWindow s;
        s.open(start(way));
        if (QTest::currentTestFailed()) return;
        enteredOnce(s, way, "status_check", pressCheck);
        if (QTest::currentTestFailed()) return;
        // A check that the person approved above the limit is entered too.
        QVERIFY(s.w->providerStudio()->setBudget(1, 0, 0));
        s.w->providerStudio()->setOverCapApprover([](const ai::OverCapRequest&) { return true; });
        pressCheck(s);
        QCOMPARE(s.requests.count(), 2);
        QCOMPARE(s.songRecord().size(), std::size_t(2));
    }
}
void TestMg4287EverySendBooked::statusCheckUnwritable() {
    StudioWindow s;
    s.open(start(Way::Claude));
    if (QTest::currentTestFailed()) return;
    unwritable(s, pressCheck);
}

// The Models panel's test: limits over all tests, and honest words when nothing was sent.
void TestMg4287EverySendBooked::connectionTestLimited() {
    StudioWindow s;
    s.open(start(Way::Local, 1));
    if (QTest::currentTestFailed()) return;
    const QString first = pressTest(s);
    QVERIFY2(first.contains("Connected"), qPrintable(first));
    const QString second = pressTest(s);
    QVERIFY2(s.requests.count() == 1, qPrintable(QString("%1 requests with a limit of 1").arg(s.requests.count())));
    QVERIFY2(second.contains("Not contacted") && second.contains("nothing was sent") && second.contains("your request limit of 1 (used 1 since this window opened"), qPrintable(second));
    QVERIFY2(!second.contains("failed"), qPrintable(second));
    s.setLimits(start(Way::Local, 2));
    pressTest(s);
    pressTest(s);
    QCOMPARE(s.requests.count(), 2);

    StudioWindow noPrice;
    Start how = start(Way::Local);
    how.priced = false;
    how.maxCost = 5;
    noPrice.open(how);
    if (QTest::currentTestFailed()) return;
    const QString said = pressTest(noPrice);
    QCOMPARE(noPrice.requests.count(), 0);
    QVERIFY2(said.contains("Not contacted") && said.contains("nothing was sent"), qPrintable(said));
}
void TestMg4287EverySendBooked::connectionTestEntered() {
    StudioWindow s;
    s.open(start(Way::Local));
    if (QTest::currentTestFailed()) return;
    enteredOnce(s, Way::Local, "connection_test", pressTest);
}
void TestMg4287EverySendBooked::connectionTestUnwritable() {
    StudioWindow s;
    s.open(start(Way::Local));
    if (QTest::currentTestFailed()) return;
    unwritable(s, pressTest);
}

// Control: without a song there is no record to enter anything in, and both still send.
void TestMg4287EverySendBooked::noSongNoEntry() {
    StudioWindow s;
    Start how = start(Way::Local);
    how.workspace = false;
    s.open(how);
    if (QTest::currentTestFailed()) return;
    const QString test = pressTest(s), check = pressCheck(s);
    QVERIFY2(s.requests.count() == 2, qPrintable(test + " | " + check));
    QVERIFY(!QFileInfo::exists(s.database()));
}

// A batch adds no entry to the song's record, and the view of that record says so.
void TestMg4287EverySendBooked::costViewNamesBatches() {
    StudioWindow s;
    s.server.body = R"({"id":"msgbatch_T1","type":"message_batch","processing_status":"in_progress","results_url":null})";
    s.open(start(Way::Claude));
    if (QTest::currentTestFailed()) return;
    auto* studio = s.w->providerStudio();
    studio->setBatchSave([](const ai::BatchRecord&) { return okStatus(); });
    studio->findChild<QPushButton*>("studioBatchOffer")->click();
    studio->findChild<QPushButton*>("studioBatchSend")->click();
    QVERIFY2(s.server.requests.size() == 1, qPrintable(studio->findChild<QLabel*>("studioBatchNote")->text()));
    QCOMPARE(s.songRecord().size(), std::size_t(0));
    auto* shell = s.w->studioShell();
    QVERIFY(shell);
    (void)shell->setLevel(mg::shell::Level::Professional);
    QVERIFY(shell->openCataloguePanel(QStringLiteral("tab:dockComposer/cost_tokens")));
    QCoreApplication::processEvents();
    auto* tabs = s.w->findChild<QTabWidget*>("composerTabs");  // a tab of the AI composer, not a view of the Review page
    QVERIFY(tabs && tabs->currentWidget());
    QCOMPARE(tabs->currentWidget()->property("mgTab").toString(), QStringLiteral("cost_tokens"));
    auto* costNote = tabs->currentWidget()->findChild<QLabel*>("costNote");
    QVERIFY(costNote);
    const QString note = costNote->text();
    QVERIFY2(note.contains("Batch requests") && note.contains("not included") && note.contains("Provider studio counts them"), qPrintable(note));
}

namespace {
AiSongFlowPanel* planPage(StudioWindow& s, BriefPanel** brief = nullptr) {
    AiSongFlowPanel* page = nullptr;
    auto* tabs = s.w->findChild<QTabWidget*>("composerTabs");
    for (int i = 0; tabs && i < tabs->count(); ++i) {
        if (auto* p = qobject_cast<AiSongFlowPanel*>(tabs->widget(i))) page = p;
        if (auto* b = qobject_cast<BriefPanel*>(tabs->widget(i)); b && brief) *brief = b;
    }
    return page;
}
void finish(StudioWindow& s) {
    s.w->studioShell()->aiSongFlow()->waitForIdle();
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
// The plan attempts stored in the song: id, state, the plan's text and what it retried.
std::vector<std::string> storedPlans(StudioWindow& s) {
    std::vector<std::string> out;
    orch::SongSessionPlanner planner(*s.w->document()->workspaceService());
    if (auto h = planner.history(); h.ok())
        for (const auto& a : h.value()) out.push_back(a.attempt + "|" + std::to_string(int(a.status)) + "|" + a.mgl + "|" + a.retryOf);
    return out;
}
// One stored plan, then a request that the provider answers with "too many requests": two requests, both in the record.
void planThenRateLimit(StudioWindow& s, int maxRequests) {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") s.requests.answer = e.text;
    Start how = start(Way::Claude, maxRequests);
    how.paidAddress = true;  // never reached, the MOCK answers
    s.open(how);
    if (QTest::currentTestFailed()) return;
    BriefPanel* brief = nullptr;
    QVERIFY(planPage(s, &brief) && brief);
    composer::SongBrief b;
    b.prompt = "A bright pop song with a clear chorus.";
    brief->setBrief(b);
    AiSongFlow* flow = s.w->studioShell()->aiSongFlow();
    QVERIFY2(flow->askForPlan(), qPrintable(flow->statusText()));
    finish(s);
    QVERIFY2(flow->proposal().has_value(), qPrintable(flow->statusText()));
    s.requests.rateLimited = true;
    QVERIFY2(flow->askForPlan(), qPrintable(flow->statusText()));
    finish(s);
    s.requests.rateLimited = false;
    QVERIFY2(flow->retryAvailable(), qPrintable(flow->statusText()));
    QCOMPARE(s.requests.count(), 2);
    QCOMPARE(s.songRecord().size(), std::size_t(2));
}
}  // namespace

// MG-1316 FR-007: the person no longer allows the network: the retry asks, is refused, sends, books and records nothing.
void TestMg4287EverySendBooked::planRetryKeepsConsent() {
    StudioWindow s;
    planThenRateLimit(s, 0);
    if (QTest::currentTestFailed()) return;
    int asked = 0;
    s.w->consentStore().revokeAll();
    s.w->setConsentPrompter([&asked](const qt::ConsentRequest&) {
        ++asked;
        return qt::ConsentScope::None;
    });
    const auto plans = storedPlans(s);
    planPage(s)->retryButton()->click();
    finish(s);
    const QString said = s.w->studioShell()->aiSongFlow()->statusText();
    QVERIFY2(asked == 1, qPrintable(said));
    QVERIFY2(s.requests.count() == 2, qPrintable(said));
    QCOMPARE(s.songRecord().size(), std::size_t(2));
    QVERIFY(storedPlans(s) == plans);
    QVERIFY2(said.contains("nothing was sent"), qPrintable(said));
}

// MG-1316 FR-007: the request limit is used up: the retry sends and books nothing, and the stored plans stay as they were.
void TestMg4287EverySendBooked::planRetryKeepsLimit() {
    StudioWindow s;
    planThenRateLimit(s, 2);
    if (QTest::currentTestFailed()) return;
    const auto plans = storedPlans(s);
    planPage(s)->retryButton()->click();
    finish(s);
    const QString said = s.w->studioShell()->aiSongFlow()->statusText();
    QVERIFY2(s.requests.count() == 2, qPrintable(said));
    QCOMPARE(s.songRecord().size(), std::size_t(2));
    auto after = storedPlans(s);
    QVERIFY2(after.size() >= plans.size(), "a stored plan attempt is gone");
    after.resize(plans.size());
    QVERIFY(after == plans);
    QVERIFY2(said.contains("budget") || said.contains("limit"), qPrintable(said));
}

namespace {
// Every period in the song's cost record with its number of entries.
std::map<std::string, std::size_t> periodsOf(const QString& database) {
    std::map<std::string, std::size_t> out;
    auto store = ws::SqliteWorkspaceStore::open(database.toStdString(), ws::SqliteOptions{});
    if (!store.ok()) return out;
    auto periods = ws::budgetPeriods(*store.value());
    if (!periods.ok()) return out;
    ws::ProviderBudgetLedger ledger(*store.value());
    for (const auto& p : periods.value())
        if (auto rows = ledger.attempts(p.label); p.exists && rows.ok()) out[p.label] = rows.value().size();
    return out;
}
const QDateTime kSameTime(QDate(2026, 12, 25), QTime(21, 57, 11, 250), QTimeZone::UTC);
// As every studio wrote it before the period was made unique: "studio <second>Z", the same second as kSameTime.
const std::string kOldPeriod = "studio 2026-12-25 21:57:11Z";
}  // namespace

// Two windows open at once, started at the same time: each has a budget period of its own.
void TestMg4287EverySendBooked::sameSecondWindowsApart() {
    Start how = start(Way::Claude);
    how.startedAt = kSameTime;
    StudioWindow a, b;
    a.open(how);
    if (QTest::currentTestFailed()) return;
    b.open(how);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(a.w->spendPeriod() != b.w->spendPeriod(), qPrintable(a.w->spendPeriod()));
    for (StudioWindow* s : {&a, &b}) {
        const QString period = s->w->spendPeriod();
        QVERIFY2(period.startsWith("studio 2026-12-25 21:57:11") && period.size() <= 64, qPrintable(period));
        pressCheck(*s);
        QCOMPARE(s->requests.count(), 1);
        QCOMPARE(s->songRecord().size(), std::size_t(1));
    }
}

// The same song, closed and opened again within the second, after a studio that still wrote the old form of the period:
// every window's entries stay in its own period, the old ones are read (an interrupted one becomes uncertain and stays
// charged), and over all periods each request counts once.
void TestMg4287EverySendBooked::sameSecondReopenKeepsRecords() {
    StudioWindow s;
    Start how = start(Way::Claude);
    how.startedAt = kSameTime;
    s.open(how);
    if (QTest::currentTestFailed()) return;
    pressCheck(s);
    const std::string first = s.w->spendPeriod().toStdString();
    s.w.reset();  // the studio closes; the song's lock is released
    {
        auto store = ws::SqliteWorkspaceStore::open(s.database().toStdString(), ws::SqliteOptions{});
        QVERIFY(store.ok());
        ws::ProviderBudgetLedger ledger(*store.value());
        ws::BudgetLimitValues none;
        none.currency = "USD";
        QVERIFY(ledger.openSession(kOldPeriod, none).ok());
        ws::ReservationRequest r;
        r.sessionLabel = kOldPeriod;
        r.role = "planner";
        r.providerProfile = "claude";
        r.model = "old-model";
        r.inputTokens = 500;
        r.outputTokens = 100;
        r.costMicros = 3000;
        auto done = ledger.reserve(r), cut = ledger.reserve(r);
        QVERIFY(done.ok() && cut.ok());
        QVERIFY(ledger.markDispatched(done.value().id).ok() && ledger.markDispatched(cut.value().id).ok());
        ws::Settlement st;
        st.usageKnown = true;
        st.inputTokens = 400;
        st.outputTokens = 50;
        st.costMicros = 2000;
        QVERIFY(ledger.settle(done.value().id, st).ok());
    }
    for (int again = 0; again < 2; ++again) {
        s.open(how);
        if (QTest::currentTestFailed()) return;
        const std::string second = s.w->spendPeriod().toStdString();
        QVERIFY2(second != first && second != kOldPeriod, second.c_str());
        QCOMPARE(s.songRecord().size(), std::size_t(0));  // a new window starts at nothing
        pressCheck(s);
        QCOMPARE(s.songRecord().size(), std::size_t(1));
        QCOMPARE(s.songRecord(first).size(), std::size_t(1));
        const auto old = s.songRecord(kOldPeriod);
        QCOMPARE(old.size(), std::size_t(2));
        const auto used = ws::sumUsage(old);
        QCOMPARE(used.requests, std::int64_t(2));
        QCOMPARE(used.uncertainAttempts, 1);
        QCOMPARE(used.openAttempts, 0);
        QCOMPARE(used.knownCostMicros, std::int64_t(5000));  // 2000 reported, 3000 kept at the reservation
        std::size_t all = 0;
        for (const auto& [label, n] : periodsOf(s.database())) all += n;
        QCOMPARE(all, std::size_t(4 + again));  // the first window's, the old two, and one of each window since
        QCOMPARE(s.requests.count(), 2 + again);  // the checks pressed; opening sent nothing
        s.w.reset();
    }
}

MG_QTEST_MAIN(test_mg4287_every_send_booked, TestMg4287EverySendBooked)
#include "test_mg4287_every_send_booked.moc"
