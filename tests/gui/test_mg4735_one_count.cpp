// MG-4735: every paid page of a window, resumed composer runs included, follows the same limits, and all draw on one
// count per window and way. The person's way through the studio window offscreen (tests/support/studio_accounts.h): the flow's
// own connection, the Composer session's buttons and its log. Invented keys and a MOCK adapter behind the window's real
// provider chain; nothing reaches a provider. Protocol evidence only, never a real model run.
#include "mg_test_main.h"
#include <QDirIterator>
#include <QDockWidget>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QTabWidget>
#include <QtConcurrent>
#include <QtTest>
#include <algorithm>
#include <atomic>
#include <thread>

#include "../support/studio_accounts.h"
#include "ai_connection.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/shell/notifications.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "notification_area.h"
#include "provider_parameters_panel.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
constexpr int kLimit = 3;
// What the MOCK reports for one request here: more than the highest possible use of any request of these tests, so that a
// limit of N times this lets exactly N requests through.
constexpr std::int64_t kIn = 139000, kOut = 1000;  // a session may use 8192 output tokens, whatever the person's limits are
constexpr double kCost = kIn * 3.0 / 1e6 + kOut * 15.0 / 1e6;

enum class Limit { StudioRequests, PageRequests, PageTokens, StudioCost };
struct Kind {
    Limit limit;
    const char* code;
    const char* words;
    const char* page;
};
constexpr const char* kStudioPage = "The limit is set in the Provider studio (Cost and budget)";
constexpr const char* kSettingsPage = "The limit is set in AI settings (Provider parameters)";
constexpr Kind kKinds[] = {{Limit::StudioRequests, "budget.requests", "your request limit of 3 (used 3 since this window opened or since its newest new count, this request up to 1); nothing was sent", kStudioPage},
                           {Limit::PageRequests, "budget.requests", "your request limit of 3 (used 3 since this window opened or since its newest new count, this request up to 1); nothing was sent", kSettingsPage},
                           {Limit::PageTokens, "budget.total_tokens", "your token limit of 420,000 (used 420,000 since", kSettingsPage},
                           {Limit::StudioCost, "budget.cost", "your cost limit of 1.296 USD (used 1.296 since", kStudioPage}};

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
QString pressVerb(StudioWindow& s) {
    const auto r = findStudioAiConnection(s.w.get())->route(qt::ProviderEntryPoint::StudioVerbApi, QStringLiteral("a test"));
    if (!r.provider) return r.unavailable;
    const auto a = r.provider->send(request());
    return a.ok ? QStringLiteral("answered") : QString::fromStdString(a.failure.message);
}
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
ComposerSessionService* service(StudioWindow& s) { return s.w->composerSession()->service(); }

// A session with one task in the song, so that the run's tool loops are recorded and can be resumed (as after "Approve plan").
struct Durable {
    std::optional<ws::SessionId> session;
    std::optional<ws::TaskId> task;
};
Durable makeDurable(StudioWindow& s) {
    ws::WorkspaceService* svc = s.w->document()->workspaceService();
    if (!svc) return {};  // the caller's QVERIFY names it instead of a crash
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
    p.account = s.w->models()->accountInUse();  // MG-5429: as the AI song flow passes the account that its page named
    const QString plan = QStringLiteral(
        "MGL 1\nCOMPOSITION \"One count\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
        "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n");
    QVERIFY2(svc->startFromPlanText(plan, p, c.provider, c.model), qPrintable(svc->statusText()));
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
    QVERIFY2(said.contains(k.code) && said.contains(k.words) && said.contains(k.page) && said.contains("nothing was sent"), qPrintable(said));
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
    void pageChangeReachesKept();
    void pageLostAfterFlow();
    void countGoesOn();
    void composeFollowsPage();
    void sameTimeRequests();
    void sameTimeCost();
    void noLimitBothSend();
    void otherPagesRefused();
    void readOnlySongHoldsLocalWork();  // ruling 489
    void batchCounts();
    void lostLimitRefuses();
    void failureNotRepeated();
    void otherPagesSameTime_data();
    void otherPagesSameTime();
    void offlineRolesTold();
    void offlineRolesAfterRestart();
    void offlineRolesAfterCancel();
    void offlineRolesAfterKill();
    void modelsPanelLimitTold();
    void parametersPageUnreadable();
    void goingRunKeepsLimits();
    void batchExactRoom();
    void pagesSayWhatCounts();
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
    QVERIFY2(sessionLog(s).contains("your request limit of 2 (used 2 since this window opened"), qPrintable(sessionLog(s)));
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
    QVERIFY2(said.contains(kKinds[1].words) && said.contains(kSettingsPage), qPrintable(said));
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
        QVERIFY2(sessionLog(s).contains(pageSmaller ? kSettingsPage : kStudioPage), qPrintable(sessionLog(s)));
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
    s.sessionNoticesTheNewAi();
    if (QTest::currentTestFailed()) return;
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
    Composition other = s.w->document()->comp();
    other.title = "Other";
    const Status opened = s.w->document()->loadSong(other, QStringLiteral("Open project"));
    QVERIFY2(opened.ok(), opened.ok() ? "" : opened.error().message.c_str());
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 3);
    const auto r = flowConnection(s).provider->send(request());
    QVERIFY2(!r.ok && r.failure.code == "budget.requests", r.failure.code.c_str());
}

// A changed limit of the parameters page holds from the next request, also over a connection that the flow, a verb or a verb's
// preview made before the change: lowered, raised, and no longer readable.
void TestMg4735OneCount::pageChangeReachesKept() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    auto* c = findStudioAiConnection(s.w.get());
    const auto flow = [&] {
        const auto way = flowConnection(s);
        return way.provider ? way.provider->send(request()) : ai::StructuredResponse{};
    };
    Start how;
    how.maxCost = 1000;  // a verb's session needs one
    s.setLimits(how);
    for (const Limit limit : {Limit::PageRequests, Limit::PageTokens}) {
        const int used = s.requests.count();
        const auto pageTo = [&](int n) { setPage(s, Way::Claude, limit == Limit::PageRequests ? n : 0, limit == Limit::PageTokens ? n * (kIn + kOut) : 0); };
        pageTo(used + 5);
        QVERIFY(flow().ok);
        QCOMPARE(pressVerb(s), QStringLiteral("answered"));
        const QString why = c->buildVerbApiRoute();
        QVERIFY2(why.isEmpty(), qPrintable(why));
        const auto preview = c->verbApiRoute();
        QVERIFY(preview && !preview->retired());

        pageTo(used + 2);
        if (QTest::currentTestFailed()) return;
        QVERIFY(c->verbApiRoute() != preview && preview->retired());
        const auto no = flow();
        QVERIFY2(!no.ok && no.failure.message.find(kSettingsPage) != std::string::npos, no.failure.message.c_str());
        QVERIFY2(pressVerb(s).contains(kSettingsPage), qPrintable(pressVerb(s)));
        QCOMPARE(s.requests.count(), used + 2);

        pageTo(used + 4);
        QVERIFY(flow().ok);
        QCOMPARE(pressVerb(s), QStringLiteral("answered"));
        QVERIFY(!flow().ok);
        QCOMPARE(s.requests.count(), used + 4);
    }
}

// The same when the page can no longer be read after the flow made its connection.
void TestMg4735OneCount::pageLostAfterFlow() {
    StudioWindow s;
    Start how;
    how.paidAddress = true;  // the MOCK answers; no request goes out
    s.open(how);
    if (QTest::currentTestFailed()) return;
    setPage(s, Way::Claude, 5, 0);
    useInFlow(s, 1);
    if (QTest::currentTestFailed()) return;
    {
        QSettings ini(s.ini(), QSettings::IniFormat);
        ini.setValue("providers/parameters/claude/overrides", "{\"cut");
    }
    const auto way = flowConnection(s);
    QVERIFY2(way.provider, qPrintable(way.unavailable));
    const auto no = way.provider->send(request());
    QVERIFY2(!no.ok && no.failure.message.find("the limits in AI settings (Provider parameters) cannot be read") != std::string::npos, no.failure.message.c_str());
    QCOMPARE(s.requests.count(), 1);
}

// Generate > Compose gets the page's limits too.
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
    QVERIFY2(sessionLog(s).contains("with a request that is still on its way") && sessionLog(s).contains("nothing was sent"),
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
    big.turns[0].text.clear();
    while (big.turns[0].text.size() < 150000) big.turns[0].text += "a calm melody in A minor, ";  // words: one long word is refused as raw media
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
    QVERIFY2(sessionLog(s).contains("budget.cost") && sessionLog(s).contains("with a request that is still on its way"), qPrintable(sessionLog(s)));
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

namespace {
// The other pages that send. Each presses once and returns the text the person sees.
QString pressCompose(StudioWindow& s) {
    s.compose();
    QString said;
    if (auto* hub = s.w->findChild<NotificationHub*>())
        for (const auto& n : hub->center().notices()) said += QString::fromStdString(n.title + " " + n.happened + " " + n.safe + " " + n.notSaved + " " + n.details + " ");
    return said;
}
QString pressTest(StudioWindow& s) {
    s.w->models()->findChild<QPushButton*>("testLlmConnection")->click();
    return s.w->models()->findChild<QLabel*>("llmTestResult")->text();
}
QString pressCheck(StudioWindow& s) {
    auto* studio = s.w->providerStudio();
    studio->findChild<QPushButton*>("studioCheck")->click();
    return studio->findChild<QLabel*>("studioLastCheck")->text();
}
struct Page {
    const char* name;
    Way way;
    QString (*press)(StudioWindow&);
};
constexpr Page kPages[] = {{"AI verb", Way::Claude, pressVerb}, {"Generate > Compose", Way::Claude, pressCompose}, {"Generate > Compose, local model", Way::Local, pressCompose},
                           {"Test connection", Way::Local, pressTest}, {"status check", Way::Claude, pressCheck}, {"status check, local model", Way::Local, pressCheck}};

}  // namespace

// Ruling 489: a second window has the song open read-only. A plan and a composed song belong in that song, so the AI song flow and
// Compose ask a model on this computer for nothing there; Check status, two fixed sentences, goes. The first window still sends.
void TestMg4735OneCount::readOnlySongHoldsLocalWork() {
    StudioWindow s;
    open(s, Way::Local);
    if (QTest::currentTestFailed()) return;
    auto first = std::move(s.w);
    open(s, Way::Local);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.w->document()->workspaceReadOnly(), "precondition: the second window has the song open read-only");
    const QString flow = askForPlan(s);
    QCOMPARE(s.requests.count(), 0);
    QVERIFY2(flow.contains("open read-only in this window"), qPrintable(flow));
    const QString compose = pressCompose(s);
    QCOMPARE(s.requests.count(), 0);
    QVERIFY2(compose.contains("open read-only in this window"), qPrintable(compose));
    const QString checked = pressCheck(s);
    QVERIFY2(s.requests.count() == 1, qPrintable(checked));
    s.w = std::move(first);
    (void)askForPlan(s);
    QVERIFY(s.requests.count() > 1);
}

// The flow used all requests of the parameters page: every other page sends nothing and says why, in the same words. The other
// order: what a page used is gone for the flow.
void TestMg4735OneCount::otherPagesRefused() {
    for (const Page& p : kPages) {
        for (const bool flowFirst : {true, false}) {
            StudioWindow s;
            open(s, p.way);
            if (QTest::currentTestFailed()) return;
            setLimit(s, Limit::PageRequests, 1, p.way);
            if (flowFirst) useInFlow(s, 1);
            if (QTest::currentTestFailed()) return;
            const QString said = p.press(s);
            QVERIFY2(s.requests.count() == 1, qPrintable(QString("%1: %2 requests with a limit of 1; %3").arg(p.name).arg(s.requests.count()).arg(said)));
            if (flowFirst) {
                QVERIFY2(said.contains("your request limit of 1 (used 1 since this window opened") && said.contains("nothing was sent") && said.contains(kSettingsPage),
                         qPrintable(QString(p.name) + ": " + said));
            } else {
                const auto c = flowConnection(s);
                QVERIFY2(c.provider, qPrintable(c.unavailable));
                QVERIFY2(!c.provider->send(request()).ok && s.requests.count() == 1, p.name);
            }
        }
    }
}

// A batch: refused when the other pages used the limit; while it is open it counts for them.
void TestMg4735OneCount::batchCounts() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    auto* studio = s.w->providerStudio();
    s.server.body = R"({"id":"msgbatch_W1","type":"message_batch","processing_status":"in_progress","results_url":null})";
    setLimit(s, Limit::PageRequests, 2);
    const QString offer = studio->offerBatch();
    QVERIFY2(offer.contains("Accept and send"), qPrintable(offer));
    useInFlow(s, 2);  // after the offer was shown
    if (QTest::currentTestFailed()) return;
    const QString late = studio->sendBatch();
    QVERIFY2(s.server.connections == 0 && late.contains("your request limit of 2 (used 2 since this window opened") && late.contains("nothing was sent"), qPrintable(late));
    const QString again = studio->offerBatch();
    QVERIFY2(again.contains("your request limit of 2 (used 2 since this window opened") && again.contains(kSettingsPage), qPrintable(again));

    setLimit(s, Limit::PageRequests, 4);
    (void)studio->offerBatch();
    const QString sent = studio->sendBatch();
    QVERIFY2(s.server.connections == 1, qPrintable(sent));
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 3);  // 4 allowed, one of them is the open batch
    QVERIFY2(sessionLog(s).contains("your request limit of 4 (used 4 since this window opened"), qPrintable(sessionLog(s)));
}

// FR-007: a limit that is gone from the settings refuses; nothing takes over.
void TestMg4735OneCount::lostLimitRefuses() {
    StudioWindow s;
    Start how;
    how.paidAddress = true;  // the MOCK answers; no request goes out
    how.maxRequests = 5;
    s.open(how);
    if (QTest::currentTestFailed()) return;
    s.runSession();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 1);
    {
        QSettings ini(s.ini(), QSettings::IniFormat);
        QVERIFY(ini.contains("studio/budgetMaxRequests"));
        ini.remove("studio/budgetMaxRequests");
    }
    s.runSession(3);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 1);
    QVERIFY2(sessionLog(s).contains("budget.limits_unconfirmed") && sessionLog(s).contains("the request limit cannot be read"), qPrintable(sessionLog(s)));
}

// FR-007, FR-009: a failed request is not sent again and nobody else is asked; it counts and has its entry.
void TestMg4735OneCount::failureNotRepeated() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    setLimit(s, Limit::PageRequests, 1);
    s.requests.rateLimited = true;
    const auto c = flowConnection(s);
    QVERIFY2(c.provider, qPrintable(c.unavailable));
    QVERIFY(!c.provider->send(request()).ok);
    QCOMPARE(s.requests.count(), 1);
    s.requests.rateLimited = false;
    s.runSession(3);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 1);
    QCOMPARE(s.server.connections, 0);
    QCOMPARE(int(s.songRecord().size()), 1);
}

// A page's request is on its way with a limit of 2. The flow or the session sends meanwhile: 2 in all, then the refusal.
void TestMg4735OneCount::otherPagesSameTime_data() {
    QTest::addColumn<int>("page");
    QTest::addColumn<bool>("session");
    for (int i = 0; i < int(std::size(kPages)); ++i)
        for (const bool session : {false, true})
            QTest::newRow(qPrintable(QString("%1 with %2").arg(kPages[i].name, session ? "session" : "flow"))) << i << session;
}
void TestMg4735OneCount::otherPagesSameTime() {
    QFETCH(int, page);
    QFETCH(bool, session);
    const Page& p = kPages[page];
    StudioWindow s;
    open(s, p.way);
    if (QTest::currentTestFailed()) return;
    setLimit(s, Limit::PageRequests, 2, p.way);
    // The flow's connection is built first: the pages press on the window's thread, which then waits in the MOCK.
    const auto c = flowConnection(s);
    QVERIFY2(c.provider, qPrintable(c.unavailable));
    ComposerSessionService* svc = service(s);
    if (session) {  // everything but the send is ready before
        s.w->mglEditor()->setPlanText(QStringLiteral(
            "MGL 1\nCOMPOSITION \"Same time\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
            "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n"));
        s.w->composerSession()->providerCheck()->setChecked(true);
        s.w->composerSession()->callsBox()->setValue(6);
    }
    std::atomic<bool> first{true};
    std::atomic<int> meanwhile{-1};
    QStringList said;
    s.requests.onSend = [&] {
        if (!first.exchange(false)) return;
        // The page's request is on its way here.
        if (!session) {
            for (int i = 0; i < 2; ++i) {
                const auto r = c.provider->send(request());
                if (!r.ok) said << QString::fromStdString(r.failure.message);
            }
            meanwhile = s.requests.count();
            return;
        }
        const auto run = [&] { (void)s.w->composerSession()->startFromPlan(); };
        if (QThread::currentThread() == qApp->thread()) run();
        else QMetaObject::invokeMethod(svc, run, Qt::BlockingQueuedConnection);
        QElapsedTimer waited;
        for (waited.start(); waited.elapsed() < 60000 && svc->isRunning();) {
            if (QThread::currentThread() == qApp->thread()) QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents, 10);
            else std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        meanwhile = s.requests.count();
    };
    (void)p.press(s);
    QTRY_VERIFY_WITH_TIMEOUT(!svc->isRunning(), 60000);
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
    s.requests.onSend = nullptr;
    if (session) said << sessionLog(s);
    QVERIFY2(meanwhile == 2 && s.requests.count() == 2,
             qPrintable(QString("%1 while the page's request was on its way, %2 in all, limit 2").arg(meanwhile.load()).arg(s.requests.count())));
    QVERIFY2(said.join(' ').contains("your request limit of 2 (used 2 since this window opened or since its newest new count, this request up to 1, with a request that is still on its way); nothing was sent"),
             qPrintable(said.join(' ')));
}

namespace {
// The id behind a title as the panel shows it; "" for a word that is no title.
QString roleIdOf(const QString& title) {
    for (const auto& p : orch::builtinRoleProfiles())
        if (title == QString::fromStdString(p.title)) return QString::fromStdString(p.id);
    return {};
}
}  // namespace

// A limit stops the run: before the approval the person reads how many roles were done offline, which and why.
void TestMg4735OneCount::offlineRolesTold() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(!s.w->composerSession()->statusText().contains("were done offline"), qPrintable(s.w->composerSession()->statusText()));  // control
    setLimit(s, Limit::StudioRequests, s.requests.count() + 1);
    const int before = s.requests.count();
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    const QString status = s.w->composerSession()->statusText(), log = sessionLog(s);
    QCOMPARE(s.requests.count(), before + 1);
    QVERIFY2(status.contains("await your approval") || status.contains("approve or reject"), qPrintable(status));
    static const QRegularExpression told("(\\d+) role\\(s\\) were done offline \\(([^)]*)\\), because a request was not sent: ");
    const auto m = told.match(status);
    QVERIFY2(m.hasMatch(), qPrintable(status));
    const QStringList roles = m.captured(2).split(", ");
    QCOMPARE(int(roles.size()), m.captured(1).toInt());
    QVERIFY2(status.contains("your request limit of") && status.contains("nothing was sent") && status.contains(kStudioPage) && status.contains("not asked again"),
             qPrintable(status));
    // MG-1375: a role may be named with its reviews ("A with its reviews B and C"); then the log has the reason under each review.
    // The sentence has the titles of the panel, the log the ids.
    QStringList logged;
    for (const QString& role : roles) {
        const qsizetype behind = role.indexOf(" with its review");
        if (behind < 0) logged << role;
        else logged += role.mid(role.indexOf(' ', behind + int(qstrlen(" with its "))) + 1).split(" and ");
    }
    for (const QString& title : logged) {
        const QString role = roleIdOf(title);
        QVERIFY2(!role.isEmpty(), qPrintable(title + " is no role title: " + status));
        bool named = false;
        for (const QString& line : log.split('\n')) named |= line.contains("[" + role + "/") && line.contains("your request limit of");
        QVERIFY2(named, qPrintable(role + "\n" + log));
    }
}

namespace {
void stoppedRun(StudioWindow& s) {
    open(s);
    if (QTest::currentTestFailed()) return;
    setLimit(s, Limit::StudioRequests, 1);
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.w->composerSession()->statusText().contains("were done offline"), qPrintable(s.w->composerSession()->statusText()));
}
int markedRows(StudioWindow& s) {
    int n = 0;
    for (const auto& r : service(s)->proposalRows()) n += r.summary.contains("made offline: a limit stopped the request") ? 1 : 0;
    return n;
}
}  // namespace

// The program is closed before the approval: the reopened session still says it, and marks each such change.
void TestMg4735OneCount::offlineRolesAfterRestart() {
    StudioWindow s;
    stoppedRun(s);
    if (QTest::currentTestFailed()) return;
    const int marked = markedRows(s), all = int(service(s)->proposalRows().size());
    QVERIFY2(marked > 0, qPrintable(QString("%1 of %2 changes are marked").arg(marked).arg(all)));
    static const QRegularExpression roles("\\d+ role\\(s\\) were done offline \\([^)]*\\)");
    const QString before = roles.match(s.w->composerSession()->statusText()).captured();
    QVERIFY(!before.isEmpty());
    s.w.reset();
    open(s);
    if (QTest::currentTestFailed()) return;
    const QString said = s.w->composerSession()->statusText();
    QCOMPARE(roles.match(said).captured(), before);  // MG-1375: the same roles with the same reviews behind them
    QVERIFY2(said.contains("Restored the saved composer session") && said.contains("were done offline") && said.contains("your request limit of 1") &&
                 said.contains("nothing was sent") && said.contains("not asked again"),
             qPrintable(said));
    QCOMPARE(markedRows(s), marked);
    QCOMPARE(int(service(s)->proposalRows().size()), all);
    QCOMPARE(s.requests.count(), 1);
}
void TestMg4735OneCount::offlineRolesAfterCancel() {
    StudioWindow s;
    stoppedRun(s);
    if (QTest::currentTestFailed()) return;
    const int marked = markedRows(s);
    QVERIFY(!service(s)->isRunning());
    service(s)->cancel();
    const QString said = s.w->composerSession()->statusText();
    QVERIFY2(said.contains("Cancelled") && said.contains("were done offline") && said.contains("your request limit of 1"), qPrintable(said));
    QCOMPARE(markedRows(s), marked);
    QCOMPARE(s.requests.count(), 1);
}

// The program ends while the run is going: the song's files are taken as they are then, the state that a killed program leaves.
// The changes that were stored until then are marked, and approving one names no model as its maker.
void TestMg4735OneCount::offlineRolesAfterKill() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    setLimit(s, Limit::StudioRequests, 1);
    StudioWindow after;
    const QString from = s.d.filePath("song.mgworkspace"), to = after.d.filePath("song.mgworkspace");
    bool taken = false;
    std::vector<ws::SessionOfflineRole> atTheKill;
    QTimer watch;
    connect(&watch, &QTimer::timeout, &watch, [&] {
        if (taken || !service(s)->isRunning()) return;
        const auto draft = s.w->document()->draft(QString::fromUtf8(ws::kSessionDraftKey));
        if (!draft) return;
        const auto rec = ws::parseSessionRecord(draft->toStdString());
        if (!rec.ok() || rec.value().status != "running" ||
            std::none_of(rec.value().proposals.begin(), rec.value().proposals.end(), [](const auto& p) { return p.offlineByLimit; }))
            return;
        QDirIterator files(from, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            const QString file = files.next(), target = to + file.mid(from.size());
            QDir().mkpath(QFileInfo(target).path());
            QFile::copy(file, target);
        }
        atTheKill = rec.value().offlineRoles;
        taken = true;
    });
    watch.start(0);
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    watch.stop();
    QVERIFY2(taken, "no offline change was stored with its mark while the run was going");
    const int sent = s.requests.count();
    // MG-1375: the record of that moment already holds each role with the reviews that the finished run names behind it.
    int withReviews = 0;
    for (const auto& role : atTheKill) {
        std::vector<std::string> reviews;
        for (const auto& o : service(s)->coordinator()->roleOutcomes())
            if (o.step == role.role && !o.limitText.empty() && o.role != role.role && std::find(reviews.begin(), reviews.end(), o.role) == reviews.end()) reviews.push_back(o.role);
        QVERIFY2(role.reviews == reviews, role.role.c_str());
        withReviews += reviews.empty() ? 0 : 1;
    }
    QVERIFY2(withReviews > 0, "no role of the running record has a review behind it");
    s.w.reset();

    open(after);
    if (QTest::currentTestFailed()) return;
    const QString said = after.w->composerSession()->statusText();
    QVERIFY2(said.contains("were done offline") && said.contains("your request limit of 1") && said.contains("nothing was sent"), qPrintable(said));
    QVERIFY2(said.contains(" with its review"), qPrintable(said));  // MG-1375: said after the restart too
    QVERIFY(markedRows(after) > 0);
    QCOMPARE(after.requests.count() + sent, 1);
    QStringList announced;
    connect(service(after), &ComposerSessionService::aiChangeDecided, after.w.get(), [&](bool, const QString& text) { announced << text; });
    const auto rows = service(after)->proposalRows();
    int row = -1;
    for (int i = 0; i < int(rows.size()) && row < 0; ++i)
        if (rows[std::size_t(i)].approvable && rows[std::size_t(i)].summary.contains("made offline")) row = i;
    QVERIFY(row >= 0);
    QVERIFY2(service(after)->approveRow(row), qPrintable(after.w->composerSession()->statusText()));
    QVERIFY2(announced.size() == 1 && announced[0].contains("offline engines") && !announced[0].contains("Claude"), qPrintable(announced.join(" / ")));
}

// The Models panel's own request limit holds for each connection. A role that it stops is announced in the same way.
void TestMg4735OneCount::modelsPanelLimitTold() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    {
        QSettings ini(s.ini(), QSettings::IniFormat);
        auto p = qt::loadProviderSettings(ini);
        p.limits.maxRequestsPerSession = 1;
        qt::saveProviderSettings(ini, p);
    }
    s.w->models()->reloadProviderSettings();
    s.w->consentStore().grant(qt::consentRequestFor(s.stored()), qt::ConsentScope::Session);
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    const QString said = s.w->composerSession()->statusText();
    QCOMPARE(s.requests.count(), 1);
    QVERIFY2(said.contains("were done offline") && said.contains("your request limit of 1") && said.contains("The limit is set in AI settings (Models panel)"), qPrintable(said));
}

// The parameters page is stored and cannot be read: that is not "no limit".
void TestMg4735OneCount::parametersPageUnreadable() {
    for (const char* line : {"providers/parameters/claude/metadata", "providers/parameters/claude/overrides"}) {
        StudioWindow s;
        Start how;
        how.paidAddress = true;  // the MOCK answers; no request goes out
        s.open(how);
        if (QTest::currentTestFailed()) return;
        setPage(s, Way::Claude, 5, 0);
        if (QTest::currentTestFailed()) return;
        s.runSession();
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.requests.count(), 1);
        {
            QSettings ini(s.ini(), QSettings::IniFormat);
            QVERIFY2(ini.contains(line), line);
            ini.setValue(line, "{\"cut");
        }
        s.runSession();
        if (QTest::currentTestFailed()) return;
        QVERIFY2(s.requests.count() == 1, line);
        QVERIFY2(s.w->composerSession()->statusText().contains("the limits in AI settings (Provider parameters) cannot be read") &&
                     sessionLog(s).contains("nothing was sent"),
                 qPrintable(s.w->composerSession()->statusText()));
    }
}

// A run that is going keeps the limits it started with; the next one follows the changed limit.
void TestMg4735OneCount::goingRunKeepsLimits() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    setLimit(s, Limit::StudioRequests, 3);
    std::atomic<bool> first{true};
    s.requests.onSend = [&] {
        if (first.exchange(false)) QMetaObject::invokeMethod(s.w.get(), [&] { setLimit(s, Limit::StudioRequests, 1); }, Qt::BlockingQueuedConnection);
    };
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    s.requests.onSend = nullptr;
    QCOMPARE(s.requests.count(), 3);
    s.runSession(6);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 3);
}

// A batch with exactly enough room is sent, one with a unit too little is not, and an open batch is added once.
void TestMg4735OneCount::batchExactRoom() {
    for (const Limit kind : {Limit::PageRequests, Limit::StudioCost}) {
        StudioWindow s;
        open(s);
        if (QTest::currentTestFailed()) return;
        auto* studio = s.w->providerStudio();
        setLimit(s, kind, 100);
        s.requests.shape = nullptr;  // 0.006 for each request
        useInFlow(s, 1);
        if (QTest::currentTestFailed()) return;
        const auto accept = [&s](const char* id) {
            s.server.body = QByteArray(R"({"id":")") + id + R"(","type":"message_batch","processing_status":"in_progress","results_url":null})";
        };
        accept("msgbatch_W1");
        const QString offer = studio->offerBatch();
        const auto m = QRegularExpression("at most ([0-9.]+) USD").match(offer);
        QVERIFY2(m.hasMatch(), qPrintable(offer));
        const double worst = m.captured(1).toDouble();
        QVERIFY(worst > 0);
        const auto room = [&](int batches, bool enough) {  // the flow's request and this many batches fit, or almost
            // typed in the page itself, which keeps its own limits between two looks at the settings
            if (kind == Limit::StudioCost) QVERIFY(studio->setBudget(0, 0, 0.006 + batches * worst + (enough ? 2e-6 : -2e-6)));
            if (kind == Limit::PageRequests) setPage(s, Way::Claude, 1 + batches - (enough ? 0 : 1), 0);
        };
        for (int batch = 1; batch <= 2; ++batch) {
            accept(batch == 1 ? "msgbatch_W1" : "msgbatch_W2");
            room(batch, false);
            const QString refused = studio->offerBatch() + " " + studio->sendBatch();
            QVERIFY2(refused.contains("with a batch that is still open") == (batch == 2), qPrintable(refused));
            QVERIFY2(s.server.connections == batch - 1 && refused.contains(kind == Limit::StudioCost ? "your cost limit of" : "your request limit of"), qPrintable(refused));
            room(batch, true);
            const QString shown = studio->offerBatch();
            const QString sent = studio->sendBatch();
            QVERIFY2(s.server.connections == batch, qPrintable(QString("batch %1 with exactly enough room: %2 %3").arg(batch).arg(shown, sent)));
        }
        QCOMPARE(s.requests.count(), 1);
    }
}

// Both pages that hold a limit say what it counts, and the Provider studio shows what all pages used.
void TestMg4735OneCount::pagesSayWhatCounts() {
    StudioWindow s;
    open(s);
    if (QTest::currentTestFailed()) return;
    setPage(s, Way::Claude, 5, 0);
    useInFlow(s, 2);
    if (QTest::currentTestFailed()) return;
    const auto says = [](const QString& t) { return t.contains("since this window opened") && t.contains("Claude Code is not counted here"); };
    QVERIFY(says(s.w->providerStudio()->findChild<QLabel*>("studioLimitScope")->text()));
    ProviderParametersPanel page(std::make_shared<qt::ProviderParameterStore>(s.ini()), ai::ProviderKind::Claude);
    QVERIFY(says(page.findChild<QLabel*>("paramsLimitScope")->text()));
    s.w->providerStudio()->refresh();
    QVERIFY2(s.w->providerStudio()->costText().contains("on all pages: 2 requests sent, 280000 tokens"), qPrintable(s.w->providerStudio()->costText()));
    QVERIFY2(s.w->providerStudio()->costText().contains("Limits: 5 requests"), qPrintable(s.w->providerStudio()->costText()));  // the parameters page's
}

MG_QTEST_MAIN(test_mg4735_one_count, TestMg4735OneCount)
#include "test_mg4735_one_count.moc"
