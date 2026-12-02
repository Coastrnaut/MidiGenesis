// MG-557 autonomous journey: the person sets an autonomous run with a finite request limit in the AI composer's Run
// policy tab and starts it in the Run controls tab; the agent works on the session draft until the limit stops it; the
// person promotes the draft into main with the session's own Promote draft... control (Run controls tab, MG-369
// follow-up; confirmation) and then cancels the rest of the run. The agent side is a
// scripted MOCK (session, candidate, autonomy and request-journal services of the product; no provider, nothing is
// sent: a "request" is only the journal intent the dispatcher would write before sending). Oracles: main is never
// overwritten (it changes only by the person's promotion, whose parent is the previous main head) and no request is admitted
// beyond the person's limit or after the cancellation. Scripted automation of the real studio; not a usability result.
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>

#include "../../core_standalone/session_mode_fixture.h"
#include "journey_helpers.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/workspace/request_journal.h"
#include "run_policy_panel.h"
#include "session_controls_bar.h"

namespace mg::harness {

namespace {

constexpr const char* kAutoDraft = "draft-auto";
constexpr int kLimit = 4;  // requests the person allows

struct AutoState {
    ws::SessionId session;
    QString mainToken;
    int mainVersions = 0;
    int admitted = 0, refused = 0;
    bool mainOk = true;
    QStringList checks;
    QStringList requestLog;
};
AutoState g_auto;

QString autoHead(Harness& h, const char* branch) {
    auto snap = h.doc()->workspaceService()->snapshot(branch);
    return snap.ok() ? QString::fromStdString(snap.value().token.str()) : QString();
}

int autoVersions(Harness& h, const char* branch) {
    auto hist = h.doc()->workspaceService()->history(branch, 1000);
    return hist.ok() ? static_cast<int>(hist.value().size()) : -1;
}

void checkMainUntouched(Harness& h, const QString& when) {
    const bool ok = autoHead(h, "main") == g_auto.mainToken && autoVersions(h, "main") == g_auto.mainVersions;
    g_auto.mainOk = g_auto.mainOk && ok;
    g_auto.checks << QStringLiteral("%1: main %2").arg(when, ok ? QStringLiteral("unchanged") : QStringLiteral("CHANGED"));
    h.oracle(QStringLiteral("main unchanged after %1").arg(when), ok);
}

std::int64_t journalRequests(Harness& h) {
    auto& song = *h.doc()->workspaceService();
    orch::SessionService sessions(song.store());
    ws::RequestJournal journal(song.store());
    orch::AutonomousMode autonomy(song, sessions, journal);
    auto u = autonomy.usage(g_auto.session);
    return u.ok() ? u.value().requests : -1;
}

void autoSetup(Harness& h) {
    g_auto = AutoState{};
    h.doc()->setComposition(mgtest::modeSong(), QStringLiteral("song"));
    QString why;
    if (!h.doc()->flushAutosave(&why)) return h.setupFailed(QStringLiteral("song not stored: %1").arg(why));
    auto& song = *h.doc()->workspaceService();
    if (!song.createBranch(kAutoDraft, ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) return h.setupFailed(QStringLiteral("draft not created"));
    orch::SessionService sessions(song.store());
    auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, kAutoDraft);
    if (!sid.ok()) return h.setupFailed(QStringLiteral("session not created: %1").arg(QString::fromStdString(sid.error().message)));
    g_auto.session = sid.value();
}

// One simulated provider request of the MOCK agent: the admission check, then the journal intent (nothing is sent).
bool mockRequest(orch::AutonomousMode& autonomy, ws::RequestJournal& journal, const ws::TaskId& task, const std::string& key) {
    auto a = autonomy.admit(g_auto.session, 0);
    if (!a.ok()) {
        ++g_auto.refused;
        g_auto.requestLog << QStringLiteral("%1: refused (%2)").arg(QString::fromStdString(key), QString::fromStdString(a.error().code));
        return false;
    }
    std::string digest(64, 'a');
    digest[62] = static_cast<char>('0' + (g_auto.admitted / 10) % 10);
    digest[63] = static_cast<char>('0' + g_auto.admitted % 10);
    if (!journal.recordIntent(ws::IntentInput{task, 0, true, digest, std::nullopt, std::nullopt, std::nullopt}).ok()) return false;
    ++g_auto.admitted;
    g_auto.requestLog << QStringLiteral("%1: admitted (journal intent only; nothing sent)").arg(QString::fromStdString(key));
    return true;
}

// MOCK agent: works the plan in order, one admitted request per task, until the limit stops it.
void mockRun(Harness& h) {
    h.step("mock_agent_run", "mock", false);
    auto& song = *h.doc()->workspaceService();
    orch::SessionService sessions(song.store());
    ws::RequestJournal journal(song.store());
    orch::AutonomousMode autonomy(song, sessions, journal);
    const mgtest::Mover gated = [&](const ws::TaskId& t, orch::TaskState from, std::uint32_t n, orch::TaskState to, const orch::TaskActor& a) -> Status {
        auto r = autonomy.transition(t, from, n, to, a, "mock agent");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    int staged = 0, pitch = 43;
    for (const char* k : {"form@song", "harmony@song", "motif@song", "bass@s01", "bass@s02", "bass@s03"}) {
        const ws::TaskId task = mgtest::taskId(sessions, g_auto.session, k);
        if (!mockRequest(autonomy, journal, task, k)) break;  // the limit stops the run: no further task starts
        for (auto to : {orch::TaskState::Ready, orch::TaskState::Running})
            if (Status s = mgtest::moveTask(sessions, g_auto.session, k, to, orch::TaskActor::systemActor(), gated); !s.ok()) {
                h.error(QStringLiteral("MOCK agent could not start %1: %2").arg(QString::fromLatin1(k), QString::fromStdString(s.error().message)));
                return;
            }
        if (std::string(k).rfind("bass@", 0) == 0) {
            auto c = mgtest::produceCandidate(song, sessions, g_auto.session, k, kAutoDraft, pitch++);
            auto st = c.ok() ? autonomy.stage(g_auto.session, c.value().recordHash) : Result<orch::StagingResult>(c.error());
            if (!st.ok() || st.value().outcome != orch::StagingOutcome::Staged) {
                h.error(QStringLiteral("MOCK agent result for %1 not staged on the draft").arg(QString::fromLatin1(k)));
                return;
            }
            ++staged;
        } else if (Status s = mgtest::moveTask(sessions, g_auto.session, k, orch::TaskState::Succeeded, orch::TaskActor::systemActor(), gated); !s.ok()) {
            h.error(QStringLiteral("MOCK agent could not finish %1").arg(QString::fromLatin1(k)));
            return;
        }
    }
    h.ok(QStringLiteral("MOCK agent (scripted, no provider): %1 request(s) admitted, %2 refused at the limit, %3 result(s) staged on the draft")
             .arg(g_auto.admitted)
             .arg(g_auto.refused)
             .arg(staged));
}

void autoRun(Harness& h) {
    g_auto.mainToken = autoHead(h, "main");
    g_auto.mainVersions = autoVersions(h, "main");

    // Run policy: autonomous with a finite request limit.
    if (!openComposer(h, "open_composer") || !showComposerTabByLabel(h, "run_policy_tab", QStringLiteral("Run policy"))) return;
    auto* policy = h.studio()->findChild<gui::RunPolicyPanel*>(QStringLiteral("runPolicyPanel"));
    if (!policy) return h.error(QStringLiteral("run policy panel not created"));
    h.step("choose_autonomous", "click", true);
    auto* radio = policy->findChild<QRadioButton*>(QStringLiteral("policyAutonomous"));
    h.click(radio, QPoint(8, radio->height() / 2));
    if (radio->isChecked()) h.ok(QStringLiteral("Autonomous"));
    else h.error(QStringLiteral("Autonomous not chosen"));
    h.step("request_limit", "type", false);
    auto* maxRequests = policy->findChild<QSpinBox*>(QStringLiteral("policyMaxRequests"));
    h.click(maxRequests);
    h.chord(maxRequests, Qt::Key_A, Qt::ControlModifier);
    h.type(maxRequests, QString::number(kLimit));
    h.chord(maxRequests, Qt::Key_Tab);
    if (maxRequests->value() == kLimit) h.ok(QStringLiteral("at most %1 requests").arg(kLimit));
    else h.error(QStringLiteral("request limit is %1").arg(maxRequests->value()));
    h.step("apply_policy", "click", true);
    h.click(policy->findChild<QPushButton*>(QStringLiteral("policyApply")));
    h.ok(policy->findChild<QLabel*>(QStringLiteral("policyStatus")) ? policy->findChild<QLabel*>(QStringLiteral("policyStatus"))->text() : QString());
    checkMainUntouched(h, QStringLiteral("applying the policy"));

    // Start the run.
    if (!showComposerTabByLabel(h, "run_controls_tab", QStringLiteral("Run controls"))) return;
    auto* controls = h.studio()->findChild<gui::SessionControlsBar*>(QStringLiteral("sessionControlsBar"));
    if (!controls) return h.error(QStringLiteral("run controls not created"));
    h.step("start_run", "click", true);
    h.click(controls->findChild<QPushButton*>(QStringLiteral("sessionStart")));
    const QString started = controls->findChild<QLabel*>(QStringLiteral("sessionStatus")) ? controls->findChild<QLabel*>(QStringLiteral("sessionStatus"))->text() : QString();
    h.ok(started);
    const std::int64_t before = journalRequests(h);
    mockRun(h);
    checkMainUntouched(h, QStringLiteral("the MOCK agent's run"));
    const std::int64_t afterRun = journalRequests(h);

    // The person's promotion with the session's own control (Run controls > Promote draft..., MG-369 follow-up).
    const QString mainBefore = autoHead(h, "main");
    QString revBefore;
    if (auto hist = h.doc()->workspaceService()->history("main", 1); hist.ok() && !hist.value().empty())
        revBefore = QString::fromStdString(hist.value().front().record.id.str());
    h.step("promote_draft", "click", true);
    h.expectDialog([&h](QWidget* d) {
        h.step("confirm_promote", "dialog", true);
        auto* mb = qobject_cast<QMessageBox*>(d);
        auto* yes = mb ? qobject_cast<QPushButton*>(mb->button(QMessageBox::Yes)) : nullptr;
        if (yes) h.click(yes);
        else h.error(QStringLiteral("promotion confirmation without Yes"));
    });
    h.click(controls->findChild<QPushButton*>(QStringLiteral("sessionPromote")));
    h.ok(controls->statusText());
    (void)h.waitCommitted(5000);
    bool promoted = false;
    QString promotionEvidence;
    {
        auto& song = *h.doc()->workspaceService();
        auto snapMain = song.snapshot("main");
        auto snapDraft = song.snapshot(kAutoDraft);
        if (snapMain.ok() && snapDraft.ok()) {
            auto hist = song.history("main", 2);
            const bool parentOk = hist.ok() && hist.value().size() == 2 && QString::fromStdString(hist.value()[1].record.id.str()) == revBefore;
            const bool content = songJson(snapMain.value().envelope.score) == songJson(snapDraft.value().envelope.score);
            bool decision = false;
            if (auto rd = song.store().read(); rd.ok())
                if (auto ds = orch::sessionDecisions(*rd.value(), g_auto.session); ds.ok())
                    for (const auto& x : ds.value())
                        if (x.subject == orch::DecisionSubject::Promotion && x.actor == "user") decision = true;
            const bool shown = songJson(h.doc()->comp()) == songJson(snapMain.value().envelope.score);
            promoted = autoHead(h, "main") != mainBefore && parentOk && content && decision && autoVersions(h, "main") == g_auto.mainVersions + 1;
            promotionEvidence = QStringLiteral("main +%1 version by the person's promotion; previous main head is its parent: %2; main equals "
                                               "the draft: %3; promotion decision on the session: %4; studio shows it: %5")
                                    .arg(autoVersions(h, "main") - g_auto.mainVersions)
                                    .arg(parentOk ? QStringLiteral("yes") : QStringLiteral("no"))
                                    .arg(content ? QStringLiteral("yes") : QStringLiteral("no"))
                                    .arg(decision ? QStringLiteral("yes") : QStringLiteral("no"))
                                    .arg(shown ? QStringLiteral("yes") : QStringLiteral("no"));
            h.oracle(QStringLiteral("studio shows the promoted song"), shown);
        }
    }
    h.oracle(QStringLiteral("the person's promotion is the only change to main"), promoted, promotionEvidence);
    g_auto.checks << QStringLiteral("promotion: main +1 by the person");
    // From here main must keep the promoted version.
    g_auto.mainToken = autoHead(h, "main");
    g_auto.mainVersions = autoVersions(h, "main");

    // Cancel the run (with the studio's confirmation).
    h.step("cancel_run", "click", true);
    h.expectDialog([&h](QWidget* d) {
        h.step("confirm_cancel", "dialog", true);
        auto* mb = qobject_cast<QMessageBox*>(d);
        auto* yes = mb ? qobject_cast<QPushButton*>(mb->button(QMessageBox::Yes)) : nullptr;
        if (yes) h.click(yes);
        else h.error(QStringLiteral("cancel confirmation without Yes"));
    });
    h.click(controls->findChild<QPushButton*>(QStringLiteral("sessionCancel")));
    h.ok(controls->findChild<QLabel*>(QStringLiteral("sessionStatus")) ? controls->findChild<QLabel*>(QStringLiteral("sessionStatus"))->text() : QString());
    // The MOCK agent tries once more after the cancellation: it must be refused.
    h.step("mock_agent_after_cancel", "mock", false);
    {
        auto& song = *h.doc()->workspaceService();
        orch::SessionService sessions(song.store());
        ws::RequestJournal journal(song.store());
        orch::AutonomousMode autonomy(song, sessions, journal);
        const bool admitted = mockRequest(autonomy, journal, mgtest::taskId(sessions, g_auto.session, "bass@s03"), "bass@s03 after cancel");
        if (!admitted) h.ok(QStringLiteral("MOCK agent (scripted, no provider): request after the cancellation refused"));
        else h.error(QStringLiteral("a request was admitted after the cancellation"));
    }
    checkMainUntouched(h, QStringLiteral("cancelling the run"));
    const std::int64_t afterCancel = journalRequests(h);


    const bool budgetOk = before == 0 && afterRun == kLimit && afterCancel == afterRun && g_auto.admitted == kLimit && g_auto.refused == 2;
    const QString budgetEvidence = QStringLiteral("limit %1; request intents %2 after the run, %3 after the cancellation; %4")
                                       .arg(kLimit)
                                       .arg(afterRun)
                                       .arg(afterCancel)
                                       .arg(g_auto.requestLog.join(QStringLiteral(", ")));
    h.oracle(QStringLiteral("no request beyond the limit or after the cancellation"), budgetOk, budgetEvidence);
    h.acceptance(QStringLiteral("no_main_overwrite"), g_auto.mainOk && promoted ? QStringLiteral("met") : QStringLiteral("not_met"),
                 g_auto.checks.join(QStringLiteral("; ")) + QStringLiteral("; ") + promotionEvidence);
    h.acceptance(QStringLiteral("no_unapproved_provider_calls"), budgetOk ? QStringLiteral("met") : QStringLiteral("not_met"),
                 budgetEvidence + QStringLiteral("; no provider configured and no network object"));
}

}  // namespace

void registerAutonomousJourneys(std::vector<Journey>& out) {
    out.push_back({QStringLiteral("autonomous"), QStringLiteral("Autonomous draft"),
                   QStringLiteral("Autonomous run with a request limit (MOCK agent), the person's promotion of the draft, then cancellation"),
                   QStringLiteral("MG-557"), autoSetup, autoRun, Launch::Workspace});
}

}  // namespace mg::harness
