// MG-556 collaborative journey: the person approves the plan, chooses collaborative with the suggested milestones in
// the AI composer's Run policy tab, approves the first milestone after the agent finished it, lets the agent stage
// results on the draft, closes and reopens the studio and approves the second milestone, leaving the rest unapproved.
// The agent side is a scripted MOCK (session, candidate and collaborative services of the product, no provider).
// Oracles: main never changes; the draft and its staged results persist across the reopen. Scripted automation of the
// real studio; not a usability result.
#include <QPushButton>
#include <QRadioButton>

#include "../../core_standalone/session_mode_fixture.h"
#include "journey_helpers.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/orchestration/run_policy.h"
#include "run_policy_panel.h"

namespace mg::harness {

namespace {

constexpr const char* kDraft = "draft-1";

struct CollabState {
    ws::SessionId session;
    QString mainToken;
    int mainVersions = 0;
    int draftStart = 0;
    int staged = 0;
    bool mainOk = true;
    QStringList checks;
};
CollabState g_collab;

QString headOf(Harness& h, const char* branch) {
    auto snap = h.doc()->workspaceService()->snapshot(branch);
    return snap.ok() ? QString::fromStdString(snap.value().token.str()) : QString();
}

int versionsOf(Harness& h, const char* branch) {
    auto hist = h.doc()->workspaceService()->history(branch, 1000);
    return hist.ok() ? static_cast<int>(hist.value().size()) : -1;
}

void checkMainProtected(Harness& h, const QString& when) {
    const bool ok = headOf(h, "main") == g_collab.mainToken && versionsOf(h, "main") == g_collab.mainVersions;
    g_collab.mainOk = g_collab.mainOk && ok;
    g_collab.checks << QStringLiteral("%1: main %2").arg(when, ok ? QStringLiteral("unchanged") : QStringLiteral("CHANGED"));
    h.oracle(QStringLiteral("main unchanged after %1").arg(when), ok);
}

QStringList stagingsOf(Harness& h) {
    QStringList out;
    if (auto rd = h.doc()->workspaceService()->store().read(); rd.ok())
        if (auto st = orch::sessionStagings(*rd.value(), g_collab.session); st.ok())
            for (const auto& s : st.value())
                out << QStringLiteral("%1:%2:%3").arg(QString::fromStdString(s.task.str()), QString::fromStdString(s.candidate).left(12),
                                                      QString::fromStdString(s.revision.str()));
    return out;
}

void collabSetup(Harness& h) {
    g_collab = CollabState{};
    h.doc()->setComposition(mgtest::modeSong(), QStringLiteral("song"));
    QString why;
    if (!h.doc()->flushAutosave(&why)) return h.setupFailed(QStringLiteral("song not stored: %1").arg(why));
    auto& song = *h.doc()->workspaceService();
    if (!song.createBranch(kDraft, ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) return h.setupFailed(QStringLiteral("draft not created"));
    orch::SessionService sessions(song.store());
    auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, kDraft);
    if (!sid.ok()) return h.setupFailed(QStringLiteral("session not created: %1").arg(QString::fromStdString(sid.error().message)));
    g_collab.session = sid.value();
}

// MOCK agent for one milestone: bass tasks store a candidate and stage it on the draft; other tasks just succeed.
bool mockMilestone(Harness& h, const char* stepId, int index) {
    h.step(stepId, "mock", false);
    auto& song = *h.doc()->workspaceService();
    orch::SessionService sessions(song.store());
    orch::CollaborativeMode collab(song, sessions);
    orch::RunPolicyService policy(song, sessions);
    auto status = collab.status(g_collab.session);
    if (!status.ok() || static_cast<int>(status.value().milestones.size()) <= index) {
        h.error(QStringLiteral("MOCK agent: milestone %1 not defined").arg(index + 1));
        return false;
    }
    const orch::Milestone ms = status.value().milestones[static_cast<std::size_t>(index)].milestone;
    const mgtest::Mover gated = [&](const ws::TaskId& t, orch::TaskState from, std::uint32_t n, orch::TaskState to, const orch::TaskActor& a) -> Status {
        auto r = collab.transition(t, from, n, to, a, "mock agent");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    int staged = 0, done = 0, pitch = 43;
    for (const auto& k : ms.tasks) {
        for (auto to : {orch::TaskState::Ready, orch::TaskState::Running})
            if (Status s = mgtest::moveTask(sessions, g_collab.session, k, to, orch::TaskActor::systemActor(), gated); !s.ok()) {
                h.error(QStringLiteral("MOCK agent could not start %1: %2").arg(QString::fromStdString(k), QString::fromStdString(s.error().message)));
                return false;
            }
        if (k.rfind("bass@", 0) == 0) {
            auto c = mgtest::produceCandidate(song, sessions, g_collab.session, k, kDraft, pitch++);
            if (!c.ok()) {
                h.error(QStringLiteral("MOCK agent candidate for %1 not stored").arg(QString::fromStdString(k)));
                return false;
            }
            auto st = policy.stage(g_collab.session, c.value().recordHash);
            if (!st.ok() || st.value().outcome != orch::StagingOutcome::Staged) {
                h.error(QStringLiteral("MOCK agent result for %1 not staged on the draft (%2)")
                            .arg(QString::fromStdString(k), st.ok() ? QString::fromStdString(st.value().cause) : QString::fromStdString(st.error().message)));
                return false;
            }
            ++staged;
        } else {
            if (Status s = mgtest::moveTask(sessions, g_collab.session, k, orch::TaskState::Succeeded, orch::TaskActor::systemActor(), gated); !s.ok()) {
                h.error(QStringLiteral("MOCK agent could not finish %1: %2").arg(QString::fromStdString(k), QString::fromStdString(s.error().message)));
                return false;
            }
            ++done;
        }
    }
    g_collab.staged += staged;
    h.ok(QStringLiteral("MOCK agent (scripted, no provider): milestone '%1': %2 task(s) finished, %3 result(s) staged on the draft")
             .arg(QString::fromStdString(ms.name))
             .arg(done)
             .arg(staged));
    return true;
}

bool isMilestone(const orch::InboxItem& i, int index, const std::vector<std::string>& names) {
    return i.kind == orch::InboxItemKind::Milestone && index < static_cast<int>(names.size()) && i.milestone == names[static_cast<std::size_t>(index)];
}

std::vector<std::string> milestoneNames(Harness& h) {
    std::vector<std::string> out;
    auto& song = *h.doc()->workspaceService();
    orch::SessionService sessions(song.store());
    orch::CollaborativeMode collab(song, sessions);
    if (auto st = collab.status(g_collab.session); st.ok())
        for (const auto& m : st.value().milestones) out.push_back(m.milestone.name);
    return out;
}

void collabRun(Harness& h) {
    g_collab.mainToken = headOf(h, "main");
    g_collab.mainVersions = versionsOf(h, "main");
    g_collab.draftStart = versionsOf(h, kDraft);

    // Plan approval in the Approvals tab.
    if (!openComposer(h, "open_composer") || !showComposerTabByLabel(h, "approvals_tab", QStringLiteral("Approvals"))) return;
    gui::ApprovalInboxPanel* panel = inbox(h);
    h.step("select_plan", "click", false);
    if (!panel || !selectItem(h, panel, [](const orch::InboxItem& i) { return i.kind == orch::InboxItemKind::Plan; }, QStringLiteral("the plan"))) return;
    h.step("approve_plan", "click", true);
    decide(h, panel, true, QStringLiteral("plan"));
    checkMainProtected(h, QStringLiteral("plan approval"));

    // Run policy: collaborative with the suggested milestones.
    if (!showComposerTabByLabel(h, "run_policy_tab", QStringLiteral("Run policy"))) return;
    auto* policy = h.studio()->findChild<gui::RunPolicyPanel*>(QStringLiteral("runPolicyPanel"));
    if (!policy) return h.error(QStringLiteral("run policy panel not created"));
    h.step("choose_collaborative", "click", true);
    auto* collabRadio = policy->findChild<QRadioButton*>(QStringLiteral("policyCollaborative"));
    h.click(collabRadio, QPoint(8, collabRadio->height() / 2));
    if (collabRadio->isChecked()) h.ok(QStringLiteral("Collaborative"));
    else h.error(QStringLiteral("Collaborative not chosen"));
    h.step("suggest_milestones", "click", true);
    h.click(policy->findChild<QPushButton*>(QStringLiteral("policySuggestMilestones")));
    h.ok();
    h.step("apply_policy", "click", true);
    h.click(policy->findChild<QPushButton*>(QStringLiteral("policyApply")));
    const std::vector<std::string> names = milestoneNames(h);
    if (names.size() >= 3) h.ok(QStringLiteral("%1 milestones applied").arg(names.size()));
    else {
        h.error(QStringLiteral("milestones not applied (%1)").arg(names.size()));
        return;
    }
    checkMainProtected(h, QStringLiteral("applying the policy"));

    // Milestone 1: MOCK agent, then the person approves it.
    if (!mockMilestone(h, "mock_agent_milestone_1", 0)) return;
    checkMainProtected(h, QStringLiteral("MOCK agent milestone 1"));
    if (!showComposerTabByLabel(h, "approvals_tab_review", QStringLiteral("Approvals"))) return;
    h.step("refresh", "click", false);
    h.click(panel->findChild<QPushButton*>(QStringLiteral("approvalInboxRefresh")));
    h.ok(QStringLiteral("%1 item(s) waiting").arg(panel->itemCount()));
    h.step("select_milestone_1", "click", false);
    if (!selectItem(h, panel, [&names](const orch::InboxItem& i) { return isMilestone(i, 0, names); }, QStringLiteral("milestone 1"))) return;
    h.step("approve_milestone_1", "click", true);
    decide(h, panel, true, QStringLiteral("milestone 1"));
    checkMainProtected(h, QStringLiteral("approving milestone 1"));

    // Milestone 2: the MOCK agent stages results on the draft.
    if (!mockMilestone(h, "mock_agent_milestone_2", 1)) return;
    checkMainProtected(h, QStringLiteral("MOCK agent milestone 2"));
    const QString draftBefore = headOf(h, kDraft);
    const QStringList stagedBefore = stagingsOf(h);
    const int draftVersionsBefore = versionsOf(h, kDraft);

    // Close and resume.
    h.step("quit", "keys", true);
    h.chord(h.studio(), Qt::Key_Q, Qt::ControlModifier);
    if (h.waitFor([&h] { return !h.studio()->isVisible(); }, 10000, QStringLiteral("the studio to close"))) h.ok(QStringLiteral("Ctrl+Q"));
    h.closeStudio();
    h.step("reopen", "launch", true);
    h.openStudio(true);
    if (!h.doc() || !h.doc()->attached()) return h.error(QStringLiteral("the song workspace did not open"));
    h.ok(QStringLiteral("the same song workspace opened"));
    const QString draftAfter = headOf(h, kDraft);
    const QStringList stagedAfter = stagingsOf(h);
    const bool persists = !draftBefore.isEmpty() && draftAfter == draftBefore && stagedAfter == stagedBefore &&
                          draftVersionsBefore == g_collab.draftStart + g_collab.staged && versionsOf(h, kDraft) == draftVersionsBefore &&
                          g_collab.staged > 0;
    const QString persistEvidence = QStringLiteral("draft %1 versions (start %2 + %3 staged); head identical after reopening: %4; staged results identical: %5 (%6)")
                                        .arg(draftVersionsBefore)
                                        .arg(g_collab.draftStart)
                                        .arg(g_collab.staged)
                                        .arg(draftAfter == draftBefore ? QStringLiteral("yes") : QStringLiteral("no"))
                                        .arg(stagedAfter == stagedBefore ? QStringLiteral("yes") : QStringLiteral("no"))
                                        .arg(stagedAfter.size());
    h.oracle(QStringLiteral("draft and staged results persist across the reopen"), persists, persistEvidence);
    checkMainProtected(h, QStringLiteral("closing and reopening"));

    // Partial approval: milestone 2 approved, the rest left open.
    if (!openComposer(h, "open_composer_again") || !showComposerTabByLabel(h, "approvals_tab_again", QStringLiteral("Approvals"))) return;
    panel = inbox(h);
    if (!panel) return h.error(QStringLiteral("approval inbox not created after reopening"));
    h.step("select_milestone_2", "click", false);
    if (!selectItem(h, panel, [&names](const orch::InboxItem& i) { return isMilestone(i, 1, names); }, QStringLiteral("milestone 2"))) return;
    h.step("approve_milestone_2", "click", true);
    decide(h, panel, true, QStringLiteral("milestone 2"));
    checkMainProtected(h, QStringLiteral("approving milestone 2"));
    int approved = 0;
    {
        auto& song = *h.doc()->workspaceService();
        orch::SessionService sessions(song.store());
        orch::CollaborativeMode collab(song, sessions);
        if (auto st = collab.status(g_collab.session); st.ok())
            for (const auto& m : st.value().milestones) approved += m.state == orch::MilestoneState::Approved ? 1 : 0;
    }
    h.oracle(QStringLiteral("partial approval: two milestones approved, the rest open"), approved == 2 && names.size() > 2,
             QStringLiteral("%1 of %2 milestones approved").arg(approved).arg(names.size()));
    h.acceptance(QStringLiteral("draft_persists"), persists ? QStringLiteral("met") : QStringLiteral("not_met"), persistEvidence);
    h.acceptance(QStringLiteral("main_protected"), g_collab.mainOk ? QStringLiteral("met") : QStringLiteral("not_met"),
                 g_collab.checks.join(QStringLiteral("; ")));
}

}  // namespace

void registerCollaborativeJourneys(std::vector<Journey>& out) {
    out.push_back({QStringLiteral("collaborative"), QStringLiteral("Collaborative session"),
                   QStringLiteral("Approve the plan and milestones one by one while the MOCK agent stages work on the draft; close and reopen"),
                   QStringLiteral("MG-556"), collabSetup, collabRun, Launch::Workspace});
}

}  // namespace mg::harness
