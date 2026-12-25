// MG-4735: the Composer session, resumed runs included, follows the same limits as the AI song flow, and both draw on one
// count per window and way. The person's way through the studio window offscreen (tests/support/studio_accounts.h): the flow's
// own connection, the Composer session's buttons and its log. Invented keys and a MOCK adapter behind the window's real
// provider chain; nothing reaches a provider. Protocol evidence only, never a real model run.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QPushButton>
#include <QTabWidget>
#include <QtConcurrent>
#include <QtTest>
#include <atomic>
#include <thread>

#include "../support/studio_accounts.h"
#include "ai_connection.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/service.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
constexpr int kLimit = 3;
// What the MOCK reports for one request here: more than the highest possible use of any request of these tests, so that a
// limit of N times this lets exactly N requests through.
constexpr std::int64_t kIn = 100000, kOut = 40000;
constexpr double kCost = kIn * 3.0 / 1e6 + kOut * 15.0 / 1e6;

enum class Limit { StudioRequests, PageRequests, PageTokens, StudioCost };
struct Kind {
    Limit limit;
    const char* code;
    const char* words;
};
constexpr Kind kKinds[] = {{Limit::StudioRequests, "budget.requests", "requests limit 3"},
                           {Limit::PageRequests, "budget.requests", "requests limit 3"},
                           {Limit::PageTokens, "budget.total_tokens", "tokens limit"},
                           {Limit::StudioCost, "budget.cost", "cost limit"}};

// The limits page of a connected model (MG-588): requests and tokens per session.
void setPage(StudioWindow& s, Way way, int requests, std::int64_t tokens) {
    const auto kind = way == Way::Claude ? ai::ProviderKind::Claude : ai::ProviderKind::LocalCompatible;
    ai::ModelMetadata m = ai::metadataFromLocalModel(kStudioModel, 200000);
    m.kind = kind;
    m.displayName = "Test Model";
    m.maxOutputTokens = 64000;
    m.toolUse = true;
    qt::ProviderParameterStore page(s.ini());
    QVERIFY(page.deriveAndApply(m).ok());
    ai::ParameterOverrides o;
    o.requestOutputTokens = 4000;
    o.maxRequestsPerSession = requests;
    o.sessionTokenBudget = tokens;
    const auto applied = page.applyOverrides(kind, o);
    QVERIFY2(applied.ok(), applied.ok() ? "" : applied.error().message.c_str());
    s.w->models()->reloadProviderSettings();
}
void setLimit(StudioWindow& s, Limit limit, int n, Way way = Way::Claude) {
    Start how;
    how.way = way;
    if (limit == Limit::StudioRequests) how.maxRequests = n;
    if (limit == Limit::StudioCost) how.maxCost = n * kCost + 1e-6;
    s.setLimits(how);
    setPage(s, way, limit == Limit::PageRequests ? n : 0, limit == Limit::PageTokens ? n * (kIn + kOut) : 0);
}
void bigAnswers(StudioWindow& s) {
    s.requests.shape = [](const ai::StructuredRequest&, ai::StructuredResponse& r) { r.usage = {kIn, kOut, 0, 0, true}; };
}
void open(StudioWindow& s, Way way = Way::Claude) {
    Start how;
    how.way = way;
    s.open(how);
    bigAnswers(s);
}

ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = kStudioModel;
    r.turns.push_back(ai::ChatTurn{"user", "a plan", {}, {}});
    r.maxTokens = 500;
    r.content = ai::SongContent::noSong();
    return r;
}
AiSongFlow::Connection flowConnection(StudioWindow& s) { return findStudioAiConnection(s.w.get())->songConnection(); }
// Requests over the connection that the AI song flow gets from the window.
void useInFlow(StudioWindow& s, int n) {
    const auto c = flowConnection(s);
    QVERIFY2(c.provider, qPrintable(c.unavailable));
    for (int i = 0; i < n; ++i) {
        const auto r = c.provider->send(request());
        QVERIFY2(r.ok, r.failure.message.c_str());
    }
}
QString sessionLog(StudioWindow& s) { return s.w->composerSession()->logView()->toPlainText(); }
ComposerSessionService* service(StudioWindow& s) { return s.w->composerSession()->findChild<ComposerSessionService*>(); }

// A session with one task in the song, so that the run's tool loops are recorded and can be resumed (as after "Approve plan").
struct Durable {
    std::optional<ws::SessionId> session;
    std::optional<ws::TaskId> task;
};
Durable makeDurable(StudioWindow& s) {
    ws::WorkspaceService* svc = s.w->document()->workspaceService();
    auto head = svc->snapshot("main");
    if (!head.ok()) return {};
    ws::IdGenerator& g = ws::processIdGenerator();
    auto tx = svc->store().write();
    if (!tx.ok()) return {};
    const ws::UtcTime t = ws::utcNow();
    ws::WorkspaceSessionRecord sr{g.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                  ws::SessionStatus::Active, t, t};
    ws::TaskRecord tr;
    tr.id = g.next<ws::IdKind::Task>().value();
    tr.session = sr.id;
    tr.role = "composer";
    tr.baseRevision = head->revision.id;
    tr.providerProfile = "pp_00112233aabbccdd";
    tr.createdAt = tr.updatedAt = t;
    if (!tx.value()->insertSession(sr).ok() || !tx.value()->insertTask(tr).ok() || !tx.value()->commit().ok()) return {};
    return {sr.id, tr.id};
}
void recordOn(StudioWindow& s, const Durable& d) {
    service(s)->setDurableLoopTaskResolver([task = d.task](ws::WorkspaceStore&, std::string_view) { return task; });
}

// The flow's run over its own connection: the MOCK asks for a tool each time; the person cancels while request `n` is on its way.
void interruptedFlowRun(StudioWindow& s, int n, Durable* made = nullptr) {
    const Durable d = makeDurable(s);
    QVERIFY(d.session && d.task);
    if (made) *made = d;
    recordOn(s, d);
    auto* svc = service(s);
    svc->setDurableLoopSession(d.session);
    s.requests.shape = [id = std::make_shared<std::atomic<int>>(0)](const ai::StructuredRequest& req, ai::StructuredResponse& r) {
        r.usage = {kIn, kOut, 0, 0, true};
        for (const auto& t : req.tools)
            if (t.name == "song_summary") {
                r.text.clear();
                r.toolCalls = {ai::ToolCall{"t" + std::to_string(++*id), "song_summary", Json::object()}};
                r.stopReason = ai::StopReason::ToolUse;
                r.stopReasonRaw = "tool_use";
                return;
            }
    };
    const int before = s.requests.count();
    s.requests.onSend = [&s, svc, last = before + n] {
        if (s.requests.count() == last) QMetaObject::invokeMethod(svc, [svc] { svc->cancel(); }, Qt::BlockingQueuedConnection);
    };
    const auto c = flowConnection(s);
    QVERIFY2(c.provider, qPrintable(c.unavailable));
    ComposerSessionService::StartParams p;
    p.useProvider = p.useTools = true;
    p.providerCalls = 32;
    p.roles = orch::aiSongSessionRoles();
    const QString plan = QStringLiteral(
        "MGL 1\nCOMPOSITION \"One count\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
        "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n");
    QVERIFY2(svc->startFromPlanText(plan, p, c.provider), qPrintable(svc->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!svc->isRunning(), 60000);
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
    s.requests.onSend = nullptr;
    QCOMPARE(s.requests.count(), before + n);
    QVERIFY2(svc->resumeInfo().available, qPrintable(svc->resumeInfo().reason));
}
// The person presses "Resume interrupted run" and the run ends.
void pressResume(StudioWindow& s) {
    auto* panel = s.w->composerSession();
    QVERIFY(panel->resumeButton()->isEnabled());
    panel->resumeButton()->click();
    QVERIFY2(panel->isRunning(), qPrintable(panel->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!panel->isRunning(), 60000);
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
void saysLimit(const QString& said, const Kind& k) {
    QVERIFY2(said.contains(k.code) && said.contains(k.words) && said.contains("nothing was sent"), qPrintable(said));
}

// N-1 requests in the flow, one of them on its way when the person interrupts; then Resume: one more request, then the limit.
void resumeSendsOne(const Kind& k) {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    setLimit(s, k.limit, kLimit);
    if (QTest::currentTestFailed()) return;
    interruptedFlowRun(s, kLimit - 1);
    if (QTest::currentTestFailed()) return;
    pressResume(s);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.requests.count() == kLimit, qPrintable(QString("%1 requests with a limit of %2").arg(s.requests.count()).arg(kLimit)));
    saysLimit(sessionLog(s), k);
    QCOMPARE(int(s.songRecord().size()), kLimit);
}

// The flow's own plan request, from the brief page.
QString askForPlan(StudioWindow& s) {
    auto* tabs = s.w->findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
    BriefPanel* brief = nullptr;
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("brief")) brief = qobject_cast<BriefPanel*>(tabs->widget(i));
    if (!brief) return "no brief page";
    composer::SongBrief b;
    b.prompt = "A bright pop song with a clear chorus.";
    b.tempo = 110;
    brief->setBrief(b);
    AiSongFlow* flow = s.w->studioShell()->aiSongFlow();
    (void)flow->askForPlan();
    flow->waitForIdle();
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
    return flow->statusText() + " " + flow->fallbackReason();
}
}  // namespace

class TestMg4735OneCount : public QObject {
    Q_OBJECT
private slots:
    void resumeRequestLimit() { resumeSendsOne(kKinds[0]); }
    void resumePageRequestLimit() { resumeSendsOne(kKinds[1]); }
    void resumePageTokenLimit() { resumeSendsOne(kKinds[2]); }
    void resumeCostLimit() { resumeSendsOne(kKinds[3]); }
    void resumeInNewWindow();
    void ordinaryRun();
    void runThenPlan();
    void smallerLimitHolds();
    void localModelOwnCount();
    void countGoesOn();
    void composeFollowsPage();
    void sameTimeRequests();
    void sameTimeCost();
    void noLimitBothSend();
};

// The program is closed and opened again: the new window starts a new count, and the resumed run follows the page's limit in it.
void TestMg4735OneCount::resumeInNewWindow() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    setLimit(s, Limit::PageRequests, 2);
    Durable d;
    interruptedFlowRun(s, 2, &d);
    if (QTest::currentTestFailed()) return;
    s.w.reset();
    const auto answers = s.requests.shape;
    open(s);
    s.requests.shape = answers;
    if (QTest::currentTestFailed()) return;
    setLimit(s, Limit::PageRequests, 2);
    recordOn(s, d);
    useInFlow(s, 1);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 3);  // opening the window sent nothing
    pressResume(s);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 4);
    QVERIFY2(sessionLog(s).contains("requests limit 2"), qPrintable(sessionLog(s)));
}

void TestMg4735OneCount::ordinaryRun() {
    for (const Kind& k : kKinds) {
        StudioWindow s;
        open(s);
        if (QTest::currentTestFailed()) return;
        setLimit(s, k.limit, kLimit);
        useInFlow(s, kLimit - 1);
        if (QTest::currentTestFailed()) return;
        s.runSession(6);
        if (QTest::currentTestFailed()) return;
        QVERIFY2(s.requests.count() == kLimit,
                 qPrintable(QString("%1: %2 requests with a limit of %3").arg(k.words).arg(s.requests.count()).arg(kLimit)));
        saysLimit(sessionLog(s), k);
        QCOMPARE(int(s.songRecord().size()), kLimit);
    }
}

// The other order: the session used all of it, and the flow's plan request is refused by name.
void TestMg4735OneCount::runThenPlan() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    setLimit(s, Limit::PageRequests, kLimit);
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), kLimit);
    const QString said = askForPlan(s);
    QCOMPARE(s.requests.count(), kLimit);
    QVERIFY2(said.contains("budget.requests"), qPrintable(said));
}

void TestMg4735OneCount::smallerLimitHolds() {
    for (const bool pageSmaller : {true, false}) {
        StudioWindow s;
        open(s);
        if (QTest::currentTestFailed()) return;
        Start how;
        how.maxRequests = pageSmaller ? 5 : 2;
        s.setLimits(how);
        setPage(s, Way::Claude, pageSmaller ? 2 : 5, 0);
        s.runSession(6);
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.requests.count(), 2);
    }
}

// A model on this computer: the same rule with a count of its own.
void TestMg4735OneCount::localModelOwnCount() {
    StudioWindow s;
    open(s, Way::Local);
    if (QTest::currentTestFailed()) return;
    setLimit(s, Limit::PageRequests, 2, Way::Local);
    useInFlow(s, 1);
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 2);
    s.w->models()->setProvider(qt::ProviderChoice::Claude);
    setPage(s, Way::Claude, 1, 0);
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 3);
}

// Another price, another limit and another song: the count goes on.
void TestMg4735OneCount::countGoesOn() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    setLimit(s, Limit::StudioRequests, 2);
    useInFlow(s, 1);
    if (QTest::currentTestFailed()) return;
    {
        QSettings ini(s.ini(), QSettings::IniFormat);
        auto p = qt::loadStudioProviderPrefs(ini);
        p.inputPerMTok = 1.0;
        p.budgetMaxRequests = 3;
        qt::saveStudioProviderPrefs(ini, p);
    }
    useInFlow(s, 1);  // over a connection built anew
    if (QTest::currentTestFailed()) return;
    const Status opened = s.w->document()->attachWorkspace(s.d.filePath("other.mgworkspace"), QStringLiteral("Other"));
    QVERIFY2(opened.ok(), opened.ok() ? "" : opened.error().message.c_str());
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 3);
    const auto r = flowConnection(s).provider->send(request());
    QVERIFY2(!r.ok && r.failure.code == "budget.requests", r.failure.code.c_str());
}

// Generate > Compose gets the page's limits too (its count is its own).
void TestMg4735OneCount::composeFollowsPage() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    setLimit(s, Limit::PageTokens, 1);
    s.compose();
    s.compose();
    QCOMPARE(s.requests.count(), 1);
}

// While the flow's request is on its way, the session's is refused; and no order of the two ever passes the limit.
void TestMg4735OneCount::sameTimeRequests() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    setLimit(s, Limit::StudioRequests, 1);
    const auto held = flowConnection(s);
    QVERIFY2(held.provider, qPrintable(held.unavailable));
    std::atomic<bool> release{false};
    s.requests.onSend = [&] { while (!release) std::this_thread::sleep_for(std::chrono::milliseconds(2)); };
    auto flow = QtConcurrent::run([&] { return held.provider->send(request()); });
    const auto end = qScopeGuard([&] {
        release = true;
        flow.waitForFinished();
    });
    QTRY_COMPARE_WITH_TIMEOUT(s.requests.count(), 1, 20000);
    std::thread later([&] {  // a second request would wait here for ever: it is let go, counted and shown
        for (int i = 0; i < 500 && s.requests.count() < 2 && !release; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(20));
        release = true;
    });
    s.runSession(2);
    release = true;
    later.join();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 1);
    QVERIFY2(sessionLog(s).contains("this counts a request that is still on its way") && sessionLog(s).contains("nothing was sent"),
             qPrintable(sessionLog(s)));
    flow.waitForFinished();
    QVERIFY(flow.result().ok);

    s.requests.onSend = [] { std::this_thread::sleep_for(std::chrono::milliseconds(3)); };
    for (int round = 0; round < 20; ++round) {
        const int limit = s.requests.count() + 3;
        setLimit(s, Limit::StudioRequests, limit);
        const auto c = flowConnection(s);
        QVERIFY2(c.provider, qPrintable(c.unavailable));
        auto sends = QtConcurrent::run([&] { for (int i = 0; i < 3; ++i) (void)c.provider->send(request()); });
        s.runSession(4);
        sends.waitForFinished();
        if (QTest::currentTestFailed()) return;
        QVERIFY2(s.requests.count() == limit, qPrintable(QString("round %1: %2 requests, limit %3").arg(round).arg(s.requests.count()).arg(limit)));
    }
}

// Room for one highest possible cost: the session is refused while the flow's request is on its way, and sends once that cost less.
void TestMg4735OneCount::sameTimeCost() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    s.requests.shape = nullptr;  // 0.006 for each request
    ai::StructuredRequest big = request();
    big.turns[0].text = std::string(150000, 'a');
    ai::PriceTable prices;
    ai::ModelPrice price;
    price.model = kStudioModel;
    price.inputPerMTok = 3.0;
    price.outputPerMTok = 15.0;
    price.currency = "USD";
    prices.set(price);
    const auto worst = ai::preflightEstimate(big, prices, kStudioModel);
    QVERIFY(worst.cost.known);
    Start how;
    how.maxCost = worst.cost.amount + 0.003;
    s.setLimits(how);
    const auto c = flowConnection(s);
    QVERIFY2(c.provider, qPrintable(c.unavailable));
    std::atomic<bool> release{false};
    s.requests.onSend = [&] { while (!release) std::this_thread::sleep_for(std::chrono::milliseconds(2)); };
    auto flow = QtConcurrent::run([&] { return c.provider->send(big); });
    const auto end = qScopeGuard([&] {
        release = true;
        flow.waitForFinished();
    });
    QTRY_VERIFY2_WITH_TIMEOUT(s.requests.count() == 1 || flow.isFinished(), "the flow's request is on its way", 20000);
    QVERIFY2(!flow.isFinished(), flow.isFinished() ? flow.result().failure.message.c_str() : "");
    std::thread later([&] {
        for (int i = 0; i < 500 && s.requests.count() < 2 && !release; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(20));
        release = true;
    });
    s.runSession(1);
    release = true;
    later.join();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 1);
    QVERIFY2(sessionLog(s).contains("budget.cost") && sessionLog(s).contains("this counts a request that is still on its way"), qPrintable(sessionLog(s)));
    flow.waitForFinished();
    s.runSession(1);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.requests.count() == 2, qPrintable(sessionLog(s)));
}

// Control: without a limit both send as before.
void TestMg4735OneCount::noLimitBothSend() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    useInFlow(s, 5);
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.requests.count() > 6, qPrintable(QString::number(s.requests.count())));
}

MG_QTEST_MAIN(test_mg4735_one_count, TestMg4735OneCount)
#include "test_mg4735_one_count.moc"
