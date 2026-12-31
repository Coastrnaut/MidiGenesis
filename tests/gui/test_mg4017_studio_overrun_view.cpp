// MG-4017 (split of MG-1375, CAP-0089): the studio window sets the input limit of a role and shows which calls used more
// than was estimated for them. Offscreen, songs in memory, planted ledgers and a scripted mock: no provider, no network, no spend.
//   Role settings    3 is stored for that role only, survives another setting, reaches the tool loop and stops it; 65 is refused with the
//                    program's own message and nothing is stored. A panel that stores 65 fails limitOutOfRangeIsRefused.
//   Cost and tokens  a planted period with one call 30% over its estimate; the row and the sentence equal the report of `studio budget
//                    overruns`. A panel that reads the estimate as what was used says "no" there and fails overrunsMatchTheReport.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "cost_token_panel.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/workspace/estimate_overrun.h"
#include "midigenesis/workspace/provider_budget.h"
#include "role_config_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

namespace {
constexpr const char* kRefused = "the input limit of the role's tool loop must be 0 (no limit) or 1..64 times its first request";
constexpr const char* kPeriod = "song-overruns";

Json parse(const std::string& s) {
    auto j = Json::parse(s);
    return j ? j.value() : Json::object();
}

// Always asks for the tool again; each answer reports 100 input tokens more than the last, from 1000.
class Asking : public ai::ModelProvider {
public:
    std::string name() const override { return "asking-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sends;
        ai::StructuredResponse r;
        r.ok = true;
        r.toolCalls = {{"toolu_" + std::to_string(sends), "get_key", parse("{}")}};
        r.stopReason = ai::StopReason::ToolUse;
        r.stopReasonRaw = "tool_use";
        r.usage.inputTokens = 900 + 100 * sends;
        r.usage.outputTokens = 20;
        r.usage.reported = true;
        return r;
    }
    int sends = 0;
};

// A song with two roles to configure and one online profile (nothing is sent to it).
struct Song {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> service;
    std::optional<SessionService> sessions;
    ai::ProviderProfileRegistry registry;
    std::string claude;

    bool open() {
        auto song = ws::WorkspaceService::create(store, "roles", ids);
        if (!song.ok()) return false;
        service.emplace(std::move(song).take());
        sessions.emplace(store, ids, mgtest::StepClock{});
        ai::ProfileCapabilities caps;
        caps.toolUse = true;
        caps.remote = true;
        auto p = ai::makeProviderProfile(ai::ProviderKind::Claude, "https://api.anthropic.com", "claude-test-model", caps, "Claude test profile");
        if (!p.ok()) return false;
        claude = p.value().id;
        return registry.add(p.value()).ok();
    }
    std::size_t events() { return store.read().value()->events(100000).value().size(); }
    std::optional<StoredRoleConfiguration> saved(const char* role) { return RoleConfigService(store, ids).current(role).take(); }
};

QSpinBox* limitField(RoleConfigPanel& panel) { return panel.findChild<QSpinBox*>("roleConfigInputLimit"); }

struct Call {
    std::int64_t inEstimate, outEstimate, inUsed, outUsed;
    bool reported;
};
// Every call is set aside first, so that an overrun of one can't refuse the next; then each is sent and settled.
bool plant(ws::MemoryWorkspaceStore& store, const std::vector<Call>& calls, int leftOpen) {
    ws::ProviderBudgetLedger ledger(store);
    ws::BudgetLimitValues limits;
    limits.maxRequests = 20;
    if (!ledger.openSession(kPeriod, limits).ok()) return false;
    std::vector<ws::ProviderAttemptId> ids;
    for (std::size_t i = 0; i < calls.size() + static_cast<std::size_t>(leftOpen); ++i) {
        ws::ReservationRequest q;
        q.sessionLabel = kPeriod;
        q.role = "melody";
        q.providerProfile = "pp_00112233aabbccdd";
        q.model = "mock-model";
        q.inputTokens = i < calls.size() ? calls[i].inEstimate : 1000;
        q.outputTokens = i < calls.size() ? calls[i].outEstimate : 200;
        auto a = ledger.reserve(q);
        if (!a.ok() || !ledger.markDispatched(a->id).ok()) return false;
        ids.push_back(a->id);
    }
    for (std::size_t i = 0; i < calls.size(); ++i)
        if (!ledger.settle(ids[i], ws::Settlement{ws::SettleOutcome::Completed, calls[i].reported, calls[i].inUsed, calls[i].outUsed, std::nullopt, ""}).ok())
            return false;
    return true;
}
QString lastCell(CostTokenPanel& panel, int row) {
    auto* t = panel.attemptTable();
    return t->item(row, t->columnCount() - 1)->text();
}
QString sentence(CostTokenPanel& panel) { return panel.findChild<QLabel*>("costOverruns")->text(); }
}  // namespace

class TestMg4017StudioOverrunView : public QObject {
    Q_OBJECT
private slots:
    void limitIsStoredForOneRole() {
        Song s;
        QVERIFY(s.open());
        RoleConfigPanel panel(*s.service, *s.sessions, s.registry);
        panel.setConsentPrompt([](const QString&) { return true; });
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        auto* limit = limitField(panel);
        QVERIFY(limit && (limit->focusPolicy() & Qt::TabFocus) && !limit->accessibleName().isEmpty());
        auto* note = panel.findChild<QLabel*>("roleConfigInputLimitNote");
        QVERIFY(note && note->text().contains("stops before a request that would pass the limit") && note->text().contains("already paid for stay"));

        // Another role first, without a limit.
        QVERIFY(panel.selectRole("harmony_specialist") && panel.selectProvider(QString::fromStdString(s.claude)));
        panel.setBudget(2, 1024);
        QVERIFY2(panel.save(), qPrintable(panel.statusText()));

        QVERIFY(panel.selectRole("bass_specialist") && panel.selectProvider(QString::fromStdString(s.claude)));
        panel.setBudget(2, 1024);
        QCOMPARE(limit->text(), QStringLiteral("no limit"));
        limit->setValue(3);
        QCOMPARE(limit->text(), QStringLiteral("3 times the first request"));
        QVERIFY2(panel.previewText().contains("at most 3 times the input of the first one"), qPrintable(panel.previewText()));
        QVERIFY2(panel.save(), qPrintable(panel.statusText()));
        QVERIFY(s.saved("bass_specialist"));
        QCOMPARE(s.saved("bass_specialist")->config.budget.maxLoopInputMultiple, 3);
        QCOMPARE(s.saved("harmony_specialist")->config.budget.maxLoopInputMultiple, 0);
        QVERIFY(panel.selectRole("harmony_specialist"));
        QCOMPARE(limit->value(), 0);

        // A new panel shows it, and saving another setting keeps it.
        RoleConfigPanel again(*s.service, *s.sessions, s.registry);
        again.setConsentPrompt([](const QString&) { return true; });
        QVERIFY(again.selectRole("bass_specialist"));
        QCOMPARE(limitField(again)->value(), 3);
        again.setBudget(4, 1024);
        QVERIFY2(again.save(), qPrintable(again.statusText()));
        QCOMPARE(s.saved("bass_specialist")->config.budget.maxRequests, 4);
        QCOMPARE(s.saved("bass_specialist")->config.budget.maxLoopInputMultiple, 3);
    }

    void limitOutOfRangeIsRefused() {
        Song s;
        QVERIFY(s.open());
        RoleConfigPanel panel(*s.service, *s.sessions, s.registry);
        int prompts = 0;
        panel.setConsentPrompt([&prompts](const QString&) { return ++prompts > 0; });
        QVERIFY(panel.selectRole("bass_specialist") && panel.selectProvider(QString::fromStdString(s.claude)));
        panel.setBudget(2, 1024);
        const auto before = s.events();
        limitField(panel)->setValue(65);
        QCOMPARE(limitField(panel)->value(), 65);  // the typed number stays; it isn't turned into 64
        QVERIFY2(panel.previewText().contains(kRefused), qPrintable(panel.previewText()));
        QVERIFY(!panel.findChild<QPushButton*>("roleConfigSave")->isEnabled());
        QVERIFY(!panel.save());
        QVERIFY2(panel.statusText().startsWith("Not saved") && panel.statusText().contains(kRefused), qPrintable(panel.statusText()));
        QCOMPARE(prompts, 0);
        QCOMPARE(s.events(), before);
        QVERIFY(!s.saved("bass_specialist"));
        limitField(panel)->setValue(64);  // the highest limit
        QVERIFY(!panel.previewText().contains(kRefused));
        QVERIFY2(panel.save(), qPrintable(panel.statusText()));
        QCOMPARE(s.saved("bass_specialist")->config.budget.maxLoopInputMultiple, 64);
    }

    void offlineRoleHasNoLimit() {
        Song s;
        QVERIFY(s.open());
        RoleConfigPanel panel(*s.service, *s.sessions, s.registry);
        panel.setConsentPrompt([](const QString&) { return true; });
        QVERIFY(panel.selectRole("bass_specialist"));
        QVERIFY(!limitField(panel)->isEnabled());
        QVERIFY(panel.selectProvider(QString::fromStdString(s.claude)));
        QVERIFY(limitField(panel)->isEnabled());
        limitField(panel)->setValue(3);
        QVERIFY(panel.selectProvider(QString(kOfflineProfile)));
        QVERIFY(!limitField(panel)->isEnabled());
        QCOMPARE(panel.configuration().budget.maxLoopInputMultiple, 0);
        QVERIFY(panel.selectProvider(QString::fromStdString(s.claude)));
        QCOMPARE(panel.configuration().budget.maxLoopInputMultiple, 3);  // the typed number comes back
        QVERIFY(panel.selectProvider(QString(kOfflineProfile)));
        panel.setBudget(0, 0);
        QVERIFY2(panel.save(), qPrintable(panel.statusText()));
        QCOMPARE(s.saved("bass_specialist")->config.budget.maxLoopInputMultiple, 0);
    }

    void savedLimitStopsTheLoop() {
        Song s;
        QVERIFY(s.open());
        RoleConfigPanel panel(*s.service, *s.sessions, s.registry);
        panel.setConsentPrompt([](const QString&) { return true; });
        QVERIFY(panel.selectRole("bass_specialist") && panel.selectProvider(QString::fromStdString(s.claude)));
        panel.setBudget(8, 1024);
        limitField(panel)->setValue(3);
        QVERIFY2(panel.save(), qPrintable(panel.statusText()));
        // The studio window gives a run exactly this list (MainWindow, setRoleInputMultiples).
        const auto limits = roleInputMultiples(RoleConfigService(s.store, s.ids).all().take());
        QVERIFY((limits == std::map<std::string, int>{{"bass_specialist", 3}}));
        ai::ClientTool key;
        key.definition = {"get_key", "Current key of the song", parse(R"({"type":"object","properties":{},"additionalProperties":false})"), true};
        key.handler = [](const Json&) { return ai::ToolOutcome{true, "C minor"}; };
        ai::StructuredRequest base;
        base.system = "You help with harmony.";
        base.turns = {{"user", "What key is the song in?"}};
        base.maxTokens = 256;
        ai::ToolLoopOptions o;
        o.maxIterations = 8;
        o.maxInputMultiple = limits.at("bass_specialist");
        Asking provider;
        const auto r = ai::runToolLoop(provider, base, {key}, o);
        QCOMPARE(provider.sends, 2);  // 1000 + 1100; the third would pass 3000
        QCOMPARE(QString::fromStdString(r.failure.code), QString(ai::kInputGrowthCode));
    }

    void overrunsMatchTheReport() {
        ws::MemoryWorkspaceStore store;
        QVERIFY(ws::WorkspaceService::create(store, "overruns").ok());
        // 30% over in input; within the estimate; a little over in input and 30% in output; no count reported; one still open.
        QVERIFY(plant(store, {{1000, 200, 1300, 180, true}, {1000, 200, 900, 200, true}, {1000, 200, 1004, 260, true}, {1000, 200, 0, 0, false}}, 1));
        const auto stored = [&store] {
            auto rd = store.read().take();
            const auto b = rd->sessionBudget(kPeriod).value();
            QString out = QString::number(rd->events(100000).value().size());
            for (const auto& a : rd->providerAttempts(b->id).value()) out += QString("|%1 %2 %3").arg(int(a.state)).arg(a.updatedAt.ms).arg(a.inputTokens.value_or(-1));
            return out;
        };
        const QString before = stored();
        CostTokenPanel panel([&store] { return &store; }, [] { return std::vector<std::string>{kPeriod}; });
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QCOMPARE(panel.attemptTable()->rowCount(), 5);
        QCOMPARE(panel.attemptTable()->horizontalHeaderItem(panel.attemptTable()->columnCount() - 1)->text(), QStringLiteral("Used more than estimated"));
        QCOMPARE(lastCell(panel, 0), QStringLiteral("input: 1300 instead of 1000 tokens (300 more, 30%)"));
        QCOMPARE(lastCell(panel, 1), QStringLiteral("no"));
        QCOMPARE(lastCell(panel, 2), QStringLiteral("input: 1004 instead of 1000 tokens (4 more, less than 1%); output: 260 instead of 200 tokens (60 more, 30%)"));
        QCOMPARE(lastCell(panel, 3), QStringLiteral("not known"));
        QCOMPARE(lastCell(panel, 4), QStringLiteral("not known"));

        // The sentence is written from the figures of the command's report, which equal the answer key.
        ws::ProviderBudgetLedger ledger(store);
        const auto report = ws::estimateOverruns(ledger, kPeriod);
        QVERIFY(report.ok());
        const Json j = ws::overrunReportJson(report.value());
        QCOMPARE(j["input"]["overruns"].asInt(), 2);
        QCOMPARE(j["input"]["comparable"].asInt(), 3);
        QCOMPARE(j["input"]["largest"].asInt(), 300);
        QCOMPARE(j["input"]["median"].asInt(), 4);
        QCOMPARE(j["input"]["p95"].asInt(), 300);
        QCOMPARE(j["output"]["overruns"].asInt(), 1);
        QCOMPARE(j["output"]["largest"].asInt(), 60);
        QCOMPARE(j["not_comparable"].asInt(), 2);
        QCOMPARE(sentence(panel), QStringLiteral("Input was higher than estimated in 2 of 3 calls: at most 300 tokens more, half of them at most 4, 95% of them at most 300. "
                                                 "Output was higher than estimated in 1 of 3 calls, by 60 tokens. "
                                                 "2 calls can't be compared: they are still open, were never sent, or their tokens were not reported."));
        QTest::keyClick(panel.refreshButton(), Qt::Key_Space);
        QCOMPARE(stored(), before);
    }

    void nothingToCompareSaysSo() {
        ws::MemoryWorkspaceStore store;
        QVERIFY(ws::WorkspaceService::create(store, "overruns").ok());
        QVERIFY(plant(store, {}, 1));
        CostTokenPanel panel([&store] { return &store; }, [] { return std::vector<std::string>{kPeriod}; });
        QCOMPARE(lastCell(panel, 0), QStringLiteral("not known"));
        QCOMPARE(sentence(panel), QStringLiteral("No call of this period can be compared with its estimate. "
                                                 "1 call can't be compared: it is still open, was never sent, or its tokens were not reported."));
        QVERIFY(!sentence(panel).contains('%'));
        CostTokenPanel none([] { return static_cast<ws::WorkspaceStore*>(nullptr); });
        QVERIFY(sentence(none).isEmpty());
    }
};

MG_QTEST_MAIN(test_mg4017_studio_overrun_view, TestMg4017StudioOverrunView)
#include "test_mg4017_studio_overrun_view.moc"
