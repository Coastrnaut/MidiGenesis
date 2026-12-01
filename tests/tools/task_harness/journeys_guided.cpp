// MG-555 guided journey: the person approves the plan of a guided song session in the AI composer's Approvals tab,
// rejects one candidate, closes the studio, approves a candidate after reopening, is refused on a candidate that became
// stale and rejects it.
// The agent side is a scripted MOCK (session and candidate services of the product, no provider). Oracles: main changes
// only with the person's approvals; every decision is stored. Scripted automation of the real studio; not a usability
// result.
#include <QAbstractItemView>
#include <QPushButton>
#include <QTreeWidget>

#include "../../core_standalone/session_mode_fixture.h"
#include "approval_inbox_panel.h"
#include "journey_helpers.h"
#include "midigenesis/orchestration/guided_mode.h"

namespace mg::harness {

namespace {

struct GuidedState {
    ws::SessionId session;
    std::vector<std::string> candidates;  // record hashes in production order
    QStringList heads;                    // main head after each step (evidence)
    bool mainOk = true;
};
GuidedState g_guided;

QString mainHead(Harness& h) {
    auto* svc = h.doc() ? h.doc()->workspaceService() : nullptr;
    if (!svc) return {};
    auto snap = svc->snapshot("main");
    return snap.ok() ? QString::fromStdString(snap.value().token.str()) : QString();
}

// main must be unchanged (expectNew false) or exactly one version ahead with a different token (expectNew true).
void checkMain(Harness& h, const QString& before, int versionsBefore, bool expectNew, const QString& what) {
    const QString after = mainHead(h);
    auto* svc = h.doc()->workspaceService();
    int versions = -1;
    if (auto hist = svc->history("main", 1000); hist.ok()) versions = static_cast<int>(hist.value().size());
    const bool ok = expectNew ? (after != before && versions == versionsBefore + 1) : (after == before && versions == versionsBefore);
    g_guided.mainOk = g_guided.mainOk && ok;
    QString view;
    if (expectNew)  // observation only: does the studio's own song view follow an approval made in the Approvals tab?
        if (auto snap = svc->snapshot("main"); snap.ok())
            view = songJson(h.doc()->comp()) == songJson(snap.value().envelope.score) ? QStringLiteral(" (studio song view shows it)")
                                                                                     : QStringLiteral(" (studio song view still shows the earlier song)");
    g_guided.heads << QStringLiteral("%1: %2 version(s)%3").arg(what).arg(versions).arg(view);
    h.oracle(QStringLiteral("main %1 after %2").arg(expectNew ? QStringLiteral("advanced once") : QStringLiteral("unchanged"), what), ok,
             QStringLiteral("%1 -> %2 versions").arg(versionsBefore).arg(versions));
}

int mainVersions(Harness& h) {
    auto hist = h.doc()->workspaceService()->history("main", 1000);
    return hist.ok() ? static_cast<int>(hist.value().size()) : -1;
}

gui::ApprovalInboxPanel* inbox(Harness& h) {
    return h.studio()->findChild<gui::ApprovalInboxPanel*>(QStringLiteral("approvalInboxPanel"));
}

// Clicks the row of the first inbox item matching `pred` (what the person reads in the list).
bool selectItem(Harness& h, gui::ApprovalInboxPanel* panel, const std::function<bool(const orch::InboxItem&)>& pred, const QString& what) {
    auto* tree = panel->findChild<QTreeWidget*>(QStringLiteral("approvalInboxList"));
    const auto& items = panel->items();
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        if (!pred(items[static_cast<std::size_t>(i)])) continue;
        QTreeWidgetItem* row = tree->topLevelItem(i);
        tree->scrollToItem(row);  // the person scrolls the list to the row (not counted)
        Harness::settle();
        h.click(tree->viewport(), tree->visualItemRect(row).center());
        if (tree->currentItem() == row) {
            h.ok(QString::fromStdString(items[static_cast<std::size_t>(i)].title()));
            return true;
        }
        h.error(QStringLiteral("could not select %1").arg(what));
        return false;
    }
    h.error(QStringLiteral("%1 is not waiting in the Approvals tab (%2 items)").arg(what).arg(items.size()));
    return false;
}

void decide(Harness& h, gui::ApprovalInboxPanel* panel, bool approve, const QString& what) {
    const int before = panel->itemCount();
    h.click(panel->findChild<QPushButton*>(approve ? QStringLiteral("approvalInboxApprove") : QStringLiteral("approvalInboxReject")));
    if (panel->itemCount() == before - 1) h.ok(panel->statusText());
    else h.error(QStringLiteral("%1 not decided: %2").arg(what, panel->statusText()));
}

void guidedSetup(Harness& h) {
    g_guided = GuidedState{};
    h.doc()->setComposition(mgtest::modeSong(), QStringLiteral("song"));
    QString why;
    if (!h.doc()->flushAutosave(&why)) return h.setupFailed(QStringLiteral("song not stored: %1").arg(why));
    orch::SessionService sessions(h.doc()->workspaceService()->store());
    auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
    if (!sid.ok()) return h.setupFailed(QStringLiteral("guided session not created: %1").arg(QString::fromStdString(sid.error().message)));
    g_guided.session = sid.value();
}

// MOCK agent: song-wide tasks succeed, three bass tasks each store one candidate and wait for the person.
bool mockAgent(Harness& h) {
    h.step("mock_agent_candidates", "mock", false);
    auto& song = *h.doc()->workspaceService();
    orch::SessionService sessions(song.store());
    orch::GuidedMode guided(song, sessions);
    const mgtest::Mover gated = [&](const ws::TaskId& t, orch::TaskState from, std::uint32_t n, orch::TaskState to, const orch::TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "mock agent");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& k, orch::TaskState to, const orch::TaskActor& a) {
        return mgtest::moveTask(sessions, g_guided.session, k, to, a, gated);
    };
    for (const char* k : {"form@song", "harmony@song", "motif@song"})
        for (auto to : {orch::TaskState::Ready, orch::TaskState::Running, orch::TaskState::Succeeded})
            if (Status s = move(k, to, orch::TaskActor::systemActor()); !s.ok()) {
                h.error(QStringLiteral("MOCK agent could not finish %1: %2").arg(QString::fromLatin1(k), QString::fromStdString(s.error().message)));
                return false;
            }
    for (const char* k : {"bass@s01", "bass@s02", "bass@s03"}) {
        for (auto to : {orch::TaskState::Ready, orch::TaskState::Running})
            if (Status s = move(k, to, orch::TaskActor::systemActor()); !s.ok()) {
                h.error(QStringLiteral("MOCK agent could not start %1: %2").arg(QString::fromLatin1(k), QString::fromStdString(s.error().message)));
                return false;
            }
        auto c = mgtest::produceCandidate(song, sessions, g_guided.session, k, "main");
        if (!c.ok()) {
            h.error(QStringLiteral("MOCK agent candidate for %1 not stored: %2").arg(QString::fromLatin1(k), QString::fromStdString(c.error().message)));
            return false;
        }
        g_guided.candidates.push_back(c.value().recordHash);
        if (Status s = move(k, orch::TaskState::WaitingApproval, orch::TaskActor::agent("bass_specialist")); !s.ok()) {
            h.error(QStringLiteral("MOCK agent could not hand %1 to the person: %2").arg(QString::fromLatin1(k), QString::fromStdString(s.error().message)));
            return false;
        }
    }
    h.ok(QStringLiteral("MOCK agent (scripted, no provider): 3 song-wide tasks done, 3 bass candidates stored and waiting for the person"));
    return true;
}

bool isCandidate(const orch::InboxItem& i, const std::string& hash) { return i.kind == orch::InboxItemKind::Patch && i.candidate == hash; }

void guidedRun(Harness& h) {
    // Plan approval.
    QString head = mainHead(h);
    int versions = mainVersions(h);
    if (!openComposer(h, "open_composer") || !showComposerTabByLabel(h, "approvals_tab", QStringLiteral("Approvals"))) return;
    gui::ApprovalInboxPanel* panel = inbox(h);
    if (!panel) {
        h.step("select_plan", "click", false);
        h.error(QStringLiteral("approval inbox not created"));
        return;
    }
    h.step("select_plan", "click", false);
    if (!selectItem(h, panel, [](const orch::InboxItem& i) { return i.kind == orch::InboxItemKind::Plan; }, QStringLiteral("the plan"))) return;
    h.step("approve_plan", "click", true);
    decide(h, panel, true, QStringLiteral("plan"));
    checkMain(h, head, versions, false, QStringLiteral("plan approval"));

    // MOCK agent work.
    if (!mockAgent(h)) return;
    checkMain(h, head, versions, false, QStringLiteral("MOCK agent candidates"));

    // Reject candidate 2 before closing.
    h.step("refresh", "click", false);
    h.click(panel->findChild<QPushButton*>(QStringLiteral("approvalInboxRefresh")));
    if (panel->itemCount() >= 3) h.ok(QStringLiteral("%1 item(s) waiting").arg(panel->itemCount()));
    else h.error(QStringLiteral("candidates not listed after Refresh (%1 items)").arg(panel->itemCount()));
    h.step("select_candidate_2", "click", false);
    if (!selectItem(h, panel, [](const orch::InboxItem& i) { return isCandidate(i, g_guided.candidates[1]); }, QStringLiteral("candidate 2"))) return;
    h.step("reject_candidate_2", "click", true);
    decide(h, panel, false, QStringLiteral("candidate 2"));
    checkMain(h, head, versions, false, QStringLiteral("rejecting candidate 2"));

    // Close and resume.
    h.step("quit", "keys", true);
    h.chord(h.studio(), Qt::Key_Q, Qt::ControlModifier);
    if (h.waitFor([&h] { return !h.studio()->isVisible(); }, 10000, QStringLiteral("the studio to close"))) h.ok(QStringLiteral("Ctrl+Q"));
    h.closeStudio();
    h.step("reopen", "launch", true);
    h.openStudio(true);
    if (h.doc() && h.doc()->attached()) h.ok(QStringLiteral("the same song workspace opened"));
    else {
        h.error(QStringLiteral("the song workspace did not open"));
        return;
    }
    h.oracle(QStringLiteral("main unchanged by closing and reopening"), mainHead(h) == head);
    if (!openComposer(h, "open_composer_again") || !showComposerTabByLabel(h, "approvals_tab_again", QStringLiteral("Approvals"))) return;
    panel = inbox(h);
    if (!panel) return h.error(QStringLiteral("approval inbox not created after reopening"));
    h.oracle(QStringLiteral("waiting candidates kept across the reopen"), panel->itemCount() == 2, QStringLiteral("%1 item(s) waiting").arg(panel->itemCount()));
    h.step("select_candidate_1", "click", false);
    if (!selectItem(h, panel, [](const orch::InboxItem& i) { return isCandidate(i, g_guided.candidates[0]); }, QStringLiteral("candidate 1"))) return;
    h.step("approve_candidate_1", "click", true);
    decide(h, panel, true, QStringLiteral("candidate 1"));
    checkMain(h, head, versions, true, QStringLiteral("approving candidate 1 after reopening"));
    head = mainHead(h);
    versions = mainVersions(h);
    // Candidate 3 was prepared against the earlier head: the inbox marks it stale and the studio refuses its approval.
    h.step("select_candidate_3", "click", false);
    if (!selectItem(h, panel, [](const orch::InboxItem& i) { return isCandidate(i, g_guided.candidates[2]); }, QStringLiteral("candidate 3"))) return;
    bool stale = false;
    for (const auto& i : panel->items())
        if (isCandidate(i, g_guided.candidates[2])) stale = i.stale;
    h.step("approve_stale_candidate_3", "click", true);
    const int waiting = panel->itemCount();
    h.click(panel->findChild<QPushButton*>(QStringLiteral("approvalInboxApprove")));
    if (stale && panel->itemCount() == waiting)
        h.refusedExpected(QStringLiteral("refused: the candidate is listed as STALE (base changed); the studio's reason is not shown (status now: %1)")
                              .arg(panel->statusText()));
    else h.error(QStringLiteral("stale candidate: stale %1, items %2 -> %3").arg(stale).arg(waiting).arg(panel->itemCount()));
    checkMain(h, head, versions, false, QStringLiteral("the refused stale approval"));
    h.step("reject_candidate_3", "click", true);
    decide(h, panel, false, QStringLiteral("candidate 3"));
    checkMain(h, head, versions, false, QStringLiteral("rejecting candidate 3"));

    // Decisions stored in the workspace (read after the reopen).
    QStringList got;
    if (auto rd = h.doc()->workspaceService()->store().read(); rd.ok())
        if (auto ds = orch::sessionDecisions(*rd.value(), g_guided.session); ds.ok())
            for (const auto& d : ds.value())
                got << QStringLiteral("%1:%2:%3").arg(QString::fromUtf8(orch::decisionSubjectName(d.subject).data()),
                                                      QString::fromUtf8(orch::decisionChoiceName(d.choice).data()), QString::fromStdString(d.actor));
    const QStringList want{QStringLiteral("plan:approve:user"), QStringLiteral("patch:reject:user"), QStringLiteral("patch:approve:user"),
                           QStringLiteral("patch:reject:user")};
    const bool saved = got == want;
    h.oracle(QStringLiteral("all decisions stored"), saved, got.join(QStringLiteral(", ")));
    h.oracle(QStringLiteral("main changed only with approvals"), g_guided.mainOk, g_guided.heads.join(QStringLiteral("; ")));
    h.acceptance(QStringLiteral("main_only_when_authorized"), g_guided.mainOk ? QStringLiteral("met") : QStringLiteral("not_met"),
                 g_guided.heads.join(QStringLiteral("; ")));
    h.acceptance(QStringLiteral("decisions_saved"), saved ? QStringLiteral("met") : QStringLiteral("not_met"),
                 QStringLiteral("after reopening: %1").arg(got.join(QStringLiteral(", "))));
}

}  // namespace

void registerGuidedJourneys(std::vector<Journey>& out) {
    out.push_back({QStringLiteral("guided"), QStringLiteral("Guided session"),
                   QStringLiteral("Approve the plan, reject a candidate, close, reopen, approve a candidate, meet a stale one and reject it (MOCK agent)"),
                   QStringLiteral("MG-555"), guidedSetup, guidedRun, Launch::Workspace});
}

}  // namespace mg::harness
