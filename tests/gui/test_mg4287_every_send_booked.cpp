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
#include <QtTest>

#include "../support/studio_accounts.h"
#include "midigenesis/orchestration/role.h"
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
    QCOMPARE(after[0].providerProfile, ai::providerKindName(way == Way::Claude ? ai::ProviderKind::Claude : ai::ProviderKind::LocalCompatible));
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
    QVERIFY2(second.contains("Not contacted") && second.contains("nothing was sent") && second.contains("requests limit"), qPrintable(second));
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

MG_QTEST_MAIN(test_mg4287_every_send_booked, TestMg4287EverySendBooked)
#include "test_mg4287_every_send_booked.moc"
