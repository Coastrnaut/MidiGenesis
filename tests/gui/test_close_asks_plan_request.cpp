// MG-4441, amendment 001: the studio is closed while Compose with AI's plan request runs. The person's way: the studio window
// offscreen; the model is a stand-in that says it is a real one, counts its requests and answers a stop (no network, no key, no spend).
#include "mg_test_main.h"
#include "paid_answer_studio.h"

#include <mutex>

#include "midigenesis/ai/budget.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace paid_answer;

namespace {

const QString kWorking = QStringLiteral("A paid request to the AI is still running. If you stop it, it may be charged all the same, and its answer may not "
                                        "arrive. You will be asked about every answer that has arrived.");
const QString kStop = QStringLiteral("Stop the request and close");
const QString kKeep = QStringLiteral("Keep the window open");
const char* kStopped = "provider.cancelled_in_flight";

// Each request waits until it is stopped or `released`. Request `waitsAt` isn't sent: the provider asked for a wait.
class Line final : public ai::ModelProvider {
public:
    explicit Line(std::vector<std::string> answers, int waitsAt = 0, bool paid = true) : paid_(paid), waitsAt_(waitsAt), answers_(std::move(answers)) {}
    std::atomic<int> sent{0};
    std::atomic<bool> released{false}, stopped{false}, waiting{false}, arrivesOnStop{false};
    int releasedUpTo = 0;  // these requests are answered at once
    std::atomic<std::int64_t> pauseMs{0};  // the provider asked for a pause before the next request
    std::string name() const override { return "mock-line"; }
    bool isMock() const override { return !paid_; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(paid_); }
    void cancel() override { stopped = true; }
    void resetCancel() override { stopped = false; }
    std::int64_t waitBeforeSendMs() const override { return waiting ? 60000 : 0; }
    std::int64_t pauseBeforeNextMs() const override { return pauseMs; }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        const int n = ++asked_;
        const bool waits = n == waitsAt_;
        waiting = waits;
        if (!waits) ++sent;
        for (int i = 0; i < 12000 && !stopped && !released && (waits || n > releasedUpTo); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        waiting = false;
        ai::StructuredResponse r;
        if (waits) r = fails("budget.cancelled", 0, ai::FailureKind::Cancelled);
        else if (stopped && !arrivesOnStop) r = fails(kStopped, 0, ai::FailureKind::Cancelled);
        else r = says(answers_[std::min(answers_.size(), static_cast<std::size_t>(n)) - 1]);
        r.ok = r.failure.kind == ai::FailureKind::None;
        r.isMock = !paid_;
        r.providerName = name();
        if (r.ok) r.usage = {10, 5, 0, 0, true};
        return r;
    }

private:
    bool paid_;
    int waitsAt_, asked_ = 0;
    std::vector<std::string> answers_;
};

void connectTo(Studio& s, std::shared_ptr<ai::ModelProvider> line) {
    s.flow()->setProviderSource([line] { return AiSongFlow::Connection{line, {}, {}}; });
}
// The person has asked for a plan, and request number `requests` is out (or held back).
void ask(Studio& s, const std::shared_ptr<Line>& line, int requests = 1) {
    s.brief();
    QVERIFY2(s.flow()->askForPlan(), qPrintable(s.flow()->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(line->sent + (line->waiting ? 1 : 0) >= requests, 60000);
}
std::vector<orch::PlanAttemptView> attempts(Studio& s) {
    orch::SongSessionPlanner planner(*s.doc()->workspaceService());
    const auto h = planner.history();
    return h.ok() ? h.value() : std::vector<orch::PlanAttemptView>{};
}
// Ends what still waits, so that no case leaves a thread behind.
struct Released {
    std::shared_ptr<Line> line;
    ~Released() { line->released = true; }
};

}  // namespace

class TestCloseAsksPlanRequest : public QObject {
    Q_OBJECT
private slots:
    void closingDuringThePlanRequest_data();
    void closingDuringThePlanRequest();
    void keptOpenThePlanComes();
    void waitingPlanRequestNotAsked();
    void pauseEndsWhileClosingAsks_data();
    void pauseEndsWhileClosingAsks();
    void waitingRepairKeepsFirstPlan();
    void stoppedPlanStaysBooked();
    void stoppedPlanNotStored();
    void otherSongKeepsThePlanRequest();
    void standInIsNotWaitedFor();
};

void TestCloseAsksPlanRequest::closingDuringThePlanRequest_data() {
    QTest::addColumn<QString>("arrives");
    QTest::newRow("nothing arrives") << QString();
    QTest::newRow("the plan arrives during the stop") << "plan";
    QTest::newRow("a plan with errors arrives during the stop") << "errors";
}
void TestCloseAsksPlanRequest::closingDuringThePlanRequest() {
    QFETCH(QString, arrives);
    QTemporaryDir d;
    const auto line = std::make_shared<Line>(std::vector{arrives == QLatin1String("errors") ? kBadPlan : goodPlan()});
    line->arrivesOnStop = !arrives.isEmpty();
    {
        Studio s(d);
        const Released end{line};
        connectTo(s, line);
        ask(s, line);
        if (QTest::currentTestFailed()) return;
        {
            Presser keep(kKeep);
            QVERIFY2(!s.w->close(), "the studio closed although Compose with AI waits for its plan");
            QCOMPARE(keep.asked, QStringList{kWorking});
            QVERIFY(s.w->isVisible() && s.flow()->isBusy() && !line->stopped);
        }
        Presser stop(kStop);
        QVERIFY(!s.w->close());  // it closes when the request has ended
        QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 60000);
        QCOMPARE(stop.asked, QStringList{kWorking});
        QCOMPARE(line->sent.load(), 1);  // also no question about the plan's errors to the AI
    }
    Studio s(d);
    (void)s.w->composeWithAi();
    QCoreApplication::processEvents();
    const auto all = attempts(s);
    QCOMPARE(all.size(), std::size_t{1});
    QCOMPARE(s.flow()->proposal().has_value(), arrives == QLatin1String("plan"));
    if (arrives == QLatin1String("errors")) {
        QCOMPARE(all.front().status, orch::LlmPlanStatus::ProviderFailed);
        QCOMPARE(all.front().requests, 2);  // the second one recorded and ended as not sent
        const Shown v = showRefused(s);
        QVERIFY(v.button);
        QCOMPARE(v.text.toStdString(), kBadPlan);
    }
    QCOMPARE(line->sent.load(), 1);
}

void TestCloseAsksPlanRequest::keptOpenThePlanComes() {
    QTemporaryDir d;
    Studio s(d);
    const auto line = std::make_shared<Line>(std::vector{goodPlan()});
    const Released end{line};
    connectTo(s, line);
    ask(s, line);
    Presser keep(kKeep);
    QVERIFY(!s.w->close());
    line->released = true;
    QTRY_VERIFY_WITH_TIMEOUT(s.flow()->proposal().has_value(), 60000);
    QCOMPARE(line->sent.load(), 1);
    QVERIFY(s.w->close());
    QCOMPARE(keep.asked, QStringList{kWorking});
}

void TestCloseAsksPlanRequest::waitingPlanRequestNotAsked() {
    QTemporaryDir d;
    const auto line = std::make_shared<Line>(std::vector{goodPlan()}, 1);
    {
        Studio s(d);
        const Released end{line};
        connectTo(s, line);
        ask(s, line);
        if (QTest::currentTestFailed()) return;
        Presser keep(kKeep);
        (void)s.w->close();
        QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 60000);
        QCOMPARE(keep.asked, QStringList());
    }
    QCOMPARE(line->sent.load(), 0);
    Studio s(d);  // its end was stored before the window closed
    const auto all = attempts(s);
    QCOMPARE(all.size(), std::size_t{1});
    QCOMPARE(all.front().status, orch::LlmPlanStatus::ProviderFailed);
    QCOMPARE(all.front().failureCode, std::string("budget.cancelled"));
}

// The question for a plan waits for the provider's pause and isn't recorded yet. The pause ends while closing asks something else: the
// request must not leave then.
void TestCloseAsksPlanRequest::pauseEndsWhileClosingAsks_data() {
    QTest::addColumn<bool>("answer");
    QTest::newRow("about an answer in the Session tab") << true;
    QTest::newRow("about unsaved changes") << false;
}
void TestCloseAsksPlanRequest::pauseEndsWhileClosingAsks() {
    QFETCH(bool, answer);
    QTemporaryDir d;
    Studio s(d);
    if (answer) QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    const auto line = std::make_shared<Line>(std::vector{goodPlan()});
    const Released end{line};
    line->pauseMs = 60000;
    connectTo(s, line);
    s.brief();
    QVERIFY2(s.flow()->askForPlan(), qPrintable(s.flow()->statusText()));
    QVERIFY(s.flow()->isBusy());
    int asked = 0;
    const auto pauseEnds = [&] {
        ++asked;
        line->pauseMs = 0;
        QTest::qWait(500);  // the studio looks at the pause ten times a second
    };
    auto* store = dynamic_cast<ws::SqliteWorkspaceStore*>(&s.doc()->workspaceService()->store());
    QVERIFY(store);
    Presser back(QStringLiteral("Go back"));
    if (answer) {
        back.look = pauseEnds;
    } else {
        QVERIFY(s.doc()->apply("title", [](Composition& c) {
            c.title = "Changed";
            return okStatus();
        }));
        store->setStatementHookForTest([](const ws::StatementInfo& i) -> std::optional<Error> {
            if (i.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "database or disk is full"};
            return std::nullopt;
        });
        s.w->setCloseDecider([&] {
            store->setStatementHookForTest({});
            pauseEnds();
            return 2;  // stay
        });
    }
    QVERIFY(!s.w->close());
    QCOMPARE(asked, 1);
    QVERIFY(s.w->isVisible());
    QCOMPARE(line->sent.load(), 0);
    QCOMPARE(attempts(s).size(), std::size_t{0});
}

void TestCloseAsksPlanRequest::waitingRepairKeepsFirstPlan() {
    QTemporaryDir d;
    const auto line = std::make_shared<Line>(std::vector{kBadPlan, goodPlan()}, 2);
    line->releasedUpTo = 1;
    {
        Studio s(d);
        const Released end{line};
        connectTo(s, line);
        ask(s, line, 2);
        if (QTest::currentTestFailed()) return;
        Presser keep(kKeep);
        (void)s.w->close();
        QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 60000);
        QCOMPARE(keep.asked, QStringList());
    }
    QCOMPARE(line->sent.load(), 1);
    Studio s(d);
    (void)s.w->composeWithAi();
    QCoreApplication::processEvents();
    const Shown v = showRefused(s);
    QVERIFY(v.button);
    QCOMPARE(v.text.toStdString(), kBadPlan);
    QCOMPARE(line->sent.load(), 1);
}

void TestCloseAsksPlanRequest::stoppedPlanStaysBooked() {
    QTemporaryDir d;
    const auto line = std::make_shared<Line>(std::vector{goodPlan()});
    const auto counted = std::make_shared<ai::BudgetedProvider>(*line, ai::BudgetLimits{}, ai::PriceTable{});
    {
        Studio s(d);
        const Released end{line};
        connectTo(s, counted);
        ask(s, line);
        if (QTest::currentTestFailed()) return;
        Presser stop(kStop);
        QVERIFY(!s.w->close());
        QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 60000);
        QCOMPARE(stop.asked, QStringList{kWorking});
    }
    const ai::BudgetTotals used = counted->ledger().totals();
    QCOMPARE(used.requestsSent, 1);
    QVERIFY2(used.outputTokens > 0, "nothing stays booked for the stopped request");
    Studio s(d);
    const auto all = attempts(s);
    QCOMPARE(all.size(), std::size_t{1});
    QCOMPARE(all.front().status, orch::LlmPlanStatus::ProviderFailed);
    QCOMPARE(all.front().failureCode, std::string(kStopped));
    QCOMPARE(all.front().requests, 1);
    QCOMPARE(line->sent.load(), 1);
}

// The answer arrives during the stop and the song can't take it: this closing ends with the answer in view, without a second question.
void TestCloseAsksPlanRequest::stoppedPlanNotStored() {
    QTemporaryDir d;
    Studio s(d);
    const auto line = std::make_shared<Line>(std::vector{goodPlan()});
    line->arrivesOnStop = true;
    const Released end{line};
    connectTo(s, line);
    ask(s, line);
    OtherProgram other(s.song);
    QVERIFY(other.refuse(orch::kLlmPlanResultEvent));
    {
        Presser stop(kStop);
        QVERIFY(!s.w->close());
        QTRY_VERIFY_WITH_TIMEOUT(s.plan().shown(), 60000);
        QTRY_COMPARE_WITH_TIMEOUT(s.w->statusBar()->currentMessage(), QStringLiteral("Not closed: an answer of the AI is only in this window."), 20000);
        QTest::qWait(100);
        QCOMPARE(stop.asked, QStringList{kWorking});
    }
    QVERIFY(s.w->isVisible());
    SHOWS(s.plan(), goodPlan());
    QVERIFY(other.allow());
    Presser discard(QStringLiteral("Discard the answer"));  // the next closing asks about it
    QVERIFY(s.w->close());
    QCOMPARE(discard.asked, QStringList{kPaidQuestion});
}

void TestCloseAsksPlanRequest::otherSongKeepsThePlanRequest() {
    QTemporaryDir d;
    Studio s(d);
    const auto line = std::make_shared<Line>(std::vector{goodPlan()});
    const Released end{line};
    connectTo(s, line);
    ask(s, line);
    Presser keep(kKeep);
    Composition other = mgtest::modeSong();
    other.title = "Another song";
    QVERIFY(s.doc()->loadSong(other, "Open project").ok());
    QVERIFY(s.doc()->workspaceService()->createBranch("other", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    QVERIFY(s.doc()->switchBranch("other"));
    QCOMPARE(keep.asked, QStringList());
    QVERIFY(!line->stopped);
    line->released = true;
    s.flow()->waitForIdle();
    QTRY_VERIFY_WITH_TIMEOUT(!s.flow()->isBusy(), 60000);
    const auto all = attempts(s);
    QCOMPARE(all.size(), std::size_t{1});
    QCOMPARE(all.front().status, orch::LlmPlanStatus::Proposed);
    QCOMPARE(line->sent.load(), 1);
}

// Nothing was paid, so closing neither asks nor waits (the owner's ruling 507).
void TestCloseAsksPlanRequest::standInIsNotWaitedFor() {
    QTemporaryDir d;
    Studio s(d);
    const auto line = std::make_shared<Line>(std::vector{goodPlan()}, 0, false);
    const Released end{line};
    connectTo(s, line);
    ask(s, line);
    Presser keep(kKeep);
    QVERIFY(s.w->close());
    QCOMPARE(keep.asked, QStringList());
}

MG_QTEST_MAIN(test_close_asks_plan_request, TestCloseAsksPlanRequest)
#include "test_close_asks_plan_request.moc"
