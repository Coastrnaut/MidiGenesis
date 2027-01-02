// MG-454 approval inbox panel (offscreen): spoken names; rows read as text (stage, kind, region, role, source, state)
// without relying on colour; Approve, Reject and Compare work from the keyboard (Alt mnemonics and Space) on the
// selected row; decisions are durable (a new panel over the same store shows the remaining items) and only the
// remaining items are listed; compare shows the patch differences and stores nothing.
#include "mg_test_main.h"
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QTimer>
#include <functional>
#include <optional>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTreeWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "approval_inbox_panel.h"
#include "document.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/timeline/cues.h"

#include <map>
#include <string>

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

// MG-2468: a guided session whose task bass@s01 waits approval with one scripted mock candidate (pitch 43).
struct GuidedWorld {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<ws::DocumentBridge> person;
    std::optional<SessionService> sessions;
    std::optional<GuidedMode> guided;
    ws::SessionId sid;
    StoredCandidate cand;
    bool ok = false;
    GuidedWorld() {
        song.emplace(ws::WorkspaceService::create(store, "inbox edit", ids).take());
        person.emplace(ws::DocumentBridge::attach(*song).take());
        if (!person->edit(mgtest::modeSong(), "seed").ok()) return;
        sessions.emplace(store, ids, mgtest::StepClock{});
        guided.emplace(*song, *sessions, ids, mgtest::StepClock{});
        sid = mgtest::createModeSession(*sessions, ws::SessionMode::Guided, "main").take();
        if (!guided->decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok()) return;
        const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = guided->transition(t, from, n, to, a, "check");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(*sessions, sid, key, to, a, gated).ok(); };
        for (const char* k : {"form@song", "harmony@song", "motif@song"})
            for (TaskState to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded})
                if (!move(k, to, TaskActor::systemActor())) return;
        if (!move("bass@s01", TaskState::Ready, TaskActor::systemActor()) || !move("bass@s01", TaskState::Running, TaskActor::agent("bass_specialist")))
            return;
        auto c = mgtest::produceCandidate(*song, *sessions, sid, "bass@s01", "main", 43);
        if (!c.ok()) return;
        cand = c.value();
        ok = move("bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist"));
    }
    TaskState bassState() { return sessions->load(sid).value().task("bass@s01")->state; }
};

// Runs `step` on the modal dialog as soon as it is shown (inside its exec loop).
void onModal(const std::function<void(QDialog*)>& step, int tries = 200) {
    QTimer::singleShot(10, [step, tries] {
        auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (d) step(d);
        else if (tries > 0) onModal(step, tries - 1);
    });
}

int rowOf(const ApprovalInboxPanel& p, const std::string& candidate) {
    for (std::size_t k = 0; k < p.items().size(); ++k)
        if (p.items()[k].candidate == candidate) return static_cast<int>(k);
    return -1;
}
}  // namespace

class TestApprovalInboxPanel : public QObject {
    Q_OBJECT
private slots:
    void decideAndCompareByKeyboard() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "inbox", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();

        ApprovalInboxPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));  // mnemonics (Alt+A, Alt+C) need the active window
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.itemCount(), 1);
        QVERIFY(panel.rowTexts().front().contains("Plan"));

        // Approve the plan with Alt+A.
        panel.findChild<QTreeWidget*>("approvalInboxList")->setFocus();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_A, Qt::AltModifier);
        QVERIFY2(panel.itemCount() == 0, qPrintable(panel.statusText()));
        QVERIFY(panel.statusText().contains("Approved"));

        const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = guided.transition(t, from, n, to, a, "check");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
        for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
            QVERIFY(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
            QVERIFY(move(k, TaskState::Running, TaskActor::systemActor()).ok());
            QVERIFY(move(k, TaskState::Succeeded, TaskActor::systemActor()).ok());
        }
        QVERIFY(move("bass@s01", TaskState::Ready, TaskActor::systemActor()).ok());
        QVERIFY(move("bass@s01", TaskState::Running, TaskActor::agent("bass_specialist")).ok());
        auto a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43);
        auto b = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45);
        QVERIFY(a.ok() && b.ok());
        QVERIFY(move("bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
        panel.findChild<QPushButton*>("approvalInboxRefresh")->click();
        QCOMPARE(panel.itemCount(), 2);
        const auto rows = panel.rowTexts();
        QVERIFY(rows[0].contains("bass_specialist") && rows[0].contains("bars 1-4") && rows[0].contains("scripted test result (mock)"));

        // Compare with the other candidate (Alt+C): exact differences, nothing stored.
        const std::size_t before = events(store);
        QVERIFY(panel.selectRow(0));
        auto* with = panel.findChild<QComboBox*>("approvalInboxCompareWith");
        with->setCurrentIndex(1);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_C, Qt::AltModifier);
        QVERIFY(panel.compareText().contains("only A") && panel.compareText().contains("only B"));
        QCOMPARE(events(store), before);

        // Reject the second candidate with a reason, approve the first.
        QVERIFY(panel.selectRow(1));
        panel.findChild<QLineEdit*>("approvalInboxRationale")->setText("too high");
        auto* reject = panel.findChild<QPushButton*>("approvalInboxReject");
        reject->setFocus();
        QTest::keyClick(reject, Qt::Key_Space);
        QVERIFY(panel.statusText().contains("Rejected"));
        // Rejecting moved the task: nothing remains waiting.
        QCOMPARE(panel.itemCount(), 0);
        auto rd = store.read().take();
        auto ds = sessionDecisions(*rd, sid).take();
        QCOMPARE(ds.size(), std::size_t(2));
        QCOMPARE(ds.back().rationale, std::string("too high"));
        rd.reset();

        // A new panel over the same store (reopen) shows the same state.
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        SessionService again(store, ids, mgtest::StepClock{});
        ApprovalInboxPanel second(reopened, again);
        QCOMPARE(second.itemCount(), 0);
        QVERIFY(second.statusText().contains("Nothing is waiting"));
    }

    // MG-1456 (CAP-0135) gui.approval_inbox.recovered_separate: after a restart, the stored candidate of an interrupted
    // task is listed apart from the held drafts with its task and source, is never approved by itself, and becomes a
    // draft branch only on the person's promotion (Alt+O). Scripted fixtures only.
    void recoveredSeparate() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "inbox", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        ApprovalInboxPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        QVERIFY(panel.selectRow(0) && panel.approveSelected());  // the plan
        const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = guided.transition(t, from, n, to, a, "check");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
        for (const char* k : {"form@song", "harmony@song", "motif@song"})
            for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) QVERIFY(move(k, to, TaskActor::systemActor()).ok());
        // bass@s02: a held draft (waiting approval); bass@s01: running with a stored candidate when the app stops.
        for (const char* k : {"bass@s02", "bass@s01"}) {
            QVERIFY(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
            QVERIFY(move(k, TaskState::Running, TaskActor::systemActor()).ok());
        }
        const auto held = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 47).take();
        QVERIFY(move("bass@s02", TaskState::WaitingApproval, TaskActor::systemActor()).ok());
        const auto left = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        auto rec = sessions.recoverAfterRestart(sid);
        QVERIFY(rec.ok() && !rec.value().moved.empty());

        panel.refresh();
        QCOMPARE(panel.itemCount(), 1);
        QCOMPARE(panel.items().front().candidate, held.recordHash);
        QCOMPARE(panel.recoveredCount(), 1);
        const auto& r0 = panel.recovered().front();
        QCOMPARE(r0.candidate, left.recordHash);
        QCOMPARE(r0.taskKey, std::string("bass@s01"));
        QCOMPARE(r0.role, left.record.provenance.role);
        QCOMPARE(r0.providerProfile, left.record.provenance.providerProfile);
        QVERIFY(panel.recoveredTexts().front().contains("RECOVERED") && panel.recoveredTexts().front().contains("bass@s01"));
        for (const auto& i : panel.items()) QVERIFY(i.candidate != left.recordHash);  // never among the held drafts
        // Reading again changes nothing and approves nothing.
        const std::size_t before = events(store);
        const auto mainHead = song.snapshot("main").value().revision.id;
        panel.refresh();
        QCOMPARE(events(store), before);
        QCOMPARE(panel.recoveredCount(), 1);
        QCOMPARE(song.snapshot("main").value().revision.id, mainHead);
        // Agents may not promote; Approve does not touch the recovered list.
        ApprovalInboxActions actions(song, sessions);
        QCOMPARE(actions.promoteRecovered(r0, TaskActor::agent("bass_specialist")).error().code, std::string("orch.inbox.not_permitted"));
        QCOMPARE(actions.promoteRecovered(panel.items().front(), TaskActor::user()).error().code, std::string("orch.inbox.not_recovered"));
        QCOMPARE(events(store), before);

        // The person promotes it (Alt+O): a draft branch at the candidate's version; nothing else changes.
        QVERIFY(panel.selectRecovered(0));
        auto* promote = panel.findChild<QPushButton*>("approvalInboxPromote");
        QVERIFY(promote->isEnabled());
        QTest::keyClick(panel.findChild<QTreeWidget*>("approvalInboxRecovered"), Qt::Key_O, Qt::AltModifier);
        QVERIFY2(panel.statusText().startsWith("Promoted"), qPrintable(panel.statusText()));
        auto branch = song.snapshot("recovered/bass@s01");
        QVERIFY(branch.ok());
        QCOMPARE(branch.value().revision.id, left.record.candidateRevision);
        QCOMPARE(song.snapshot("main").value().revision.id, mainHead);
        QCOMPARE(panel.recoveredCount(), 1);  // still undecided
        auto view = sessions.load(sid).take();
        for (const auto& t : view.tasks)
            if (t.key == "bass@s01") QVERIFY(t.state == TaskState::Interrupted || t.state == TaskState::Uncertain);
        // A second promotion names the next free branch.
        QVERIFY(panel.selectRecovered(0) && panel.promoteRecoveredSelected());
        QVERIFY(song.snapshot("recovered/bass@s01-2").ok());
    }

    // MG-1454 (CAP-0133 part 4) gui.approval_inbox.replacement_preview: approving one candidate makes its siblings stale.
    // A disjoint sibling gets a replacement on the new version (Alt+P) and the original stays listed as stale, replaced;
    // a sibling that writes the same bar is refused with the overlap; the replacement approves into a song with both changes; a
    // sibling whose track was locked afterwards is refused with the lock. Plans and agents are refused. Scripted fixtures only.
    void replacementPreview() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "inbox", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        ApprovalInboxPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        QVERIFY(panel.selectRow(0));
        QVERIFY(!panel.findChild<QPushButton*>("approvalInboxReplace")->isEnabled());  // a plan has nothing to replace
        ApprovalInboxActions actions(song, sessions);
        QCOMPARE(actions.previewReplacement(panel.items().front(), TaskActor::user()).error().code, std::string("orch.inbox.not_stale"));
        QVERIFY(panel.approveSelected());
        const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = guided.transition(t, from, n, to, a, "check");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
        for (const char* k : {"form@song", "harmony@song", "motif@song"})
            for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) QVERIFY(move(k, to, TaskActor::systemActor()).ok());
        // bass@s01 and rhythm@s01 both write the Bass in bar 1; bass@s02 writes it in bar 5, rhythm@s03 in bar 13.
        std::map<std::string, std::string> cand;
        int pitch = 43;
        for (const char* k : {"bass@s01", "bass@s02", "rhythm@s01", "rhythm@s03"}) {
            QVERIFY(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
            QVERIFY(move(k, TaskState::Running, TaskActor::systemActor()).ok());
            auto c = mgtest::produceCandidate(song, sessions, sid, k, "main", pitch++);
            QVERIFY2(c.ok(), k);
            cand[k] = c.value().recordHash;
            QVERIFY(move(k, TaskState::WaitingApproval, TaskActor::systemActor()).ok());
        }
        panel.refresh();
        QCOMPARE(panel.itemCount(), 4);
        auto rowOf = [&](const std::string& c) {
            for (int r = 0; r < panel.itemCount(); ++r)
                if (panel.items()[static_cast<std::size_t>(r)].candidate == c) return r;
            return -1;
        };
        QVERIFY(panel.selectRow(rowOf(cand["bass@s01"])) && panel.approveSelected());
        QCOMPARE(panel.itemCount(), 3);
        for (const auto& i : panel.items()) QVERIFY(i.stale);
        auto* replace = panel.findChild<QPushButton*>("approvalInboxReplace");

        // Disjoint sibling: Alt+P offers a replacement on the new version.
        const std::size_t before = events(store);
        QVERIFY(panel.selectRow(rowOf(cand["bass@s02"])));
        QVERIFY(replace->isEnabled());
        QTest::keyClick(panel.findChild<QTreeWidget*>("approvalInboxList"), Qt::Key_P, Qt::AltModifier);
        QVERIFY2(panel.lastReplacement() && panel.lastReplacement()->kind == ReplacementKind::Offered, qPrintable(panel.statusText()));
        const std::string repl = panel.lastReplacement()->replacement;
        QVERIFY(panel.statusText().startsWith("Replacement ready"));
        QCOMPARE(panel.itemCount(), 4);
        const int orig = rowOf(cand["bass@s02"]);
        QVERIFY(orig >= 0);  // the stale original is not dropped
        QVERIFY(panel.rowTexts()[orig].contains("STALE") && panel.rowTexts()[orig].contains("Replaced by " + QString::fromStdString(repl.substr(0, 12))));
        const int rrow = rowOf(repl);
        QVERIFY(rrow >= 0 && !panel.items()[static_cast<std::size_t>(rrow)].stale);
        // MG-5345: each row's state begins with the words that the colour check holds for it.
        std::map<std::string, QString> words;
        for (const auto& s : mg::tl::cueCatalog(mg::roll::TrackPalette::builtin(), mg::roll::Theme::Light))
            if (s.surface == "approvals.status") words[s.state] = QString::fromStdString(s.text);
        QCOMPARE(words.size(), std::size_t(2));
        for (int r = 0; r < panel.itemCount(); ++r) {
            const QString shown = panel.findChild<QTreeWidget*>("approvalInboxList")->topLevelItem(r)->text(5);
            const QString expected = words[panel.items()[static_cast<std::size_t>(r)].stale ? "stale" : "waiting"];
            QVERIFY2(!expected.isEmpty() && shown.startsWith(expected), qPrintable(shown));
        }
        QVERIFY(panel.rowTexts()[rrow].contains("Replaces " + QString::fromStdString(cand["bass@s02"].substr(0, 12))));
        const auto replaced = loadCandidate(song, repl);
        const auto original = loadCandidate(song, cand["bass@s02"]);
        QVERIFY(replaced.ok() && original.ok());
        QCOMPARE(replaced.value().record.resultHash, original.value().record.resultHash);  // the same note change
        QCOMPARE(replaced.value().record.baseRevision, song.snapshot("main").value().revision.id);
        // Asking again returns the recorded replacement and stores nothing new.
        const std::size_t afterFirst = events(store);
        QVERIFY(afterFirst > before);
        auto again = actions.previewReplacement(panel.items()[static_cast<std::size_t>(orig)], TaskActor::user());
        QVERIFY(again.ok() && again.value().kind == ReplacementKind::Offered && again.value().replacement == repl);
        QCOMPARE(events(store), afterFirst);
        // Agents may not ask.
        QCOMPARE(actions.previewReplacement(panel.items()[static_cast<std::size_t>(orig)], TaskActor::agent("bass_specialist")).error().code,
                 std::string("orch.inbox.not_permitted"));

        // Overlapping sibling (writes the Bass in bar 1, as the approval did): refused with the overlap, nothing replaced.
        QVERIFY(panel.selectRow(rowOf(cand["rhythm@s01"])));
        QVERIFY(!panel.previewReplacementSelected());
        QVERIFY(panel.lastReplacement() && panel.lastReplacement()->kind == ReplacementKind::Refused);
        QVERIFY2(panel.lastReplacement()->reasonText().find("write Bass@") != std::string::npos, panel.lastReplacement()->reasonText().c_str());
        QVERIFY2(panel.statusText().startsWith("Not done: no replacement"), qPrintable(panel.statusText()));
        QCOMPARE(panel.itemCount(), 4);
        QVERIFY(rowOf(cand["rhythm@s01"]) >= 0 && panel.items()[static_cast<std::size_t>(rowOf(cand["rhythm@s01"]))].replacedBy.empty());

        // The replacement is approvable: the song then holds both changes.
        QVERIFY(panel.selectRow(rowOf(repl)) && panel.approveSelected());
        {
            int bar1 = 0, bar5 = 0;
            for (const auto& t : song.snapshot("main").value().envelope.score.tracks)
                if (t.name == "Bass")
                    for (const auto& n : t.notes) {
                        if (n.pitch == 43 && n.start == mgtest::kModeBar / 2) ++bar1;
                        if (n.pitch == 44 && n.start == 4 * mgtest::kModeBar + mgtest::kModeBar / 2) ++bar5;
                    }
            QCOMPARE(bar1, 1);
            QCOMPARE(bar5, 1);
        }

        // The person locks the Bass track: the remaining disjoint sibling is refused with the lock.
        {
            auto head = song.snapshot("main").take();
            ws::ChangeRequest q;
            q.branch = "main";
            q.baseToken = head.token.str();
            q.proposed = head.envelope;
            for (auto& t : q.proposed.score.tracks)
                if (t.name == "Bass") t.locked = true;
            q.proposed.locks = lockSummaryOf(q.proposed.score);
            q.kind = ws::ChangeKind::LockChange;
            q.reason = "keep the bass";
            QVERIFY(song.commit(q, ws::Actor::user()).ok());
        }
        panel.refresh();
        QVERIFY(panel.selectRow(rowOf(cand["rhythm@s03"])));
        QVERIFY(!panel.previewReplacementSelected());
        QVERIFY(panel.lastReplacement() && panel.lastReplacement()->kind == ReplacementKind::Refused);
        QVERIFY2(panel.lastReplacement()->reasonText().find("lock") != std::string::npos, panel.lastReplacement()->reasonText().c_str());
        QVERIFY(rowOf(cand["rhythm@s03"]) >= 0);
    }

    // Follow-up F4 (MG-555 journey): a refused approval keeps its reason visible after the list is read again (a
    // programmatic refresh), until the person acts (Refresh, another decision or a comparison).
    // MG-4132 FR-007: an approval writes the song, so the person's pending edits are stored first; when they cannot be,
    // nothing is decided and the panel says why. Reject writes no song and does not wait for them.
    void approvalStoresPendingEditsFirst() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "inbox", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        (void)sid;
        ApprovalInboxPanel panel(song, sessions);
        QCOMPARE(panel.itemCount(), 1);
        panel.setBeforeWrite([] { return QStringLiteral("Your latest edits could not be saved yet; save them first."); });
        QVERIFY(panel.selectRow(0));
        QVERIFY(!panel.approveSelected());
        QCOMPARE(panel.statusText(), QStringLiteral("Your latest edits could not be saved yet; save them first. Nothing was decided."));
        QCOMPARE(panel.itemCount(), 1);
        int stored = 0;
        panel.setBeforeWrite([&stored] {
            ++stored;
            return QString();
        });
        QVERIFY(panel.selectRow(0) && panel.approveSelected());
        QCOMPARE(stored, 1);
        QCOMPARE(panel.itemCount(), 0);
    }

    // MG-4967: a waiting candidate for bar 5 was made for the verse. When the chorus stands there now, no replacement is made and the panel says
    // why; when the verse only got another name, the replacement is made.
    void noReplacementUnderAnotherSection() {
        for (const bool swapped : {true, false}) {
            ws::MemoryWorkspaceStore store;
            ws::IdGenerator ids;
            auto song = ws::WorkspaceService::create(store, "inbox", ids).take();
            auto person = ws::DocumentBridge::attach(song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            SessionService sessions(store, ids, mgtest::StepClock{});
            GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
            const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
            ApprovalInboxPanel panel(song, sessions);
            QVERIFY(panel.selectRow(0) && panel.approveSelected());  // the plan
            const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
                auto r = guided.transition(t, from, n, to, a, "check");
                if (!r.ok()) return r.error();
                return okStatus();
            };
            auto move = [&](const std::string& key, TaskState to) { return mgtest::moveTask(sessions, sid, key, to, TaskActor::systemActor(), gated); };
            for (const char* k : {"form@song", "harmony@song", "motif@song"})
                for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) QVERIFY(move(k, to).ok());
            QVERIFY(move("bass@s02", TaskState::Ready).ok());
            QVERIFY(move("bass@s02", TaskState::Running).ok());
            const auto made = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main");
            QVERIFY(made.ok());
            QVERIFY(move("bass@s02", TaskState::WaitingApproval).ok());

            Composition c = song.snapshot("main").value().envelope.score;
            if (swapped) {
                std::swap(c.sections[1], c.sections[2]);
                c.sections[1].startBar = 4;
                c.sections[2].startBar = 12;
            } else {
                c.sections[1].label = "Strophe";
            }
            auto head = song.snapshot("main").take();
            ws::ChangeRequest q{"main", head.token.str(), head.envelope, ws::ChangeKind::ManualEdit, "sections", "song", {}};
            q.proposed.score = c;
            QVERIFY(song.commit(q, ws::Actor::user()).ok());
            panel.refresh();
            QCOMPARE(panel.itemCount(), 1);
            QVERIFY(panel.items().front().stale && panel.selectRow(0));
            QCOMPARE(panel.previewReplacementSelected(), !swapped);
            QVERIFY(panel.lastReplacement());
            if (!swapped) {
                QVERIFY(panel.lastReplacement()->kind == ReplacementKind::Offered);
                continue;
            }
            QVERIFY(panel.lastReplacement()->kind == ReplacementKind::Refused);
            QVERIFY2(panel.statusText().startsWith("Not done: no replacement") && panel.statusText().contains("sections bar 5: was verse, is chorus"),
                     qPrintable(panel.statusText()));
            QCOMPARE(panel.itemCount(), 1);  // the candidate still waits
            QCOMPARE(panel.items().front().candidate, made.value().recordHash);
            QVERIFY(panel.items().front().replacedBy.empty());
        }
    }

    void refusalReasonStaysUntilThePersonActs() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "inbox", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        ApprovalInboxPanel panel(song, sessions);
        QVERIFY(panel.selectRow(0) && panel.approveSelected());  // the plan
        const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = guided.transition(t, from, n, to, a, "check");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
        for (const char* k : {"form@song", "harmony@song", "motif@song"})
            for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) QVERIFY(move(k, to, TaskActor::systemActor()).ok());
        for (const char* k : {"bass@s01", "bass@s02"}) {
            QVERIFY(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
            QVERIFY(move(k, TaskState::Running, TaskActor::systemActor()).ok());
            QVERIFY(mgtest::produceCandidate(song, sessions, sid, k, "main").ok());
            QVERIFY(move(k, TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
        }
        panel.refresh();
        QCOMPARE(panel.itemCount(), 2);
        QVERIFY(panel.selectRow(0) && panel.approveSelected());  // main moves: the other candidate's base is stale
        QCOMPARE(panel.itemCount(), 1);
        QVERIFY(panel.selectRow(0));
        QVERIFY(!panel.approveSelected());
        const QString refused = panel.statusText();
        QVERIFY2(refused.startsWith("Not done:"), qPrintable(refused));
        QVERIFY2(refused.contains("waiting for your decision"), qPrintable(refused));  // the list was read again
        // A later read of the list (no person action) keeps the reason.
        panel.refresh();
        QVERIFY2(panel.statusText().startsWith("Not done:"), qPrintable(panel.statusText()));
        QVERIFY(!panel.lastRefusal().isEmpty());
        // The person presses Refresh: the reason is cleared and the list is read again.
        panel.findChild<QPushButton*>("approvalInboxRefresh")->click();
        QVERIFY(panel.lastRefusal().isEmpty());
        QVERIFY(!panel.statusText().startsWith("Not done:"));
        // The person rejects the stale candidate: that decision replaces the reason.
        QVERIFY(panel.selectRow(0) && !panel.approveSelected());
        QVERIFY(panel.rejectSelected());
        QVERIFY(panel.lastRefusal().isEmpty() && panel.statusText().contains("Rejected"));
    }

    // MG-3013 (AC-1, backlog.cap_3013.ac01_inbox_role_cells): a staged change whose role was not recorded and a
    // collaborative milestone both show a role cell, "role not recorded" and "person", in the row and its spoken text
    // (planted: an empty role cell fails here).
    // MG-2468 (AC-2, backlog.r8_195.ac02): in a guided session every candidate row shows its offline analysis after a
    // refresh, without a click; a collaborative session's rows gain none; a damaged candidate's row says why and cannot be
    // approved. Planted fault PF-2 (analysis only on request): the row carries no "Analysis:" line and this fails.
    void autoAnalysis() {
        GuidedWorld w;
        QVERIFY(w.ok);
        // A damaged candidate of the same task: its record names a patch blob that was never stored.
        {
            CandidateRecord bad = w.cand.record;
            bad.patchHash = std::string(64, 'a');
            bad.resultHash = std::string(64, 'b');
            const std::string bytes = candidateRecordToJson(bad).dump();
            Json payload = Json::object();
            payload["schema"] = Json(kCandidateEventSchema);
            payload["record"] = Json(ws::contentHash(ws::BlobKind::Candidate, bytes));
            payload["candidateRevision"] = Json(bad.candidateRevision.str());
            payload["resultHash"] = Json(bad.resultHash);
            auto tx = w.store.write().take();
            QVERIFY(tx->writeBlobs().put(ws::BlobKind::Candidate, bytes).ok());
            QVERIFY(tx->appendEvent(ws::EventRecord{w.ids.next<ws::IdKind::Event>().take(), kCandidateStoredEvent, bad.task.str(), payload.dump(),
                                                    ws::UtcTime{1700000200000}}).ok());
            QVERIFY(tx->commit().ok());
        }
        const std::size_t before = events(w.store);
        ApprovalInboxPanel panel(*w.song, *w.sessions);
        QCOMPARE(panel.itemCount(), 2);
        bool good = false, damaged = false;
        for (int r = 0; r < panel.itemCount(); ++r) {
            const QString text = panel.rowTexts()[r];
            if (panel.items()[static_cast<std::size_t>(r)].candidate == w.cand.recordHash) {
                good = true;
                QVERIFY2(text.contains("Analysis: 1 added, 0 removed, 0 changed; tracks Bass; locks ok;"), qPrintable(text));
                QVERIFY2(text.contains("symbolic measures:") || text.contains("measures not available"), qPrintable(text));
                QVERIFY(panel.selectRow(r));
                QVERIFY(panel.findChild<QPushButton*>("approvalInboxApprove")->isEnabled());
            } else {
                damaged = true;
                QVERIFY2(text.contains("Analysis not available"), qPrintable(text));
                QVERIFY(panel.selectRow(r));
                QVERIFY(!panel.findChild<QPushButton*>("approvalInboxApprove")->isEnabled());
                QVERIFY(panel.findChild<QPushButton*>("approvalInboxReject")->isEnabled());
                QVERIFY(!panel.approveSelected());
            }
        }
        QVERIFY(good && damaged);
        panel.refresh();
        QCOMPARE(events(w.store), before);  // showing the analysis stores nothing
        QVERIFY(w.store.read().take()->attemptsForSession(w.sid).take().empty());  // no provider work

        // A collaborative session: its candidate row gets no analysis line from this feature.
        ws::MemoryWorkspaceStore store2;
        ws::IdGenerator ids2;
        auto song2 = ws::WorkspaceService::create(store2, "collab", ids2).take();
        auto person2 = ws::DocumentBridge::attach(song2).take();
        QVERIFY(person2.edit(mgtest::modeSong(), "seed").ok());
        QVERIFY(song2.createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        SessionService sessions2(store2, ids2, mgtest::StepClock{});
        const auto sid2 = mgtest::createModeSession(sessions2, ws::SessionMode::Collaborative, "draft-1").take();
        for (TaskState to : {TaskState::Ready, TaskState::Running}) QVERIFY(mgtest::moveTask(sessions2, sid2, "bass@s01", to, TaskActor::systemActor()).ok());
        QVERIFY(mgtest::produceCandidate(song2, sessions2, sid2, "bass@s01", "draft-1", 43).ok());
        QVERIFY(mgtest::moveTask(sessions2, sid2, "bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
        ApprovalInboxPanel collab(song2, sessions2);
        bool patchRow = false;
        for (int r = 0; r < collab.itemCount(); ++r) {
            if (collab.items()[static_cast<std::size_t>(r)].kind != InboxItemKind::Patch) continue;
            patchRow = true;
            QVERIFY2(!collab.rowTexts()[r].contains("Analysis"), qPrintable(collab.rowTexts()[r]));
        }
        QVERIFY(patchRow);
    }

    // MG-2468 (AC-1 studio half, gui.approval_inbox.edit_candidate): Alt+I opens the edit dialog on a copy, Escape
    // cancels and returns focus to the list, Save stores the edit beside the role's candidate, Alt+Y discards it, and
    // Alt+A approves an edit into the song. Offline; no provider work.
    void editCandidate() {
        GuidedWorld w;
        QVERIFY(w.ok);
        const std::string mainBefore = w.song->snapshot("main").value().token.str();
        ApprovalInboxPanel panel(*w.song, *w.sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        auto* list = panel.findChild<QTreeWidget*>("approvalInboxList");
        QCOMPARE(panel.itemCount(), 1);
        QVERIFY(panel.selectRow(0));
        auto pressInList = [&](Qt::Key k) {
            panel.activateWindow();  // a shortcut needs the active window
            QVERIFY(QTest::qWaitForWindowActive(&panel));
            list->setFocus();
            QTest::keyClick(list, k, Qt::AltModifier);
        };
        auto editTo = [](int pitch) {
            return [pitch](QDialog* d) {
                auto* doc = d->findChild<StudioDocument*>("approvalInboxEditDocument");
                if (doc) {
                    Composition c = doc->comp();
                    for (auto& n : c.tracks[0].notes)
                        if (n.start % mgtest::kModeBar != 0) n.pitch = pitch;
                    doc->setComposition(c, "edit");
                }
                auto* box = d->findChild<QDialogButtonBox*>("approvalInboxEditButtons");
                if (box) box->button(QDialogButtonBox::Save)->click();
                else d->reject();
            };
        };

        // Escape: nothing stored, focus back on the list.
        bool sawDialog = false;
        onModal([&](QDialog* d) {
            sawDialog = d->objectName() == "approvalInboxEditDialog" && d->accessibleName() == "Edit candidate";
            QTest::keyClick(d, Qt::Key_Escape);
        });
        pressInList(Qt::Key_I);
        QVERIFY(sawDialog);
        QCOMPARE(panel.itemCount(), 1);
        panel.activateWindow();  // the offscreen platform doesn't give the window back its activation after a dialog
        QTRY_COMPARE(QApplication::focusWidget(), static_cast<QWidget*>(list));
        QVERIFY(panel.statusText().contains("nothing was saved"));

        // Save: the edit waits beside the original and is selected.
        onModal(editTo(45));
        pressInList(Qt::Key_I);
        QCOMPARE(panel.itemCount(), 2);
        QVERIFY2(panel.statusText().contains("Your edit is saved"), qPrintable(panel.statusText()));
        const auto* sel = &panel.items()[static_cast<std::size_t>(list->indexOfTopLevelItem(list->currentItem()))];
        QVERIFY(sel->editedFrom == w.cand.recordHash);
        QVERIFY2(panel.rowTexts()[list->indexOfTopLevelItem(list->currentItem())].contains("Edited by you from bass_specialist's candidate"),
                 qPrintable(panel.rowTexts().join(" | ")));
        QCOMPARE(w.song->snapshot("main").value().token.str(), mainBefore);
        panel.activateWindow();  // the offscreen platform doesn't give the window back its activation after a dialog
        QTRY_COMPARE(QApplication::focusWidget(), static_cast<QWidget*>(list));

        // Alt+Y: the edit is discarded; the role's candidate still waits.
        pressInList(Qt::Key_Y);
        QCOMPARE(panel.itemCount(), 1);
        QCOMPARE(panel.items().front().candidate, w.cand.recordHash);
        QCOMPARE(w.bassState(), TaskState::WaitingApproval);
        QCOMPARE(w.song->snapshot("main").value().token.str(), mainBefore);

        // A new edit, approved with Alt+A: the song gains exactly the edit.
        QVERIFY(panel.selectRow(0));
        onModal(editTo(47));
        pressInList(Qt::Key_I);
        QCOMPARE(panel.itemCount(), 2);
        const std::string edit = panel.items()[static_cast<std::size_t>(list->indexOfTopLevelItem(list->currentItem()))].candidate;
        auto loaded = loadCandidate(*w.song, edit);
        QVERIFY(loaded.ok() && loaded.value().record.editedFrom);
        QVERIFY(panel.selectRow(rowOf(panel, edit)));
        pressInList(Qt::Key_A);
        QVERIFY2(panel.statusText().contains("Approved"), qPrintable(panel.statusText()));
        QCOMPARE(w.song->snapshot("main").value().revision.envelopeHash, loaded.value().record.candidateHash);
        QCOMPARE(w.bassState(), TaskState::Succeeded);
        QVERIFY(w.store.read().take()->attemptsForSession(w.sid).take().empty());
    }

    // MG-3013: no row has a blank role cell. A candidate without a role is refused when it is stored, so a patch row names its
    // role; a milestone has none and says "person" (the words for an empty role: core.role_completion).
    void emptyRoleCell() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "inbox", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        QVERIFY(song.createBranch("collab-draft", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
        CollaborativeMode collab(song, sessions, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        const auto cid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "collab-draft").take();
        ApprovalInboxPanel panel(song, sessions);
        QCOMPARE(panel.itemCount(), 2);
        QVERIFY(panel.selectRow(0) && panel.approveSelected());  // both plans, as the person would
        QVERIFY(panel.selectRow(0) && panel.approveSelected());
        QCOMPARE(panel.itemCount(), 0);
        const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = guided.transition(t, from, n, to, a, "check");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        const mgtest::Mover cg = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = collab.transition(t, from, n, to, a, "check");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        for (const char* k : {"form@song", "harmony@song", "motif@song"})
            for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded})
                QVERIFY(mgtest::moveTask(sessions, sid, k, to, TaskActor::systemActor(), gated).ok());
        QVERIFY(mgtest::moveTask(sessions, sid, "bass@s01", TaskState::Ready, TaskActor::systemActor(), gated).ok());
        QVERIFY(mgtest::moveTask(sessions, sid, "bass@s01", TaskState::Running, TaskActor::systemActor(), gated).ok());
        const std::string none;
        const auto refused = mgtest::produceCandidateAs(song, sessions, sid, "bass@s01", "main", 43, &none);
        QVERIFY(!refused.ok());
        QCOMPARE(refused.error().code, std::string("cand.provenance"));
        QVERIFY(mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main").ok());
        QVERIFY(mgtest::moveTask(sessions, sid, "bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist"), gated).ok());
        std::vector<Milestone> ms = {{"Foundation", {"form@song", "harmony@song", "motif@song"}}, {"Rest", {}}};
        for (const auto& t : sessions.load(cid).take().tasks)
            if (t.key != "form@song" && t.key != "harmony@song" && t.key != "motif@song") ms[1].tasks.push_back(t.key);
        QVERIFY(collab.defineMilestones(cid, ms, TaskActor::user()).ok());
        for (const char* k : {"form@song", "harmony@song", "motif@song"})
            for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded})
                QVERIFY(mgtest::moveTask(sessions, cid, k, to, TaskActor::systemActor(), cg).ok());
        panel.findChild<QPushButton*>("approvalInboxRefresh")->click();
        QCOMPARE(panel.itemCount(), 2);
        auto* list = panel.findChild<QTreeWidget*>("approvalInboxList");
        QStringList cells;
        bool patch = false, milestone = false;
        for (int r = 0; r < list->topLevelItemCount(); ++r) {
            const auto* row = list->topLevelItem(r);
            cells << row->text(1) + " = " + row->text(3);
            QVERIFY2(!row->text(3).isEmpty(), qPrintable(cells.join(" | ")));  // never a blank role cell
            const QString spoken = row->data(3, Qt::AccessibleTextRole).toString();
            if (row->text(1).startsWith("patch")) {
                patch = true;
                QCOMPARE(row->text(3), QString("bass_specialist"));
                QVERIFY2(spoken.contains("bass_specialist"), qPrintable(spoken));
            } else if (row->text(1).startsWith("milestone")) {
                milestone = true;
                QCOMPARE(row->text(3), QString("person"));
                QVERIFY2(spoken.contains("Role: person."), qPrintable(spoken));
            }
        }
        QVERIFY2(patch && milestone, qPrintable(cells.join(" | ")));
    }
};

MG_QTEST_MAIN(test_approval_inbox_panel, TestApprovalInboxPanel)
#include "test_approval_inbox_panel.moc"
