// MG-5313, story 3: a pause, a cancel, a limit, a permission or an earlier request that can't be read is never taken as "there is none".
// Made-up songs in temporary folders, over the store that the studio uses. Scripted models only: no network, no key.
#include "mg_test_main.h"
#include <QLabel>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>
#include <memory>
#include <optional>

#include "../core_standalone/session_mode_fixture.h"
#include "mg5313_records.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/batch_campaign.h"
#include "midigenesis/orchestration/cancellation.h"
#include "midigenesis/orchestration/pause_resume.h"
#include "midigenesis/orchestration/run_policy.h"
#include "midigenesis/orchestration/run_send_gate.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/retry_policy.h"
#include "next_action_card.h"
#include "run_policy_panel.h"
#include "session_controls_bar.h"

using namespace mg;
using namespace mg::orch;
using namespace mg5313;

namespace {

const std::string kPart = "ws.store.part_read";
const std::string kDigest(64, 'c');

std::string code(const Status& s) { return s.ok() ? "ok" : s.error().code; }
template <class T>
std::string code(const Result<T>& r) {
    return r.ok() ? "ok" : r.error().code;
}
QString asText(const std::string& s) { return QString::fromStdString(s); }

// A song with a plan of three sections and one session on the version `branch`.
struct Song {
    QTemporaryDir dir;
    QString path = dir.filePath("song.mgworkspace");
    ws::IdGenerator ids;
    mgtest::StepClock clock;
    std::unique_ptr<ws::SqliteWorkspaceStore> store;
    std::optional<ws::WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<ws::RequestJournal> journal;
    std::optional<PauseControl> pauses;
    std::optional<RunPolicyService> policy;
    std::optional<AutonomousMode> autonomy;
    ws::SessionId sid;
    bool ok = false;

    explicit Song(ws::SessionMode mode = ws::SessionMode::Guided, const std::string& branch = "main") {
        const auto now = [this] { return clock(); };
        QDir().mkpath(path);
        auto s = ws::SqliteWorkspaceStore::open(database(path).toStdString());
        if (!s.ok()) return;
        store = std::move(s).take();
        auto made = ws::WorkspaceService::create(*store, "rules", ids);
        if (!made.ok()) return;
        song.emplace(std::move(made).take());
        auto person = ws::DocumentBridge::attach(*song);
        if (!person.ok() || !person.value().edit(mgtest::modeSong(), "seed").ok()) return;
        if (branch != "main" && !song->createBranch(branch, ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) return;
        sessions.emplace(*store, ids, now);
        journal.emplace(*store, ids, now);
        pauses.emplace(*song, *sessions, *journal, ids, now);
        policy.emplace(*song, *sessions, ids, now);
        autonomy.emplace(*song, *sessions, *journal, ids, now);
        auto made2 = mgtest::createModeSession(*sessions, mode, branch);
        if (!made2.ok()) return;
        sid = made2.value();
        ok = true;
    }
    ws::TaskId task(const char* key) { return mgtest::taskId(*sessions, sid, key); }
    bool running(const char* key) {
        return mgtest::moveTask(*sessions, sid, key, TaskState::Ready, TaskActor::systemActor()).ok() &&
               mgtest::moveTask(*sessions, sid, key, TaskState::Running, TaskActor::systemActor()).ok();
    }
    int entries(const char* kind) { return sql(path, QStringLiteral("SELECT count(*) FROM events WHERE kind = '%1'").arg(QLatin1String(kind))).toInt(); }
};

RunPolicy alone(AcceptancePolicy acceptance, int requests) {
    RunPolicy p;
    p.mode = ws::SessionMode::Autonomous;
    p.limits = AutonomyLimits{requests, 3600, 500000};
    p.acceptance = acceptance;
    return p;
}

// Counts what would be sent.
class Counting final : public ai::ModelProvider {
public:
    int requests = 0;
    std::string name() const override { return "mock-claude"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++requests;
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.providerName = name();
        r.model = req.model;
        r.usage = {100, 50, 0, 0, true};
        r.text = "answer";
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }
};

}  // namespace

class TestMg5313Rules : public QObject {
    Q_OBJECT
private slots:
    // The person asked for a pause while a task was working. Nothing new starts, and Resume doesn't say "nothing to resume" (FR-003).
    void pauseIsNotMissed() {
        Song s;
        QVERIFY(s.ok && s.running("form@song"));
        QVERIFY(s.pauses->requestPause(s.sid, TaskActor::user(), "a break").ok());
        QCOMPARE(code(s.pauses->admit(s.sid)), std::string("orch.pause.pending"));
        QString pause;
        setApart(s.path, QString::fromUtf8(kPauseRequestedEvent), &pause);
        if (QTest::currentTestFailed()) return;
        Broken list(s.path, pause);
        QVERIFY(list.works());
        const int before = s.entries(kResumedEvent);
        QCOMPARE(code(storedRunStatus(*s.store, s.sid)), kPart);
        QCOMPARE(code(s.pauses->admit(s.sid)), kPart);
        QCOMPARE(code(s.pauses->admitTask(s.task("harmony@song"))), kPart);
        QCOMPARE(code(s.pauses->checkTransition(s.task("harmony@song"), TaskState::Ready)), kPart);
        QCOMPARE(code(s.pauses->resume(s.sid, TaskActor::user())), kPart);
        QVERIFY(list.putBack());
        QCOMPARE(s.entries(kResumedEvent), before);
        QCOMPARE(code(s.pauses->admit(s.sid)), std::string("orch.pause.pending"));
    }

    // The cancel was noted, but the program ended before the session was marked (FR-003).
    void cancelIsNotMissed() {
        Song s;
        QVERIFY(s.ok);
        SessionCanceller canceller(*s.song, *s.sessions, *s.journal, s.ids, [&s] { return s.clock(); });
        CancellationSignal signal;
        QVERIFY(canceller.cancel(s.sid, signal, TaskActor::user(), "enough").ok());
        sql(s.path, QStringLiteral("UPDATE sessions SET status = 'active'"));
        QCOMPARE(code(canceller.admit(s.sid)), std::string("orch.cancel.cancelled"));
        QString cancel;
        setApart(s.path, QString::fromUtf8(kCancelRecordEvent), &cancel);
        if (QTest::currentTestFailed()) return;
        Broken list(s.path, cancel);
        QVERIFY(list.works());
        QCOMPARE(code(storedRunStatus(*s.store, s.sid)), kPart);
        QCOMPARE(code(canceller.admit(s.sid)), kPart);
        QVERIFY(list.putBack());
        QCOMPARE(code(storedRunStatus(*s.store, s.sid)), std::string("orch.cancel.cancelled"));
    }

    // The person made the limits tighter; the entry can't be read, and the older, wider limits must not count (FR-003).
    void limitIsNotMissed_data() {
        QTest::addColumn<int>("way");
        QTest::newRow("autonomous mode") << 0;
        QTest::newRow("the rules of the run, at its start") << 1;
        QTest::newRow("the request journal") << 2;
    }
    void limitIsNotMissed() {
        QFETCH(int, way);
        Song s(way == 2 ? ws::SessionMode::Guided : ws::SessionMode::Autonomous, way == 2 ? "main" : "draft-1");
        QVERIFY(s.ok);
        QString lost;
        if (way == 0) {
            QVERIFY(s.autonomy->start(s.sid, {10, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "ten").ok());
            QVERIFY(s.autonomy->start(s.sid, {0, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "none").ok());
            setApart(s.path, QString::fromUtf8(kAutoStartEvent), &lost);
            if (QTest::currentTestFailed()) return;
            Broken list(s.path, lost);
            QVERIFY(list.works());
            QCOMPARE(code(s.autonomy->admit(s.sid, 0)), kPart);
            QCOMPARE(code(s.autonomy->checkTransition(s.task("form@song"), TaskState::Ready)), kPart);
            QVERIFY(list.putBack());
            QCOMPARE(code(s.autonomy->admit(s.sid, 0)), std::string("orch.auto.limit"));
        } else if (way == 1) {
            QVERIFY(s.policy->apply(s.sid, alone(AcceptancePolicy::StageValid, 20), TaskActor::user(), "wide").ok());
            QVERIFY(s.policy->apply(s.sid, alone(AcceptancePolicy::StageValid, 1), TaskActor::user(), "tight").ok());
            setApart(s.path, QString::fromUtf8(kRunPolicyEvent), &lost);
            if (QTest::currentTestFailed()) return;
            SessionControls controls(*s.song, *s.sessions, *s.journal, s.ids, [&s] { return s.clock(); });
            Broken list(s.path, lost);
            QVERIFY(list.works());
            QCOMPARE(code(controls.start(s.sid, TaskActor::user())), kPart);
            QVERIFY(list.putBack());
            QCOMPARE(s.entries(kAutoStartEvent), 0);
            QCOMPARE(s.entries(kRunStartedEvent), 0);
            QVERIFY(controls.start(s.sid, TaskActor::user()).ok());
            QCOMPARE(s.autonomy->status(s.sid).value().start->limits.maxRequests, std::int64_t(1));
        } else {
            const ws::TaskId task = s.task("form@song");
            for (int i = 0; i < 120; ++i) QVERIFY(s.journal->recordIntent(ws::IntentInput{task, 10, true, kDigest, std::nullopt, std::nullopt, std::nullopt}).ok());
            const QString list = QStringLiteral("SELECT id FROM attempts ORDER BY rowid");
            Broken rows(s.path, sql(s.path, list + QStringLiteral(" LIMIT 1 OFFSET 80")).toString(), list);
            QVERIFY(rows.works());
            QVERIFY(!s.journal->recordIntent(ws::IntentInput{task, 10, true, kDigest, 1205, std::nullopt, std::nullopt}).ok());
            QVERIFY(rows.putBack());
            QCOMPARE(sql(s.path, QStringLiteral("SELECT count(*) FROM attempts")).toInt(), 120);
        }
    }

    // "Hold everything for me" can't be read: the change that arrived waits for the person, with its own reason (FR-003).
    void permissionHoldsTheChange_data() {
        QTest::addColumn<bool>("byPolicy");
        QTest::newRow("rules of the run") << true;
        QTest::newRow("autonomous mode") << false;
    }
    void permissionHoldsTheChange() {
        QFETCH(bool, byPolicy);
        Song s(ws::SessionMode::Autonomous, "draft-1");
        QVERIFY(s.ok);
        QString lost;
        if (byPolicy) {
            QVERIFY(s.policy->apply(s.sid, alone(AcceptancePolicy::StageValid, 5), TaskActor::user(), "take them in").ok());
            QVERIFY(s.autonomy->start(s.sid, {5, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "go").ok());
            QVERIFY(s.policy->apply(s.sid, alone(AcceptancePolicy::HoldAll, 5), TaskActor::user(), "ask me").ok());
        } else {
            QVERIFY(s.autonomy->start(s.sid, {5, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "go").ok());
            QVERIFY(s.autonomy->start(s.sid, {5, 3600, 0}, AcceptancePolicy::HoldAll, TaskActor::user(), "ask me").ok());
        }
        QVERIFY(s.running("form@song"));
        const auto change = mgtest::produceCandidate(*s.song, *s.sessions, s.sid, "form@song", "draft-1");
        QVERIFY(change.ok());
        setApart(s.path, QString::fromUtf8(byPolicy ? kRunPolicyEvent : kAutoStartEvent), &lost, 200);
        if (QTest::currentTestFailed()) return;
        const auto head = s.song->snapshot("draft-1").value().revision.id;
        Broken list(s.path, lost, Broken::Page::Index);  // the task's own entries, which came later, stay readable
        QVERIFY(list.works());
        if (byPolicy) {
            ApprovalInboxActions inbox(*s.song, *s.sessions, s.ids, [&s] { return s.clock(); });
            const auto r = inbox.stageResult(s.sid, change.value().recordHash);
            QVERIFY2(r.ok(), code(r).c_str());
            QCOMPARE(r.value().staging.outcome, StagingOutcome::Held);
            QCOMPARE(r.value().staging.cause, std::string("records_unread"));
            QCOMPARE(asText(r.value().text()), QStringLiteral("held for review, because part of the song's records can't be read and your permission for this run isn't known: "
                                                            "waits in the inbox"));
        } else {
            const auto r = s.autonomy->stage(s.sid, change.value().recordHash);
            QVERIFY2(r.ok(), code(r).c_str());
            QCOMPARE(r.value().outcome, StagingOutcome::Held);
            QCOMPARE(r.value().cause, std::string("records_unread"));
        }
        QCOMPARE(s.song->snapshot("draft-1").value().revision.id, head);
        QCOMPARE(s.sessions->load(s.sid).value().task(s.task("form@song"))->state, TaskState::WaitingApproval);
    }

    // A step of a campaign left and the program ended. Going on sends it no second time, and gives no reservation back (FR-002, N9).
    void campaignSendsNothing_data() {
        QTest::addColumn<bool>("sent");
        QTest::newRow("a step that was sent") << true;
        QTest::newRow("a reservation whose entry can't be read") << false;
    }
    void campaignSendsNothing() {
        QFETCH(bool, sent);
        Song s;
        QVERIFY(s.ok);
        Counting model;
        ws::DirectBudgetPort port(*s.store, s.ids);
        const std::string budget = std::string(kCampaignBudgetPrefix) + "rules";
        ai::PriceTable prices;
        ai::ModelPrice price;
        price.model = "mock-claude-model";
        price.inputPerMTok = 5.0;
        price.outputPerMTok = 25.0;
        QVERIFY(prices.set(price).ok());
        const auto lane = [&](ws::PersistentBudgetProvider& layer) {
            CampaignLanes lanes;
            lanes.claude = laneFromBudgetLayer(layer, layer);
            return lanes;
        };
        const ws::BudgetBinding binding{budget, "claude", "mock-claude-profile", "mock-claude-model"};
        CampaignSpec spec;
        spec.label = "rules";
        spec.briefs = {{"b1", "A calm song in A minor"}};
        spec.limits.maxCostMicros = 10'000'000;
        std::erase_if(spec.stages, [](const CampaignStage& st) { return st.lane != CampaignLane::Claude; });
        CampaignStageHandler handler;
        handler.request = [](const CampaignStepContext& c) {
            ai::StructuredRequest r;
            r.system = "stage " + c.stage.key;
            r.turns = {{"user", "brief " + c.brief.id, {}, {}}};
            return r;
        };
        handler.check = [](const CampaignStepContext&, std::string_view answer) {
            StageCheck c;
            c.ok = true;
            c.output = std::string(answer);
            return c;
        };
        handler.offline = [](const CampaignStepContext&) -> Result<std::string> { return std::string("offline"); };
        BatchCampaign campaign(*s.song, port, s.ids, [&s] { return s.clock(); });
        const auto id = campaign.create(spec);
        QVERIFY2(id.ok(), code(id).c_str());
        {
            ws::PersistentBudgetProvider layer(model, port, binding, prices);
            auto lanes = lane(layer);
            const auto r = campaign.run(id.value(), lanes, handler, [&](CampaignPoint p, std::string_view) { return p == (sent ? CampaignPoint::AfterSend : CampaignPoint::BeforeSend); });
            QVERIFY2(r.ok() && r.value().stop == "interrupted", code(r).c_str());
        }
        QCOMPARE(model.requests, sent ? 1 : 0);
        QString step;
        setApart(s.path, QString::fromUtf8(kCampaignRequestEvent), &step);
        if (QTest::currentTestFailed()) return;
        const QString booked = QStringLiteral("SELECT id || ' ' || state FROM provider_attempts ORDER BY rowid");
        const QStringList before = firstColumn(s.path, booked);
        QCOMPARE(before.size(), 1);
        Broken list(s.path, step);
        QVERIFY(list.works());
        ws::PersistentBudgetProvider layer(model, port, binding, prices);  // the program was started again
        auto lanes = lane(layer);
        const auto again = campaign.run(id.value(), lanes, handler, {});
        QCOMPARE(model.requests, sent ? 1 : 0);
        QCOMPARE(firstColumn(s.path, booked), before);
        QCOMPARE(code(again), kPart);
    }

    // A variant left and the program ended. It isn't sent again without a question (FR-002).
    void variantIsNotSentAgain() {
        Song s;
        QVERIFY(s.ok);
        VariantJobService jobs(*s.song, *s.sessions, s.ids, [&s] { return s.clock(); });
        VariantJobSpec spec;
        spec.task = s.task("bass@s02");
        spec.count = 2;
        spec.baseSeed = 100;
        spec.tracks = {"Bass"};
        spec.engine = "mock:claude";
        spec.providerProfile = "pp_0011223344556677";
        spec.model = "mock-model";
        spec.mock = true;
        spec.tokensPerVariant = 100;
        spec.limits.maxRequests = 2;
        const auto job = jobs.request(spec, TaskActor::user());
        QVERIFY2(job.ok(), code(job).c_str());
        const auto first = jobs.next(job.value().id, TaskActor::user());
        QVERIFY(first.ok() && first.value() && first.value()->index == 0);
        QString start;
        setApart(s.path, QString::fromUtf8(kVariantStartEvent), &start, 200);
        if (QTest::currentTestFailed()) return;
        Broken list(s.path, start, Broken::Page::Index);
        QVERIFY(list.works());
        const auto again = jobs.next(job.value().id, TaskActor::user());
        QCOMPARE(code(again), kPart);
        QVERIFY(jobs.load(job.value().id).ok());  // the panel still shows the job
        QVERIFY(list.putBack());
        QCOMPARE(s.entries(kVariantStartEvent), 1);
        const auto readable = jobs.next(job.value().id, TaskActor::user());
        QVERIFY(readable.ok() && readable.value() && readable.value()->index == 1);
    }

    // The list of requests breaks off before the retry that was already made (FR-002).
    void retryIsNotSentTwice() {
        Song s;
        QVERIFY(s.ok);
        const ws::TaskId task = s.task("form@song");
        QVERIFY(s.running("form@song"));
        const auto intent = [&] { return s.journal->recordIntent(ws::IntentInput{task, 10, true, kDigest, std::nullopt, std::nullopt, std::nullopt}); };
        const auto failed = intent();
        QVERIFY(failed.ok());
        const auto permit = s.journal->beginDispatch(failed.value().attempt);
        QVERIFY2(permit.ok(), code(permit).c_str());
        const auto noted = s.journal->recordFailure(failed.value().attempt, "http.400", ws::Usage{});
        QVERIFY2(noted.ok(), code(noted).c_str());
        for (int i = 0; i < 60; ++i) QVERIFY(intent().ok());
        ws::RetryPolicy retry(*s.journal);
        ws::RetryRequest next;
        next.requestDigest = kDigest;
        next.reserveMicros = 10;
        const auto once = retry.explicitRetry(failed.value().attempt, ws::Actor::user(), next, true);
        QVERIFY2(once.ok(), code(once).c_str());
        for (int i = 0; i < 40; ++i) QVERIFY(intent().ok());
        const int before = sql(s.path, QStringLiteral("SELECT count(*) FROM attempts")).toInt();
        Broken rows(s.path, asText(once.value().str()), QStringLiteral("SELECT id FROM attempts ORDER BY rowid"));
        QVERIFY(rows.works());
        QVERIFY(!retry.explicitRetry(failed.value().attempt, ws::Actor::user(), next, true).ok());
        QVERIFY(rows.putBack());
        QCOMPARE(sql(s.path, QStringLiteral("SELECT count(*) FROM attempts")).toInt(), before);
        QCOMPARE(code(retry.explicitRetry(failed.value().attempt, ws::Actor::user(), next, true)), std::string("ws.retry.fork"));
    }

    // Run policy panel: a change of the rules is refused with the reason, and neither mode nor rules change (FR-005).
    void refusedRulesStay() {
        Song s(ws::SessionMode::Guided, "draft-1");
        QVERIFY(s.ok);
        QVERIFY(s.policy->apply(s.sid, alone(AcceptancePolicy::StageValid, 5), TaskActor::user(), "first").ok());
        QString lost;
        setApart(s.path, QString::fromUtf8(kRunPolicyEvent), &lost);
        if (QTest::currentTestFailed()) return;
        gui::RunPolicyPanel panel(*s.policy);
        panel.setSession(s.sid, mgtest::modePlan());
        Broken list(s.path, lost);
        QVERIFY(list.works());
        panel.setMode(ws::SessionMode::Guided);
        QVERIFY(!panel.apply());
        const QString said = panel.statusText();
        QVERIFY2(said.startsWith(QStringLiteral("Not applied: part of the song's records could not be read (")), qPrintable(said));
        QVERIFY2(said.endsWith(QStringLiteral("). The rules stay as they are. Make the change again when the records can be read; Cancel and Pause work.")), qPrintable(said));
        QVERIFY(list.putBack());
        QCOMPARE(s.sessions->load(s.sid).value().record.mode, ws::SessionMode::Autonomous);
        const auto rules = s.policy->history(s.sid);
        QVERIFY(rules.ok());
        QCOMPARE(rules.value().size(), std::size_t(1));
    }

    // Run controls: a saved run and the start of an autonomous one are refused, each with its own ending (FR-005).
    void runControlsNameTheReason_data() {
        QTest::addColumn<bool>("start");
        QTest::newRow("Resume of a saved run") << false;
        QTest::newRow("Start of an autonomous run") << true;
    }
    void runControlsNameTheReason() {
        QFETCH(bool, start);
        Song s(start ? ws::SessionMode::Autonomous : ws::SessionMode::Guided, start ? "draft-1" : "main");
        QVERIFY(s.ok);
        SessionControls controls(*s.song, *s.sessions, *s.journal, s.ids, [&s] { return s.clock(); });
        if (start) QVERIFY(s.policy->apply(s.sid, alone(AcceptancePolicy::StageValid, 5), TaskActor::user(), "first").ok());
        else {
            QVERIFY(controls.noteRun(s.sid, TaskActor::user()).ok());
            QVERIFY(controls.pause(s.sid, TaskActor::user()).ok());
        }
        QString lost;
        setApart(s.path, QString::fromUtf8(start ? kRunPolicyEvent : kPauseSettledEvent), &lost);
        if (QTest::currentTestFailed()) return;
        gui::SessionControlsBar bar(controls);
        bar.setSession(s.sid);
        Broken list(s.path, lost);
        QVERIFY(list.works());
        const int runs = s.entries(kRunStartedEvent);
        QVERIFY(!(start ? bar.start() : bar.resume()));
        const QString said = bar.statusText();
        QVERIFY2(said.startsWith(QStringLiteral("Not done: part of the song's records could not be read (")), qPrintable(said));
        QVERIFY2(said.endsWith(start ? QStringLiteral("). Nothing was sent.") : QStringLiteral("). Nothing more was sent.")), qPrintable(said));
        QCOMPARE(s.entries(kRunStartedEvent), runs);
        QCOMPARE(s.entries(kResumedEvent), 0);
    }

    // Cancel, Pause and "Save and close" work while the list breaks off, and their entry is there when it can be read again (FR-014).
    void aStopIsNeverRefused_data() {
        QTest::addColumn<QString>("what");
        for (const char* row : {"Cancel", "Pause", "Save and close"}) QTest::newRow(row) << QString::fromLatin1(row);
    }
    void aStopIsNeverRefused() {
        QFETCH(QString, what);
        Song s;
        QVERIFY(s.ok);
        SessionControls controls(*s.song, *s.sessions, *s.journal, s.ids, [&s] { return s.clock(); });
        QVERIFY(controls.noteRun(s.sid, TaskActor::user()).ok());
        addNotes(s.path, s.sid.str(), 60);
        const QString lost = sql(s.path, QStringLiteral("SELECT id FROM events WHERE subject = '%1' ORDER BY seq DESC LIMIT 1 OFFSET 20").arg(asText(s.sid.str()))).toString();
        gui::SessionControlsBar bar(controls);
        bar.setConfirmer([](const QString&) { return true; });
        bar.setSession(s.sid);
        Broken list(s.path, lost);
        QVERIFY(list.works());
        const int newest = sql(s.path, QStringLiteral("SELECT max(seq) FROM events")).toInt();
        QVERIFY2(what == "Cancel" ? bar.cancel() : what == "Pause" ? bar.pause() : bar.saveAndClose(), qPrintable(bar.statusText()));
        // A pause is stored as an entry only, because the program can't read back to it; it counts as soon as the list can be read.
        if (what == "Cancel") QVERIFY(s.sessions->load(s.sid).value().record.status == ws::SessionStatus::Cancelled);
        QVERIFY(list.putBack());
        QCOMPARE(sql(s.path, QStringLiteral("SELECT count(*) FROM events WHERE subject = '%1' AND seq > %2").arg(asText(s.sid.str())).arg(newest)).toInt() > 0, true);
        if (what == "Cancel") QVERIFY(!bar.resume());
    }

    // The run controls, the "Next step" card and the panel of the run's rules still show the run (FR-008).
    void viewsStayUsable() {
        Song s;
        QVERIFY(s.ok);
        SessionControls controls(*s.song, *s.sessions, *s.journal, s.ids, [&s] { return s.clock(); });
        QVERIFY(controls.noteRun(s.sid, TaskActor::user()).ok());
        addNotes(s.path, s.sid.str(), 60);
        const QString lost = sql(s.path, QStringLiteral("SELECT id FROM events WHERE subject = '%1' ORDER BY seq DESC LIMIT 1 OFFSET 20").arg(asText(s.sid.str()))).toString();
        Broken list(s.path, lost);
        QVERIFY(list.works());
        gui::SessionControlsBar bar(controls);
        bar.setSession(s.sid);
        QVERIFY2(bar.lastState() && bar.lastState()->status == ws::SessionStatus::Active, qPrintable(bar.statusText()));
        gui::NextActionCard card(*s.song, *s.sessions, *s.journal);
        card.setSession(s.sid);
        QVERIFY2(card.lastView(), qPrintable(card.headline()));
        QVERIFY(!card.countsText().isEmpty());
        gui::RunPolicyPanel panel(*s.policy);
        panel.setSession(s.sid, mgtest::modePlan());
        QVERIFY2(!panel.statusText().contains(kCode), qPrintable(panel.statusText()));
        QVERIFY(s.policy->current(s.sid).ok());
    }
};

MG_QTEST_MAIN(test_mg5313_rules, TestMg5313Rules)
#include "test_mg5313_rules.moc"
