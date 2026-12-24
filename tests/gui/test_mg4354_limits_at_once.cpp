// MG-4354: a limit that the person changes holds from the next request on, on every page, without a new connection, and what was
// used stays counted. The person's way: the studio window offscreen over a real song. A MOCK adapter behind the window's real
// provider chain notes each request and what its connection was built with, and reports 1000 input and 200 output tokens (0.006 USD
// at the test prices). Everything invented; no request can leave the computer. Protocol evidence only, never a real model run.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QComboBox>
#include <QDockWidget>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>

#include "accessible_alerts.h"
#include "ai_connection.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "cost_token_panel.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/provider_parameters.h"
#include "notification_area.h"
#include "provider_parameters_panel.h"
#include "studio_accounts.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;
using Entry = qt::ProviderEntryPoint;

namespace {
template <class W>
W* in(QWidget* page, const char* name) {
    auto* w = page ? page->findChild<W*>(QLatin1String(name)) : nullptr;
    if (!w) qFatal("no control %s", name);
    return w;
}
void click(QWidget* page, const char* button) { in<QAbstractButton>(page, button)->click(); }

// What another page or window stores.
void store(StudioWindow& s, const std::function<void(qt::ProviderSettings&)>& change) {
    QSettings file(s.ini(), QSettings::IniFormat);
    auto p = qt::loadProviderSettings(file);
    change(p);
    qt::saveProviderSettings(file, p);
    file.sync();
}
void storeStudio(StudioWindow& s, const std::function<void(qt::StudioProviderPrefs&)>& change) {
    QSettings file(s.ini(), QSettings::IniFormat);
    auto p = qt::loadStudioProviderPrefs(file);
    change(p);
    qt::saveStudioProviderPrefs(file, p);
    file.sync();
}

// Every request that reached the MOCK, and what each connection was built with.
struct Seen {
    struct Connection {
        int timeoutMs = 0;
        QString effort;
        int maxTokens = 0;
    };
    std::mutex m;
    std::vector<ai::StructuredRequest> requests;
    std::vector<Connection> connections;
    struct Adapter : MockRequests::Adapter {
        Seen& seen;
        Adapter(Seen& to, MockRequests& r, const qt::AdapterSpec& s) : MockRequests::Adapter(r, s), seen(to) {}
        ai::StructuredResponse send(const ai::StructuredRequest& r) override {
            {
                std::lock_guard<std::mutex> l(seen.m);
                seen.requests.push_back(r);
            }
            return MockRequests::Adapter::send(r);
        }
    };
};

struct Studio {
    Seen seen;  // before the window: its requests use it until they end
    StudioWindow s;
    StudioAiConnection* conn = nullptr;
    int questions = 0;

    void open(Way way = Way::Claude, bool priced = true) {
        Start how;
        how.way = way;
        how.priced = priced;
        s.open(how);
        if (QTest::currentTestFailed()) return;
        s.w->providerFactory().setAdapterBuilder([this](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            Seen::Connection c;
            if (spec.claude) c = {spec.claude->timeoutMs, spec.claude->effort, spec.claude->maxTokens};
            else if (spec.local) c = {spec.local->timeoutMs, {}, spec.local->maxTokens};
            {
                std::lock_guard<std::mutex> l(seen.m);
                seen.connections.push_back(c);
            }
            return std::make_unique<Seen::Adapter>(seen, s.requests, spec);
        });
        const auto yes = [this](const qt::ConsentRequest&) {
            ++questions;
            return qt::ConsentScope::Session;
        };
        s.w->setConsentPrompter(yes);
        conn = findStudioAiConnection(s.w.get());
        QVERIFY(conn);
    }
    // A model was connected: its parameters can be changed on the parameters page.
    void connectModel() {
        ai::ModelMetadata m;
        m.kind = ai::ProviderKind::Claude;
        m.modelId = kStudioModel;
        m.displayName = "Claude Test Model";
        m.contextTokens = 200000;
        m.maxOutputTokens = 64000;
        m.effortKnown = m.effortSupported = true;
        m.effortLevels = {"low", "medium", "high"};
        QVERIFY(qt::ProviderParameterStore(s.ini()).deriveAndApply(m).ok());
        s.w->models()->reloadProviderSettings();
    }
    // The parameters page: one value, then Apply. Returns what the page says.
    QString apply(const char* editor, int value) {
        ProviderParametersPanel page(std::make_shared<qt::ProviderParameterStore>(s.ini()), ai::ProviderKind::Claude);
        in<QSpinBox>(&page, editor)->setValue(value);
        click(&page, "paramsApply");
        return page.message();
    }
    ai::StructuredResponse send(const std::shared_ptr<ai::ModelProvider>& p, int maxTokens = 100) {
        ai::StructuredRequest r;
        r.content = ai::SongContent::noSong();
        r.model = kStudioModel;
        r.maxTokens = maxTokens;
        r.turns.push_back(ai::ChatTurn{"user", "a plan please", {}, {}});
        const auto answer = p->send(r);
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
        return answer;
    }
    // One request as the Create page (or an AI verb) makes it: with the connection the page asks for now.
    ai::StructuredResponse ask(Entry entry = Entry::StudioComposeClaude) {
        const auto r = conn->route(entry, "a test request");
        if (r.provider) return send(r.provider);
        ai::StructuredResponse none;
        none.failure = ai::makeFailure(ai::FailureKind::InvalidRequest, "no.connection", r.unavailable.toStdString());
        return none;
    }
    int sent() { return s.requests.count(); }
};
#define ANSWERED(r)                                                                              \
    do {                                                                                         \
        const auto answer_ = (r);                                                                \
        QVERIFY2(answer_.ok, (answer_.failure.code + ": " + answer_.failure.message).c_str()); \
    } while (false)
#define REFUSED(r, why)                                                                                                       \
    do {                                                                                                                      \
        const auto answer_ = (r);                                                                                             \
        QVERIFY2(!answer_.ok && answer_.failure.code == (why), (answer_.failure.code + ": " + answer_.failure.message).c_str()); \
    } while (false)

std::vector<std::string> planNotices(MainWindow& w) {
    std::vector<std::string> out;
    if (auto* hub = w.findChild<NotificationHub*>())
        for (const auto& n : hub->center().notices()) {
            const std::string t = n.title + " " + n.happened + " " + n.safe + " " + n.notSaved + " " + n.details;
            if (t.find("Compose: the AI plan failed") != std::string::npos) out.push_back(t);
        }
    return out;
}
CostTokenPanel* costs(Studio& t) { return in<CostTokenPanel>(t.s.w.get(), "costTokenPanel"); }
// The cells of one limit of the whole session: used, held, limit, left.
QStringList row(CostTokenPanel* p, const char* dimension) {
    for (int r = 0; r < p->capTable()->rowCount(); ++r)
        if (p->capTable()->item(r, 0)->text() == "Session" && p->capTable()->item(r, 1)->text() == QLatin1String(dimension))
            return {p->capTable()->item(r, 2)->text(), p->capTable()->item(r, 3)->text(), p->capTable()->item(r, 4)->text(), p->capTable()->item(r, 5)->text()};
    return {"no row", "", "", ""};
}
}  // namespace

class TestMg4354LimitsAtOnce : public QObject {
    Q_OBJECT
private slots:
    void loweredRequestLimitHoldsAtOnce();
    void loweredTokenLimitHoldsAtOnce();
    void limitLoweredWhileASongIsMade();
    void raisedLimitSendsAgain();
    void aiVerbFollowsTheLoweredLimit();
    void composeFollowsTheLoweredLimit();
    void composerSessionFollowsTheLoweredLimit();
    void raisedOutputLimitWaitsForTheNextSong();
    void loweredOutputLimitStopsTheSong();
    void changedLimitAsksNoConsent();
    void stricterOfTwoRequestLimitsHolds();
    void changedPriceKeepsTheCount();
    void changedCacheKeepsTheCount();
    void unknownCostSurvivesTheChange();
    void claudeCountSurvivesTheLocalModel();
    void tableShowsTheLimitAndWhatIsLeft();
    void unknownCostReadsAtMost();
    void openTableFollowsAChangedLimit();
    void recordHoldsNoLimit();
    void cacheOffHoldsForTheNextRequest();
    void timeoutAndEffortHoldForTheNextSong();
    void connectingNamesTheChangedLimits();
};

// Story 1.1, AC-1: a request, the limit 1 on the parameters page, Apply, a request.
void TestMg4354LimitsAtOnce::loweredRequestLimitHoldsAtOnce() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    t.connectModel();
    if (QTest::currentTestFailed()) return;
    ANSWERED(t.ask());
    QCOMPARE(t.apply("paramsEdit_max_requests_per_session", 1), QString("Applied. Limits hold from the next request on, everything else from the next song."));
    const auto refused = t.ask();
    REFUSED(refused, "budget.requests");
    QVERIFY2(refused.failure.message.find("limit 1 (used 1") != std::string::npos, refused.failure.message.c_str());
    QCOMPARE(t.sent(), 1);
}

// Story 1.3: the first request used 1200 tokens.
void TestMg4354LimitsAtOnce::loweredTokenLimitHoldsAtOnce() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    ANSWERED(t.ask());
    storeStudio(t.s, [](qt::StudioProviderPrefs& p) { p.budgetMaxTotalTokens = 1250; });
    REFUSED(t.ask(), "budget.total_tokens");
    QCOMPARE(t.sent(), 1);
}

// Story 1.2, FR-003: the change comes while a request of the song runs. That request ends as usual, no further one is sent. The first
// pass, without a change, shows that the same song sends more.
void TestMg4354LimitsAtOnce::limitLoweredWhileASongIsMade() {
    int unchanged = 0;
    for (const bool lowered : {false, true}) {
        Studio t;
        t.open();
        if (QTest::currentTestFailed()) return;
        for (const auto& e : mgl::modelExamples())
            if (e.id == "minimal_form") t.s.requests.answer = e.text;
        if (lowered)
            t.s.requests.onSend = [&t] {
                if (t.sent() == 2) storeStudio(t.s, [](qt::StudioProviderPrefs& p) { p.budgetMaxRequests = 2; });
            };
        auto* tabs = t.s.w->findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
        composer::SongBrief b;
        b.prompt = "A bright pop song with a clear chorus.";
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("brief")) qobject_cast<BriefPanel*>(tabs->widget(i))->setBrief(b);
        AiSongFlow* flow = t.s.w->studioShell()->aiSongFlow();
        QVERIFY2(flow->askForPlan(), qPrintable(flow->statusText()));
        flow->waitForIdle();
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
        QCOMPARE(t.sent(), 1);
        QVERIFY2(flow->approvePlan(), qPrintable(flow->statusText()));
        flow->waitForIdle();
        QTRY_VERIFY_WITH_TIMEOUT(!t.s.w->composerSession()->isRunning(), 120000);
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
        if (!lowered) {
            unchanged = t.sent();
            QVERIFY2(unchanged > 2, "the song of this test must need more than two requests");
            continue;
        }
        QCOMPARE(t.sent(), 2);
        int completed = 0;
        for (const auto& a : t.s.songRecord()) completed += a.state == ws::AttemptState::Completed ? 1 : 0;
        QCOMPARE(completed, 2);  // the request that ran was not cancelled
    }
}

// Story 1.4, FR-005: raised again, the kept connection sends: no layer of it holds the old limit.
void TestMg4354LimitsAtOnce::raisedLimitSendsAgain() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    t.connectModel();
    if (QTest::currentTestFailed()) return;
    (void)t.apply("paramsEdit_max_requests_per_session", 1);
    const auto kept = t.conn->route(Entry::StudioComposeClaude, "a test request");
    QVERIFY2(kept.provider, qPrintable(kept.unavailable));
    ANSWERED(t.send(kept.provider));
    REFUSED(t.send(kept.provider), "budget.requests");
    (void)t.apply("paramsEdit_max_requests_per_session", 3);
    ANSWERED(t.send(kept.provider));
    ANSWERED(t.send(kept.provider));
    REFUSED(t.send(kept.provider), "budget.requests");
    QCOMPARE(t.sent(), 3);
}

// Story 1.5: the connection that an AI verb already holds.
void TestMg4354LimitsAtOnce::aiVerbFollowsTheLoweredLimit() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    const auto kept = t.conn->route(Entry::StudioVerbApi, "an AI verb on the song");
    QVERIFY2(kept.provider, qPrintable(kept.unavailable));
    ANSWERED(t.send(kept.provider));
    storeStudio(t.s, [](qt::StudioProviderPrefs& p) { p.budgetMaxRequests = 1; });
    REFUSED(t.send(kept.provider), "budget.requests");
    QCOMPARE(t.sent(), 1);
    ANSWERED(t.ask());  // the Create page counts for itself
}

// FR-001 and FR-002 for Generate > Compose. The limit of the Models panel is named with its page.
void TestMg4354LimitsAtOnce::composeFollowsTheLoweredLimit() {
    for (const Way way : {Way::Claude, Way::Local}) {
        Studio t;
        t.open(way);
        if (QTest::currentTestFailed()) return;
        (void)t.s.compose();
        const int used = t.sent();
        QVERIFY(used > 0);
        const auto before = planNotices(*t.s.w).size();
        in<QSpinBox>(t.s.w->models(), "providerMaxRequests")->setValue(used);
        (void)t.s.compose();
        QCOMPARE(t.sent(), used);
        const auto notes = planNotices(*t.s.w);
        QCOMPARE(notes.size(), before + 1);
        const std::string numbers = "limit " + std::to_string(used) + ", used " + std::to_string(used);
        bool named = false;
        for (const auto& n : notes) named |= n.find(numbers) != std::string::npos && n.find("AI settings (Models panel") != std::string::npos;
        QVERIFY2(named, (notes.front() + " | " + notes.back()).c_str());
    }
}

// FR-001 for the composer's session.
void TestMg4354LimitsAtOnce::composerSessionFollowsTheLoweredLimit() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    t.s.runSession();
    if (QTest::currentTestFailed()) return;
    const int used = t.sent();
    QVERIFY(used > 0);
    storeStudio(t.s, [used](qt::StudioProviderPrefs& p) { p.budgetMaxRequests = used; });
    t.s.runSession();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(t.sent(), used);
}

// FR-003a: the song's later requests state the output limit it began with; the next song states the new one.
void TestMg4354LimitsAtOnce::raisedOutputLimitWaitsForTheNextSong() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    const auto plan = t.conn->songConnection();
    QVERIFY2(plan.provider, qPrintable(plan.unavailable));
    QCOMPARE(plan.maxTokens, 1000);
    store(t.s, [](qt::ProviderSettings& p) { p.limits.maxOutputTokens = 4000; });
    const auto roles = t.conn->songConnection(true);
    QVERIFY2(roles.provider, qPrintable(roles.unavailable));
    QCOMPARE(roles.maxTokens, 1000);
    QCOMPARE(roles.provider->capabilities().maxOutputTokens, 1000);
    const auto next = t.conn->songConnection();
    QVERIFY2(next.provider, qPrintable(next.unavailable));
    QCOMPARE(next.maxTokens, 4000);
    QCOMPARE(next.provider->capabilities().maxOutputTokens, 4000);
}

// Edge case: lowered below what the song planned: refused in its own words, not shortened.
void TestMg4354LimitsAtOnce::loweredOutputLimitStopsTheSong() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    const auto plan = t.conn->songConnection();
    QVERIFY2(plan.provider, qPrintable(plan.unavailable));
    ANSWERED(t.send(plan.provider, plan.maxTokens));
    store(t.s, [](qt::ProviderSettings& p) { p.limits.maxOutputTokens = 500; });
    const auto roles = t.conn->songConnection(true);
    QVERIFY2(roles.provider, qPrintable(roles.unavailable));
    const auto refused = t.send(roles.provider, roles.maxTokens);
    REFUSED(refused, ai::kOutputLimitLoweredCode);
    QCOMPARE(QString::fromStdString(refused.failure.message),
             QString("The output limit is now 500 tokens; this song was planned with 1,000. Nothing more was sent. What is finished is kept."));
    QCOMPARE(t.sent(), 1);
}

// FR-003b.
void TestMg4354LimitsAtOnce::changedLimitAsksNoConsent() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    ANSWERED(t.ask());
    const int before = t.questions;
    store(t.s, [](qt::ProviderSettings& p) {
        p.limits.maxRequestsPerSession = 7;
        p.limits.maxOutputTokens = 3000;
    });
    ANSWERED(t.ask());
    storeStudio(t.s, [](qt::StudioProviderPrefs& p) { p.budgetMaxCost = 5.0; });
    ANSWERED(t.ask());
    QCOMPARE(t.questions, before);
}

// FR-004: 5 on the parameters page and 1 in the Models panel, and the other way round.
void TestMg4354LimitsAtOnce::stricterOfTwoRequestLimitsHolds() {
    for (const bool panelIsStricter : {true, false}) {
        Studio t;
        t.open();
        if (QTest::currentTestFailed()) return;
        t.connectModel();
        if (QTest::currentTestFailed()) return;
        (void)t.apply("paramsEdit_max_requests_per_session", panelIsStricter ? 5 : 1);
        store(t.s, [&](qt::ProviderSettings& p) { p.limits.maxRequestsPerSession = panelIsStricter ? 1 : 5; });
        ANSWERED(t.ask());
        REFUSED(t.ask(), "budget.requests");
        QCOMPARE(t.sent(), 1);
    }
}

// Story 2.1, AC-4: a new price makes a new connection; it goes on counting.
void TestMg4354LimitsAtOnce::changedPriceKeepsTheCount() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    storeStudio(t.s, [](qt::StudioProviderPrefs& p) { p.budgetMaxRequests = 2; });
    ANSWERED(t.ask());
    for (const double price : {20.0, 25.0}) {
        storeStudio(t.s, [price](qt::StudioProviderPrefs& p) { p.outputPerMTok = price; });
        const auto r = t.ask();
        QCOMPARE(r.ok, price < 21.0);
    }
    QCOMPARE(t.sent(), 2);
    // Also after the connection was set up anew.
    t.conn->configurationChanged();
    REFUSED(t.ask(), "budget.requests");
}

void TestMg4354LimitsAtOnce::changedCacheKeepsTheCount() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    storeStudio(t.s, [](qt::StudioProviderPrefs& p) { p.budgetMaxRequests = 2; });
    ANSWERED(t.ask());
    store(t.s, [](qt::ProviderSettings& p) { p.cachePrompts = !p.cachePrompts; });
    t.conn->configurationChanged();
    ANSWERED(t.ask());
    store(t.s, [](qt::ProviderSettings& p) { p.cachePrompts = !p.cachePrompts; });
    t.conn->configurationChanged();
    REFUSED(t.ask(), "budget.requests");
    QCOMPARE(t.sent(), 2);
}

// Story 2.2: a request without a price, then a price and a cost limit: the sum is not known, so the limit cannot be checked.
void TestMg4354LimitsAtOnce::unknownCostSurvivesTheChange() {
    Studio t;
    t.open(Way::Claude, false);
    if (QTest::currentTestFailed()) return;
    ANSWERED(t.ask());
    storeStudio(t.s, [](qt::StudioProviderPrefs& p) {
        p.priceModel = kStudioModel;
        p.inputPerMTok = 3.0;
        p.outputPerMTok = 15.0;
        p.budgetMaxCost = 5.0;
    });
    REFUSED(t.ask(), ai::kCostUnknownEarlierCode);
    QCOMPARE(t.sent(), 1);
}

// Story 2.3: Claude, the local model, Claude again: each has its own count, and neither begins again.
void TestMg4354LimitsAtOnce::claudeCountSurvivesTheLocalModel() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    const auto choose = [&t](qt::ProviderChoice c) {
        store(t.s, [c](qt::ProviderSettings& p) { p.provider = c; });
        t.conn->configurationChanged();
    };
    storeStudio(t.s, [](qt::StudioProviderPrefs& p) { p.budgetMaxRequests = 2; });
    ANSWERED(t.ask());
    choose(qt::ProviderChoice::LocalCompatible);
    ANSWERED(t.ask());
    choose(qt::ProviderChoice::Claude);
    ANSWERED(t.ask());
    REFUSED(t.ask(), "budget.requests");
    choose(qt::ProviderChoice::LocalCompatible);
    ANSWERED(t.ask());
    REFUSED(t.ask(), "budget.requests");
    QCOMPARE(t.sent(), 4);
}

// Story 3.1, AC-3: one request of 1200 tokens and 0.006 USD.
void TestMg4354LimitsAtOnce::tableShowsTheLimitAndWhatIsLeft() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    storeStudio(t.s, [](qt::StudioProviderPrefs& p) {
        p.budgetMaxRequests = 5;
        p.budgetMaxTotalTokens = 10000;
        p.budgetMaxCost = 1.0;
    });
    ANSWERED(t.ask());
    CostTokenPanel* p = costs(t);
    p->refresh();
    QVERIFY(p->selectPeriod(t.s.w->spendPeriod()));
    QCOMPARE(row(p, "requests"), (QStringList{"1", "0", "5", "4"}));
    QCOMPARE(row(p, "total_tokens"), (QStringList{"1200", "0", "10000", "8800"}));
    const QStringList cost = row(p, "cost");
    QVERIFY2(cost[2].startsWith("1") && cost[3].startsWith("0.994"), qPrintable(cost.join(" | ")));
    QCOMPARE(p->windowNote(), QString("Each page counts for itself, and Claude and the local model apart. This table adds up everything of this window."));
    QVERIFY(!in<QLabel>(p, "costWindowNote")->isHidden());
}

// Story 3.3.
void TestMg4354LimitsAtOnce::unknownCostReadsAtMost() {
    Studio t;
    t.open(Way::Claude, false);
    if (QTest::currentTestFailed()) return;
    ANSWERED(t.ask());
    storeStudio(t.s, [](qt::StudioProviderPrefs& p) { p.budgetMaxCost = 1.0; });
    CostTokenPanel* p = costs(t);
    p->refresh();
    QVERIFY(p->selectPeriod(t.s.w->spendPeriod()));
    QVERIFY2(row(p, "cost")[3].startsWith("at most"), qPrintable(row(p, "cost").join(" | ")));
}

// Story 3.2, FR-010: the limit is changed on its page while the table is open.
void TestMg4354LimitsAtOnce::openTableFollowsAChangedLimit() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    ANSWERED(t.ask());
    CostTokenPanel* p = costs(t);
    p->refresh();
    QVERIFY(p->selectPeriod(t.s.w->spendPeriod()));
    QCOMPARE(row(p, "requests")[2], QString("no limit"));
    in<QSpinBox>(t.s.w->providerStudio(), "studioMaxRequests")->setValue(9);
    QTRY_COMPARE(row(p, "requests"), (QStringList{"1", "0", "9", "8"}));
    in<QSpinBox>(t.s.w->models(), "providerMaxRequests")->setValue(4);
    QTRY_COMPARE(row(p, "requests"), (QStringList{"1", "0", "4", "3"}));
}

// FR-012: the song's record of this window has no limit, before and after.
void TestMg4354LimitsAtOnce::recordHoldsNoLimit() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    const auto stored = [&t] {
        auto db = ws::SqliteWorkspaceStore::open(t.s.database().toStdString(), ws::SqliteOptions{});
        if (!db.ok()) return std::optional<ws::BudgetLimitValues>{};
        const auto period = std::move(db.value()->read()).take()->sessionBudget(t.s.w->spendPeriod().toStdString());
        return period.ok() && period.value() ? std::optional(period.value()->limits) : std::nullopt;
    };
    storeStudio(t.s, [](qt::StudioProviderPrefs& p) { p.budgetMaxRequests = 5; });
    ANSWERED(t.ask());
    const auto first = stored();
    storeStudio(t.s, [](qt::StudioProviderPrefs& p) {
        p.budgetMaxRequests = 3;
        p.budgetMaxTotalTokens = 9000;
        p.budgetMaxCost = 2.0;
    });
    ANSWERED(t.ask());
    costs(t)->refresh();
    const auto second = stored();
    for (const auto& l : {first, second}) {
        QVERIFY(l.has_value());
        QCOMPARE(l->maxRequests, std::int64_t(0));
        QCOMPARE(l->maxInputTokens, std::int64_t(0));
        QCOMPARE(l->maxOutputTokens, std::int64_t(0));
        QCOMPARE(l->maxCostMicros, std::int64_t(0));
    }
}

// Story 4.1, AC-2: the next request of the kept connection has no cache mark; the text that is sent is the same.
void TestMg4354LimitsAtOnce::cacheOffHoldsForTheNextRequest() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    store(t.s, [](qt::ProviderSettings& p) { p.cachePrompts = true; });
    const auto kept = t.conn->route(Entry::StudioComposeClaude, "a test request");
    QVERIFY2(kept.provider, qPrintable(kept.unavailable));
    ANSWERED(t.send(kept.provider));
    store(t.s, [](qt::ProviderSettings& p) { p.cachePrompts = false; });
    ANSWERED(t.send(kept.provider));
    QCOMPARE(t.seen.requests.size(), std::size_t(2));
    QVERIFY(t.seen.requests[0].cachePrefix);
    QVERIFY(!t.seen.requests[1].cachePrefix);
    QCOMPARE(t.seen.requests[0].system, t.seen.requests[1].system);
    QCOMPARE(t.seen.requests[0].turns.size(), t.seen.requests[1].turns.size());
    QCOMPARE(t.seen.requests[0].turns[0].text, t.seen.requests[1].turns[0].text);
}

// Story 4.2: not in the song that is being made, and from the next one on.
void TestMg4354LimitsAtOnce::timeoutAndEffortHoldForTheNextSong() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    store(t.s, [](qt::ProviderSettings& p) {
        p.limits.timeoutSeconds = 90;
        p.claudeEffort = "low";
    });
    QVERIFY(t.conn->songConnection().provider);
    store(t.s, [](qt::ProviderSettings& p) {
        p.limits.timeoutSeconds = 200;
        p.claudeEffort = "high";
    });
    QVERIFY(t.conn->songConnection(true).provider);
    QCOMPARE(t.seen.connections.back().timeoutMs, 90000);
    QCOMPARE(t.seen.connections.back().effort, QString("low"));
    QVERIFY(t.conn->songConnection().provider);
    QCOMPARE(t.seen.connections.back().timeoutMs, 200000);
    QCOMPARE(t.seen.connections.back().effort, QString("high"));
}

// Story 5.3, FR-015: the person allowed 3 requests; connecting a local model sets its own limits and says so.
void TestMg4354LimitsAtOnce::connectingNamesTheChangedLimits() {
    Studio t;
    t.open();
    if (QTest::currentTestFailed()) return;
    store(t.s, [](qt::ProviderSettings& p) { p.limits.maxRequestsPerSession = 3; });
    qt::LocalModelOffer offer;
    offer.model.id = "local-detected";
    offer.model.baseUrl = "http://127.0.0.1:5678/v1";
    offer.label = "Use local model local-detected";
    offer.params.contextTokens = 32768;
    offer.params.maxOutputTokens = 8192;
    offer.params.timeoutSeconds = 300;
    const auto used = t.conn->useLocalOffer(offer);
    QVERIFY2(used.ok(), used.ok() ? "" : used.error().message.c_str());
    QCOMPARE(t.s.stored().limits.maxRequestsPerSession, 0);
    QCOMPARE(t.s.stored().limits.maxOutputTokens, 8192);
    QString said;
    for (const auto& a : t.s.w->alertCenter()->history()) said += a.text + '\n';
    QVERIFY2(said.contains("Requests per session: 3 before, no limit now."), qPrintable(said));
    QVERIFY2(said.contains("Output limit per request: 1,000 tokens before, 8,192 tokens now."), qPrintable(said));
    QCOMPARE(t.sent(), 0);
}

MG_QTEST_MAIN(test_mg4354_limits_at_once, TestMg4354LimitsAtOnce)
#include "test_mg4354_limits_at_once.moc"
