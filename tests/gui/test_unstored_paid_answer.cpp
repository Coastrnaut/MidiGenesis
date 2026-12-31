// MG-5292: the song can't store an answer of an AI session or of Compose with AI. The person sees its words in that tab, can copy
// and save them, and is asked before they are lost. The person's way: the studio window offscreen; another program's rule in the song
// file refuses the record. The model is a scripted MOCK that counts its requests (no network, no key, no spend).
#include "mg_test_main.h"
#include "paid_answer_studio.h"

using namespace paid_answer;

namespace {

const QString kSessionTail = QStringLiteral(" You can read, copy or save it in the Session tab.");
QString w1(const char* role) {
    return QStringLiteral("An answer of %1 could not be stored in the song, so nothing more was sent.").arg(titleOf(role)) + kSessionTail +
           QStringLiteral(" It may already have been charged.");
}
QString w2(const char* role) {
    return QStringLiteral("An answer of %1 could not be recorded in the song, so nothing more was sent. The changes that could be used are in the list. "
                          "It may already have been charged.").arg(titleOf(role));
}
const QString kPlanTail = QStringLiteral(" You can read, copy or save it above.");
const QString kNotSent = QStringLiteral("Nothing was sent. The earlier answer is kept in the Session tab.");
const QString kPlanNotSent = QStringLiteral("Nothing was sent. The earlier reply is kept above.");

Status lockAll(Composition& c) {
    for (auto& t : c.tracks) t.locked = true;
    return okStatus();
}

}  // namespace

class TestUnstoredPaidAnswer : public QObject {
    Q_OBJECT
private slots:
    void sessionAnswerShown_data();
    void sessionAnswerShown();
    void sessionUsedAnswerNotShown();
    void sessionUsedAnswerAllRefused();
    void sessionOtherModelAnswerShown();
    void sessionNoTextSaysSo();
    void sessionResumedAnswerShown();
    void sessionOfflineChangesDontCount();
    void sessionDecidedOnce();
    void sessionDeletedStaysDeleted();
    void sessionLeftSong();
    void planAnswerShown();
    void planRepairNotRecorded();
    void planCancelledAnswerShown();
    void planPausedRepairShown();
    void planWithoutMglShown();
    void planDeletedMessage();
    void planFailureWithoutText();
    void closeAsksSession();
    void closeAsksPlan();
    void closeAsksBothOnce();
    void closeBeforeTheEndIsToldAsks();
    void closeDuringTheRunAsks();
    void endOfWindowsSessionAsksNothing();
    void freeModelQuestion();
    void nextSessionAsks();
    void resumeAsks();
    void nextPlanAsks();
    void retryAsks();
    void offlineStartLeavesTheBox();
    void refusedConsentLeavesTheBox();
    void approvedPlanGoBack();
    void otherSongLeavesTheBox();
    void textIsInNoFile();

private:
    void nextSessionOrder();
};

// ---- user story 1: the Session tab ----

void TestUnstoredPaidAnswer::sessionAnswerShown_data() {
    QTest::addColumn<bool>("tools");
    QTest::addColumn<bool>("readable");
    QTest::newRow("without tools, the run could use it") << false << true;
    QTest::newRow("with tools") << true << true;
    QTest::newRow("without tools, nobody could read it") << false << false;
}
void TestUnstoredPaidAnswer::sessionAnswerShown() {
    QFETCH(bool, tools);
    QFETCH(bool, readable);
    const std::string words = readable ? kReadable : kUnreadable;
    QTemporaryDir d;
    Studio s(d);
    s.tools = tools;
    if (tools) s.roles = {kMaker};
    QVERIFY2(s.lose(says(words)), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), words);
    QVERIFY(!s.plan().shown());
    const char* role = tools ? kMaker : kChecker;
    SAYS(s.run()->statusText(), w1(role));
    SAYS_NOT(s.run()->statusText(), QStringLiteral("That answer is lost"));
    SAYS(s.session().w->whereText(), QStringLiteral("This is the answer of %1.").arg(titleOf(role)));
    copyAndSave(s.session(), s.d.filePath("saved.txt"), words);
}

void TestUnstoredPaidAnswer::sessionUsedAnswerNotShown() {
    QTemporaryDir d;
    Studio s(d);
    s.fromBrief = true;
    QVERIFY2(s.lose(says(kLeadPlan)), qPrintable(s.run()->statusText()));
    int open = 0;
    for (const auto& r : s.run()->proposalRows()) open += r.approvable && r.role == QLatin1String(kLead) ? 1 : 0;
    QCOMPARE(open, 1);
    SAYS(s.run()->statusText(), w2(kLead));
    QVERIFY(!s.session().shown());
}

void TestUnstoredPaidAnswer::sessionUsedAnswerAllRefused() {
    QTemporaryDir d;
    Studio s(d);
    s.fromBrief = true;
    QVERIFY2(s.lose(says(kLeadPlan), 1, kAnswered, [&] { QVERIFY(s.doc()->apply("lock", lockAll)); }), qPrintable(s.run()->statusText()));
    for (const auto& r : s.run()->proposalRows()) QVERIFY(!r.approvable);
    SHOWS(s.session(), kLeadPlan);
    SAYS(s.run()->statusText(), w1(kLead));
}

void TestUnstoredPaidAnswer::sessionOtherModelAnswerShown() {
    QTemporaryDir d;
    Studio s(d);
    auto other = fails(ai::kPinMismatchCode, 200, ai::FailureKind::PolicyRefused);
    other.refusedText = kUnreadable;
    QVERIFY2(s.lose(other, 1, orch::kRefusedAnswerEvent), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kUnreadable);
    SAYS(s.run()->statusText(), w1(kChecker));
}

void TestUnstoredPaidAnswer::sessionNoTextSaysSo() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(fails("http.400", 400, ai::FailureKind::InvalidRequest), 1, kFailed), qPrintable(s.run()->statusText()));
    SAYS(s.run()->statusText(), QStringLiteral("The outcome of a request for %1 could not be stored in the song, so nothing more was sent. "
                                               "It may already have been charged.").arg(titleOf(kChecker)));
    SAYS_NOT(s.run()->statusText(), kSessionTail.trimmed());
    QVERIFY(!s.session().shown());
}

// The list of a resumed run carries an earlier change of the same role with the same id. The new answer isn't recorded, and all of
// its own changes are refused.
void TestUnstoredPaidAnswer::sessionResumedAnswerShown() {
    const std::vector<std::string> roles = {"music_theorist", kChecker, kMaker};
    std::vector<orch::SessionProposal> whole;
    {
        QTemporaryDir d;
        Studio s(d);
        s.roles = roles;
        const auto sid = s.newSession();
        QVERIFY(sid);
        s.run()->setDurableLoopSession(sid);
        QVERIFY(s.start(std::make_shared<Mock>(std::vector{says(kReadable)})));
        s.ended();
        QCOMPARE(s.mock->requests.load(), 3);
        for (const auto& p : s.run()->coordinator()->proposals())
            if (p.role == kMaker) whole.push_back(p);
        QVERIFY(!whole.empty());
    }
    QTemporaryDir d;
    {
        Studio s(d);  // the studio is closed while the first of the two answers is on its way
        s.roles = roles;
        const auto sid = s.newSession();
        QVERIFY(sid);
        s.run()->setDurableLoopSession(sid);
        QVERIFY(s.start(std::make_shared<Mock>(std::vector{says(kReadable)}, 2)));
        QTRY_VERIFY_WITH_TIMEOUT(s.mock->held.load(), 60000);
        QVERIFY(s.run()->pause());
        s.mock->released = true;
        QTRY_VERIFY_WITH_TIMEOUT(!s.run()->requestInFlight(), 30000);
        s.run()->endForClose();
        s.ended();
        QCOMPARE(s.mock->requests.load(), 2);
    }
    {
        Studio s(d);
        const auto text = s.doc()->draft(QString::fromUtf8(ws::kSessionDraftKey));
        QVERIFY(text);
        auto rec = ws::parseSessionRecord(text->toStdString());
        QVERIFY(rec.ok() && !rec.value().proposals.empty());
        auto copy = rec.value().proposals.front();
        copy.id = whole.front().id;
        copy.role = kMaker;
        copy.summary = whole.front().summary;
        rec.value().proposals.push_back(std::move(copy));
        QVERIFY(s.doc()->saveDraftOn(s.doc()->activeBranchId(), QString::fromUtf8(ws::kSessionDraftKey),
                                     QString::fromStdString(ws::sessionRecordToJson(rec.value()).dump())).ok());
    }
    Studio s(d);
    s.mock = std::make_shared<Mock>(std::vector{says(kReadable)}, 1);
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(s.mock->held.load(), 60000);
    QVERIFY(s.doc()->apply("lock", lockAll));
    {
        OtherProgram other(s.song);
        QVERIFY(other.refuse(kAnswered));
        s.mock->released = true;
        s.ended();
    }
    QCOMPARE(s.mock->requests.load(), 1);
    SHOWS(s.session(), kReadable);
    SAYS(s.run()->statusText(), w1(kMaker));
    SAYS_NOT(s.run()->statusText(), QStringLiteral("could not be recorded in the song"));
}

void TestUnstoredPaidAnswer::sessionOfflineChangesDontCount() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kUnreadable), 2), qPrintable(s.run()->statusText()));
    int offline = 0;
    for (const auto& p : s.run()->coordinator()->proposals()) offline += p.role == kMaker ? 1 : 0;
    QVERIFY(offline > 0);  // the offline engine worked in its place
    SHOWS(s.session(), kUnreadable);
    SAYS(s.run()->statusText(), w1(kMaker));
}

void TestUnstoredPaidAnswer::sessionDecidedOnce() {
    {  // used and listed: rejecting its changes brings no box
        QTemporaryDir d;
        Studio s(d);
        s.fromBrief = true;
        QVERIFY2(s.lose(says(kLeadPlan)), qPrintable(s.run()->statusText()));
        for (int guard = 0; guard < 8; ++guard) {
            const auto rows = s.run()->proposalRows();
            const auto at = std::find_if(rows.begin(), rows.end(), [](const auto& r) { return r.approvable; });
            if (at == rows.end()) break;
            QVERIFY(s.run()->rejectRow(static_cast<int>(at - rows.begin())));
        }
        SAYS_NOT(s.run()->statusText(), kSessionTail.trimmed());
        QVERIFY(!s.session().shown());
    }
    // shown beside an offline change: a decision, Cancel and showing the song again leave it, and it doesn't come back after Delete
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kUnreadable), 2), qPrintable(s.run()->statusText()));
    const auto rows = s.run()->proposalRows();
    const auto at = std::find_if(rows.begin(), rows.end(), [](const auto& r) { return r.approvable; });
    QVERIFY(at != rows.end());
    QVERIFY(s.run()->approveRow(static_cast<int>(at - rows.begin())));
    SHOWS(s.session(), kUnreadable);
    s.run()->cancel();
    SHOWS(s.session(), kUnreadable);
    {
        Presser discard(QStringLiteral("Discard the answer"));
        s.session().press("aiVerbReplyDelete");
        QCOMPARE(discard.asked, QStringList{kPaidQuestion});
    }
    s.doc()->undo();
    s.doc()->redo();
    s.run()->cancel();
    QVERIFY(!s.session().shown());
}

// A generation of Compose with AI: its tab says the session's words, and after Delete neither tab points to the box.
void TestUnstoredPaidAnswer::sessionDeletedStaysDeleted() {
    QTemporaryDir d;
    Studio s(d);
    s.brief();
    s.planMock = std::make_shared<Mock>(std::vector{says(goodPlan()), says(kUnreadable)}, 2);
    QVERIFY(s.flow()->askForPlan());
    s.flow()->waitForIdle();
    QCoreApplication::processEvents();
    QVERIFY2(s.flow()->proposal(), qPrintable(s.flow()->statusText()));
    QVERIFY2(s.flow()->approvePlan(), qPrintable(s.flow()->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(s.planMock->held.load(), 60000);
    {
        OtherProgram other(s.song);
        QVERIFY(other.refuse(kAnswered));
        s.planMock->released = true;
        s.ended();
        QVERIFY(other.allow());
    }
    // Two roles ask at the same time; with MG-5293 the box also has the other's answer, which nobody could read either.
    QVERIFY2(s.session().shown() && s.session().text().find(kUnreadable) != std::string::npos, s.session().text().c_str());
    SAYS(s.run()->statusText(), kSessionTail);
    SAYS(s.flow()->statusText(), kSessionTail);
    Presser discard(QStringLiteral("Discard the answer"));
    s.session().press("aiVerbReplyDelete");
    QCOMPARE(discard.asked.size(), 1);
    QVERIFY(!s.session().shown());
    for (const QString& said : {s.run()->statusText(), s.flow()->statusText()}) {
        SAYS_NOT(said, kSessionTail.trimmed());
        SAYS(said, QStringLiteral("could not be stored in the song, so nothing more was sent."));
    }
}

void TestUnstoredPaidAnswer::sessionLeftSong() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable), 1, kAnswered,
                    [&] {
                        Composition other = s.doc()->comp();
                        other.title = "Another song";
                        QVERIFY(s.doc()->loadSong(other, "Open project").ok());
                    }),
             qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    SAYS_NOT(s.run()->statusText(), QStringLiteral("Answers that arrived"));
}

// ---- user story 2: Compose with AI ----

void TestUnstoredPaidAnswer::planAnswerShown() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(goodPlan())}));
    SHOWS(s.plan(), goodPlan());
    QVERIFY(!s.session().shown());
    const QString said = s.flow()->statusText();
    QVERIFY2(said.startsWith(QStringLiteral("The AI's answer arrived but could not be stored in the song: ")) &&
                 said.endsWith(kPlanTail + QStringLiteral(" Nothing more is sent, and the request keeps an unknown outcome.")),
             qPrintable(said));
    QVERIFY(!s.flow()->isBusy() && !s.flow()->proposal());
    copyAndSave(s.plan(), s.d.filePath("plan.txt"), goodPlan());
}

void TestUnstoredPaidAnswer::planRepairNotRecorded() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(kBadPlan), says(goodPlan())}, orch::kLlmPlanRequestEvent));
    SHOWS(s.plan(), kBadPlan);
    QCOMPARE(s.planMock->requests.load(), 1);
}

void TestUnstoredPaidAnswer::planCancelledAnswerShown() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(kQuestion)}, orch::kLlmPlanResultEvent, [&] { s.flow()->cancel(); }));
    SHOWS(s.plan(), kQuestion);
    QCOMPARE(s.planMock->requests.load(), 1);
}

// Saving is paused before the repair, and the song can't store that end either.
void TestUnstoredPaidAnswer::planPausedRepairShown() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(kQuestion)}, orch::kLlmPlanResultEvent, [&] { s.doc()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"}); }));
    s.doc()->saveTracker()->clearFailure();
    SHOWS(s.plan(), kQuestion);
    QCOMPARE(s.planMock->requests.load(), 1);
}

// The song's record of the repair holds only the part from the line "MGL 1", and this reply has none.
void TestUnstoredPaidAnswer::planWithoutMglShown() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(kQuestion), says(goodPlan())}));
    SHOWS(s.plan(), kQuestion + "\n\n" + goodPlan());
    QCOMPARE(s.planMock->requests.load(), 2);
}

void TestUnstoredPaidAnswer::planDeletedMessage() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(goodPlan())}));
    QVERIFY(s.plan().shown());
    Presser discard(QStringLiteral("Discard the answer"));
    s.plan().press("aiVerbReplyDelete");
    QVERIFY(!s.plan().shown());
    SAYS_NOT(s.flow()->statusText(), kPlanTail.trimmed());
    SAYS(s.flow()->statusText(), QStringLiteral("could not be stored in the song"));
}

void TestUnstoredPaidAnswer::planFailureWithoutText() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({fails("http.500", 500)}));
    const QString said = s.flow()->statusText();
    QVERIFY2(said.startsWith(QStringLiteral("The outcome of the request could not be stored in the song: ")) &&
                 said.endsWith(QStringLiteral(" Nothing more is sent, and the request keeps an unknown outcome.")),
             qPrintable(said));
    SAYS_NOT(said, kPlanTail.trimmed());
    QVERIFY(!s.plan().shown());
}

// ---- user story 3: closing and the next request ask first ----

namespace {
// Go back keeps the window and the text; a saved file that holds all of it ends the question, a changed one doesn't; Discard closes.
void closeAsks(Studio& s, bool plan, const std::string& words) {
    const auto box = [&] { return plan ? s.plan() : s.session(); };
    SHOWS(box(), words);
    s.w->composeWithAi();  // the tab with the answer comes to the front by itself
    {
        Presser back(QStringLiteral("Go back"));
        bool front = false;
        back.look = [&] { front = box().w->isVisible(); };
        QVERIFY(!s.w->close());
        QCOMPARE(back.asked, QStringList{kPaidQuestion});
        QVERIFY2(front, "the answer is behind another tab while the question is open");
        SAYS(s.w->statusBar()->currentMessage(), QStringLiteral("Not closed: an answer of the AI is only in this window."));
    }
    QVERIFY(s.w->isVisible());
    SHOWS(box(), words);
    const QString file = s.d.filePath("kept.txt");
    box().w->setSavePathRunner([file](const QString&) { return file; });
    box().press("aiAnswerSave");
    {
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("changed") > 0);
    }
    Presser discard(QStringLiteral("Discard the answer"));
    QVERIFY(s.w->close());
    QCOMPARE(discard.asked, QStringList{kPaidQuestion});
}
}  // namespace

void TestUnstoredPaidAnswer::closeAsksSession() {
    QTemporaryDir d;
    {
        Studio s(d);
        QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
        closeAsks(s, false, kReadable);
        if (QTest::currentTestFailed()) return;
    }
    QTemporaryDir again;
    Studio s(again);  // saved: no question
    QVERIFY(s.lose(says(kReadable)) && s.session().shown());
    s.session().w->setSavePathRunner([&](const QString&) { return s.d.filePath("kept.txt"); });
    s.session().press("aiAnswerSave");
    Presser back(QStringLiteral("Go back"));
    QVERIFY(s.w->close());
    QCOMPARE(back.asked, QStringList());
    back.timer.stop();

    // Asked before the question about what the session itself could not save: here a rejection.
    QTemporaryDir third;
    Studio r(third);
    QVERIFY2(r.lose(says(kUnreadable), 2), qPrintable(r.run()->statusText()));
    SHOWS(r.session(), kUnreadable);
    QVERIFY(r.run()->persist().ok());
    OtherProgram other(r.song);
    QVERIFY(other.refuse("candidate.rejected"));
    const auto rows = r.run()->proposalRows();
    const auto at = std::find_if(rows.begin(), rows.end(), [](const auto& row) { return row.approvable; });
    QVERIFY(at != rows.end());
    QVERIFY(r.run()->rejectRow(static_cast<int>(at - rows.begin())));
    QCOMPARE(r.run()->unstoredRejections(), 1);
    Presser first(QStringLiteral("Go back"));
    QVERIFY(!r.w->close());
    QCOMPARE(first.asked, QStringList{kPaidQuestion});
    r.session().w->setSavePathRunner([&](const QString&) { return r.d.filePath("kept.txt"); });
    r.session().press("aiAnswerSave");
    QVERIFY(!r.w->close());
    QCOMPARE(first.asked.size(), 2);
    SAYS(first.asked.last(), QStringLiteral("1 rejection of a change of the composer session"));
}

void TestUnstoredPaidAnswer::closeAsksPlan() {
    QTemporaryDir d;
    {
        Studio s(d);
        QVERIFY(s.losePlan({says(goodPlan())}, orch::kLlmPlanResultEvent, {}, true));
        closeAsks(s, true, goodPlan());
        if (QTest::currentTestFailed()) return;
    }
    QTemporaryDir again;
    Studio s(again);  // saved: no question
    QVERIFY(s.losePlan({says(goodPlan())}, orch::kLlmPlanResultEvent, {}, true));
    SHOWS(s.plan(), goodPlan());
    s.plan().w->setSavePathRunner([&](const QString&) { return s.d.filePath("kept.txt"); });
    s.plan().press("aiAnswerSave");
    Presser back(QStringLiteral("Go back"));
    QVERIFY(s.w->close());
    QCOMPARE(back.asked, QStringList());
}

void TestUnstoredPaidAnswer::closeAsksBothOnce() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(goodPlan())}, orch::kLlmPlanResultEvent, {}, true));
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    SHOWS(s.plan(), goodPlan());
    SHOWS(s.session(), kReadable);
    Presser discard(QStringLiteral("Discard the answer"));
    QVERIFY(s.w->close());
    QCOMPARE(discard.asked.size(), 2);  // one for each answer
}

namespace {
// The window learns of the run's end; the closing that waited for it asks, and Go back keeps the window and the text.
void waitedClosingAsks(Studio& s) {
    Presser back(QStringLiteral("Go back"));
    QVERIFY2(QTest::qWaitFor([&] { return !back.asked.empty(); }, 20000), "closed, or still waiting, without a question");
    QCoreApplication::processEvents();
    QCOMPARE(back.asked, QStringList{kPaidQuestion});
    QVERIFY(s.w->isVisible());
    SHOWS(s.session(), kReadable);
}
}  // namespace

// The run's thread has ended, but the window hasn't judged the answer yet: closing waits for that moment.
void TestUnstoredPaidAnswer::closeBeforeTheEndIsToldAsks() {
    QTemporaryDir d;
    Studio s(d);
    s.endUntold = true;
    QVERIFY(s.lose(says(kReadable)));
    QVERIFY(s.run()->endNotToldYet() && !s.session().shown());
    QVERIFY2(!s.w->close(), "closed without asking");
    waitedClosingAsks(s);
}

// Closed while the last request runs, "Stop the request and close"; its answer arrives and the song can't record it.
void TestUnstoredPaidAnswer::closeDuringTheRunAsks() {
    QTemporaryDir d;
    Studio s(d);
    s.endUntold = true;
    QVERIFY(s.lose(says(kReadable), 1, kAnswered, [&] {
        Presser stop(QStringLiteral("Stop the request and close"));
        QVERIFY(!s.w->close());
        QCOMPARE(stop.asked.size(), 1);
    }));
    QVERIFY(s.run()->endNotToldYet());  // the closing's own wake-up is waiting already
    waitedClosingAsks(s);
}

void TestUnstoredPaidAnswer::endOfWindowsSessionAsksNothing() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    QVERIFY(s.session().shown());
    alignas(16) static char notUsed[256];
    emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
    Presser back(QStringLiteral("Go back"));
    s.w->close();
    QCOMPARE(back.asked, QStringList());
    QVERIFY(!s.w->isVisible());
}

void TestUnstoredPaidAnswer::freeModelQuestion() {
    QTemporaryDir d;
    Studio s(d);
    s.tools = true;  // a free model's requests are recorded with tools only
    s.roles = {kMaker};
    QVERIFY2(s.lose(says(kReadable), 1, kAnswered, {}, false), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    Presser back(QStringLiteral("Go back"));
    QVERIFY(!s.w->close());
    QCOMPARE(back.asked, QStringList{kFreeQuestion});
}

void TestUnstoredPaidAnswer::nextSessionAsks() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    const int before = s.records();
    s.count = std::make_shared<ai::SpendCount>();
    {
        Presser back(QStringLiteral("Go back"));
        QVERIFY(!s.start(std::make_shared<Mock>(std::vector{says(kReadable)})));
        QCOMPARE(back.asked, QStringList{kPaidQuestion});
    }
    QCOMPARE(s.mock->requests.load(), 0);
    QCOMPARE(s.booked(), 0);
    QCOMPARE(s.records(), before);
    QCOMPARE(s.run()->statusText(), kNotSent);
    SHOWS(s.session(), kReadable);
    Presser discard(QStringLiteral("Discard the answer"));
    QVERIFY2(s.start(std::make_shared<Mock>(std::vector{says(kReadable)}, 1)), qPrintable(s.run()->statusText()));
    QCOMPARE(discard.asked.size(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(s.mock->held.load(), 60000);
    QVERIFY(!s.session().shown());
    s.mock->released = true;
    s.ended();
    QVERIFY(s.booked() > 0);  // what is sent is booked
    discard.timer.stop();
    nextSessionOrder();
}

// A start that asks for consent: refused without a question while saving fails; else the answer is asked about before the consent.
void TestUnstoredPaidAnswer::nextSessionOrder() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    QStringList order;
    s.run()->setConsent(&s.allowed, [&order](const qt::ConsentRequest&) {
        order << QStringLiteral("consent");
        return qt::ConsentScope::Session;
    });
    s.mock = std::make_shared<Mock>(std::vector{says(kReadable)});
    s.run()->setProviderSupplier([m = s.mock]() -> ComposerSessionService::ProviderAccess { return {m, {}, {}}; });
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.roles = s.roles;
    const auto start = [&] { return s.run()->startFromPlanText(QString::fromUtf8(kSong), p); };
    {
        Presser back(QStringLiteral("Go back"));
        s.doc()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
        QVERIFY(!start());
        SAYS(s.run()->statusText(), QStringLiteral("saving the song is failing"));
        QCOMPARE(back.asked, QStringList());
        s.doc()->saveTracker()->clearFailure();
        QVERIFY(!start());
        QCOMPARE(back.asked, QStringList{kPaidQuestion});
        QCOMPARE(order, QStringList());
        QCOMPARE(s.mock->requests.load(), 0);
        SHOWS(s.session(), kReadable);
    }
    Presser discard(QStringLiteral("Discard the answer"));
    discard.look = [&order] { order << QStringLiteral("answer"); };
    QVERIFY2(start(), qPrintable(s.run()->statusText()));
    s.ended();
    QCOMPARE(order, (QStringList{QStringLiteral("answer"), QStringLiteral("consent")}));
    QVERIFY(s.mock->requests.load() > 0);
}

void TestUnstoredPaidAnswer::resumeAsks() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    SAYS(s.run()->statusText(), QStringLiteral("The AI run did not finish; choose Resume interrupted run to continue it. It asks before that answer is asked for again."));
    const int before = s.records();
    s.mock = std::make_shared<Mock>(std::vector{says(kReadable)}, 1);
    s.count = std::make_shared<ai::SpendCount>();
    {
        Presser back(QStringLiteral("Go back"));
        s.doc()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
        QVERIFY(!s.run()->resumeRun(s.provider(s.mock)));  // refused without a question while saving fails
        SAYS(s.run()->statusText(), QStringLiteral("Not resumed: saving the song is failing"));
        QCOMPARE(back.asked, QStringList());
        s.doc()->saveTracker()->clearFailure();
        QVERIFY(!s.run()->resumeRun(s.provider(s.mock)));
        QCOMPARE(back.asked, QStringList{kPaidQuestion});
    }
    QCOMPARE(s.mock->requests.load(), 0);
    QCOMPARE(s.booked(), 0);
    QCOMPARE(s.records(), before);
    QCOMPARE(s.run()->statusText(), kNotSent);
    SHOWS(s.session(), kReadable);
    Presser discard(QStringLiteral("Discard the answer"));
    s.run()->setLoopDecisionPrompter({});
    QVERIFY(!s.run()->resumeRun(s.provider(s.mock)));
    SAYS(s.run()->statusText(), QStringLiteral("Not resumed: the song holds no answer to 1 turn that was sent; decide it first."));
    SHOWS(s.session(), kReadable);  // nothing began
    s.run()->setLoopDecisionPrompter([](const auto&) { return ComposerSessionService::LoopChoice::Retry; });
    QVERIFY2(s.run()->resumeRun(s.provider(s.mock)), qPrintable(s.run()->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(s.mock->held.load(), 60000);
    QVERIFY(!s.session().shown());
    s.mock->released = true;
    s.ended();
    QVERIFY(s.booked() > 0);
}

void TestUnstoredPaidAnswer::nextPlanAsks() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(goodPlan())}, orch::kLlmPlanResultEvent, {}, true));
    SHOWS(s.plan(), goodPlan());
    const int before = s.records();
    s.planMock = std::make_shared<Mock>(std::vector{says(goodPlan())}, 1);
    s.count = std::make_shared<ai::SpendCount>();
    s.flow()->setBriefSource([] {  // the person has changed the brief since
        composer::SongBrief b;
        b.prompt = "A cold morning song.";
        return b;
    });
    const auto savedBrief = [&s] {
        const auto b = composer::loadBriefDraft(*s.doc()->workspaceService(), "main");
        return b.ok() && b.value() ? b.value()->prompt : std::string("no brief");
    };
    {
        Presser back(QStringLiteral("Go back"));
        QVERIFY(!s.flow()->askForPlan());
        QCOMPARE(back.asked, QStringList{kPaidQuestion});
        auto* newPlan = s.w->findChild<QPushButton*>(QStringLiteral("aiSongNewPlan"));
        QVERIFY(newPlan && newPlan->isEnabled());
        newPlan->click();  // "Ask for a new plan" goes the same way
        QCOMPARE(back.asked, (QStringList{kPaidQuestion, kPaidQuestion}));
    }
    QCOMPARE(savedBrief(), std::string("A warm evening song."));  // asked before the brief is saved
    QCOMPARE(s.planMock->requests.load(), 0);
    QCOMPARE(s.booked(), 0);
    QCOMPARE(s.records(), before);
    QCOMPARE(s.flow()->statusText(), kPlanNotSent);
    SHOWS(s.plan(), goodPlan());
    Presser discard(QStringLiteral("Discard the answer"));
    QVERIFY2(s.flow()->askForPlan(), qPrintable(s.flow()->statusText()));
    QCOMPARE(savedBrief(), std::string("A cold morning song."));
    QTRY_VERIFY_WITH_TIMEOUT(s.planMock->held.load(), 60000);
    QVERIFY(!s.plan().shown());
    s.planMock->released = true;
    s.flow()->waitForIdle();
    QVERIFY(s.booked() > 0);
}

// The repair of a plan stops at the rate limit after some words: they stand in the box (MG-5293), and the step can be asked again.
void TestUnstoredPaidAnswer::retryAsks() {
    QTemporaryDir d;
    Studio s(d);
    s.brief();
    auto limited = fails("http.429", 429, ai::FailureKind::RateLimited);
    limited.refusedText = kQuestion;
    s.planMock = std::make_shared<Mock>(std::vector{says(kBadPlan), limited});
    QVERIFY(s.flow()->askForPlan());
    s.flow()->waitForIdle();
    QTRY_VERIFY_WITH_TIMEOUT(!s.flow()->isBusy(), 60000);
    QCoreApplication::processEvents();
    QVERIFY(s.flow()->retryAvailable());
    SHOWS(s.plan(), kQuestion);
    const int before = s.records();
    s.planMock = std::make_shared<Mock>(std::vector{says(goodPlan())}, 1);
    s.count = std::make_shared<ai::SpendCount>();
    {
        Presser back(QStringLiteral("Go back"));
        QVERIFY(!s.flow()->retryPlanStep());
        QCOMPARE(back.asked, QStringList{kPaidQuestion});
    }
    QCOMPARE(s.planMock->requests.load(), 0);
    QCOMPARE(s.booked(), 0);
    QCOMPARE(s.records(), before);
    SHOWS(s.plan(), kQuestion);
    Presser discard(QStringLiteral("Discard the answer"));
    s.count.reset();
    s.planMock->pauseMs = 600000;  // the provider asks for a pause, so the request waits and the answer is still there
    QVERIFY2(s.flow()->retryPlanStep(), qPrintable(s.flow()->statusText()));
    SHOWS(s.plan(), kQuestion);
    QVERIFY(!s.flow()->retryPlanStep());
    SAYS(s.flow()->statusText(), QStringLiteral("The flow is busy"));
    QCOMPARE(discard.asked.size(), 1);  // a busy flow asks nothing
    QCOMPARE(s.planMock->requests.load(), 0);
    s.planMock->pauseMs = 0;
    QTRY_VERIFY_WITH_TIMEOUT(s.planMock->held.load(), 60000);
    QVERIFY(!s.plan().shown());
}

void TestUnstoredPaidAnswer::offlineStartLeavesTheBox() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    Presser back(QStringLiteral("Go back"));
    ComposerSessionService::StartParams p;
    p.roles = s.roles;
    QVERIFY2(s.run()->startFromPlanText(QString::fromUtf8(kSong), p), qPrintable(s.run()->statusText()));
    s.ended();
    QCOMPARE(back.asked, QStringList());
    SHOWS(s.session(), kReadable);
}

// The connection isn't allowed after all, so the session goes on offline: the answer stays.
void TestUnstoredPaidAnswer::refusedConsentLeavesTheBox() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    s.run()->setProviderSupplier([] {
        ComposerSessionService::ProviderAccess a;
        a.unavailable = QStringLiteral("no key");
        return a;
    });
    Presser discard(QStringLiteral("Discard the answer"));
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.roles = s.roles;
    QVERIFY2(s.run()->startFromPlanText(QString::fromUtf8(kSong), p), qPrintable(s.run()->statusText()));
    s.ended();
    QCOMPARE(s.run()->providerModeText(), QStringLiteral("offline"));
    SHOWS(s.session(), kReadable);
}

void TestUnstoredPaidAnswer::approvedPlanGoBack() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    s.brief();
    s.planMock = std::make_shared<Mock>(std::vector{says(goodPlan())});
    QVERIFY(s.flow()->askForPlan());
    s.flow()->waitForIdle();
    QCoreApplication::processEvents();
    QCOMPARE(s.planMock->requests.load(), 1);
    Presser back(QStringLiteral("Go back"));
    bool front = false;
    back.look = [&] { front = s.session().w->isVisible(); };
    QVERIFY(!s.flow()->approvePlan());
    QCOMPARE(back.asked, QStringList{kPaidQuestion});
    QVERIFY2(front, "the Session tab isn't in front while the question is open");
    QCOMPARE(s.planMock->requests.load(), 1);
    SAYS(s.run()->statusText(), kNotSent);
    SAYS(s.flow()->statusText(), kNotSent);
    QVERIFY(s.flow()->canStartGeneration());  // approved, and no run
    SHOWS(s.session(), kReadable);
}

void TestUnstoredPaidAnswer::otherSongLeavesTheBox() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(goodPlan())}, orch::kLlmPlanResultEvent, {}, true));
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    Presser back(QStringLiteral("Go back"));
    const auto both = [&] { return s.plan().text() == goodPlan() && s.session().text() == kReadable; };
    QVERIFY(both());
    Composition other = s.doc()->comp();
    other.title = "Another song";
    QVERIFY(s.doc()->loadSong(other, "Open project").ok());
    QVERIFY(both());
    s.doc()->undo();
    QVERIFY(both());
    s.doc()->redo();
    QVERIFY(both());
    QVERIFY(s.doc()->workspaceService()->createBranch("other", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    QVERIFY(s.doc()->switchBranch("other"));
    QVERIFY(both());
    QCOMPARE(back.asked, QStringList());
}

void TestUnstoredPaidAnswer::textIsInNoFile() {
    QTemporaryDir d;
    {
        Studio s(d);
        QVERIFY(s.losePlan({says(kUnreadable)}, orch::kLlmPlanRequestEvent, {}, true));
        QVERIFY2(s.lose(says(kUnreadable)), qPrintable(s.run()->statusText()));
        SHOWS(s.plan(), kUnreadable);
        SHOWS(s.session(), kUnreadable);
        Presser discard(QStringLiteral("Discard the answer"));
        QVERIFY(s.w->close());
    }
    int files = 0;
    for (QDirIterator it(d.path(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext(); ++files) {
        QFile f(it.next());
        QVERIFY2(f.open(QIODevice::ReadOnly), qPrintable(f.fileName()));
        QVERIFY2(!f.readAll().contains("Marker-5292"), qPrintable(f.fileName()));
    }
    QVERIFY(files > 0);
}

MG_QTEST_MAIN(test_unstored_paid_answer, TestUnstoredPaidAnswer)
#include "test_unstored_paid_answer.moc"
