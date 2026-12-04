// MG-834 (R6-258): gui.r6_promote_merges_main_edits (RP-178 F5-07). The Run controls' "Promote draft" merges the
// session's draft into main against their common ancestor (the same three-way merge as `midigenesis_ws promote`):
// a note the person added on main after the draft was created is kept, a fast-forward promotion gives main exactly the
// draft, and a note changed differently on both sides refuses the promotion with ws.merge.conflicts, the conflicts
// listed as text and main unchanged. Offscreen studio over a temporary song workspace; scripted MOCK candidates only
// (no provider); nothing is sent, 0 USD.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QPushButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>

#include "../../core_standalone/session_mode_fixture.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/workspace/request_journal.h"
#include "session_controls_bar.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("promote.mgworkspace");
    return o;
}

bool storeSong(MainWindow& w) {
    w.document()->setComposition(mgtest::modeSong(), QStringLiteral("song"));
    QString why;
    return w.document()->flushAutosave(&why);
}

SessionControlsBar* runControls(MainWindow& w) {
    auto* dock = w.findChild<QDockWidget*>("dockComposer");
    if (!dock) return nullptr;
    dock->show();
    dock->raise();
    auto* tabs = dock->findChild<QTabWidget*>("composerTabs");
    if (!tabs) return nullptr;
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("run_controls")) {
            tabs->setCurrentIndex(i);
            QCoreApplication::processEvents();
        }
    return w.findChild<SessionControlsBar*>("sessionControlsBar");
}

const Note* findNote(const Composition& c, int pitch, Tick start) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.pitch == pitch && n.start == start) return &n;
    return nullptr;
}

// The person adds a Bass note on `branch` through their own bridge (a later edit on that branch).
Status addNote(ws::WorkspaceService& song, const char* branch, int pitch, Tick start) {
    auto person = ws::DocumentBridge::attach(song, branch);
    if (!person.ok()) return person.error();
    Composition c = person.value().head().envelope.score;
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = mgtest::kModeBar / 4;
    n.pitch = pitch;
    n.velocity = 90;
    c.tracks.front().notes.push_back(n);
    auto r = person.value().edit(std::move(c), "person edit on " + std::string(branch));
    if (!r.ok()) return r.error();
    return okStatus();
}

// The person changes the pitch of the first Bass note on `branch`.
Status repitchFirst(ws::WorkspaceService& song, const char* branch, int pitch) {
    auto person = ws::DocumentBridge::attach(song, branch);
    if (!person.ok()) return person.error();
    Composition c = person.value().head().envelope.score;
    c.tracks.front().notes.front().pitch = pitch;
    auto r = person.value().edit(std::move(c), "person repitch on " + std::string(branch));
    if (!r.ok()) return r.error();
    return okStatus();
}

int mainVersions(ws::WorkspaceService& song) { return static_cast<int>(song.history("main", 1000).value().size()); }

}  // namespace

class TestPromoteMergesMainEdits : public QObject {
    Q_OBJECT
private slots:
    void keepsMainEditAfterFork() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(storeSong(w));
        auto& song = *w.document()->workspaceService();
        QVERIFY(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        orch::SessionService sessions(song.store());
        auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto");
        QVERIFY(sid.ok());
        {  // one staged result on the draft (scripted MOCK candidate admitted by the product's autonomy service)
            ws::RequestJournal journal(song.store());
            orch::AutonomousMode autonomy(song, sessions, journal);
            orch::AutonomyLimits limits;
            limits.maxRequests = 4;
            QVERIFY(autonomy.start(sid.value(), limits, orch::AcceptancePolicy::StageValid, orch::TaskActor::user(), "test").ok());
            const mgtest::Mover gated = [&](const ws::TaskId& t, orch::TaskState from, std::uint32_t n, orch::TaskState to, const orch::TaskActor& a) -> Status {
                auto r = autonomy.transition(t, from, n, to, a, "mock agent");
                if (!r.ok()) return r.error();
                return okStatus();
            };
            for (const char* k : {"form@song", "harmony@song", "motif@song"})
                for (auto to : {orch::TaskState::Ready, orch::TaskState::Running, orch::TaskState::Succeeded})
                    QVERIFY(mgtest::moveTask(sessions, sid.value(), k, to, orch::TaskActor::systemActor(), gated).ok());
            for (auto to : {orch::TaskState::Ready, orch::TaskState::Running})
                QVERIFY(mgtest::moveTask(sessions, sid.value(), "bass@s01", to, orch::TaskActor::systemActor(), gated).ok());
            auto c = mgtest::produceCandidate(song, sessions, sid.value(), "bass@s01", "draft-auto");
            QVERIFY(c.ok());
            auto st = autonomy.stage(sid.value(), c.value().recordHash);
            QVERIFY(st.ok() && st.value().outcome == orch::StagingOutcome::Staged);
        }
        // The person keeps working on main after the draft was created: a new note in bar 10.
        const Tick mainNoteAt = 9 * mgtest::kModeBar + mgtest::kModeBar / 4;
        QVERIFY(addNote(song, "main", 71, mainNoteAt).ok());
        QVERIFY(w.document()->followCommittedHead());
        const int before = mainVersions(song);
        auto* bar = runControls(w);
        QVERIFY(bar);
        auto* promote = bar->findChild<QPushButton*>("sessionPromote");
        QVERIFY(promote && promote->isVisible() && promote->isEnabled());
        bar->setConfirmer([](const QString&) { return true; });
        promote->click();
        QCoreApplication::processEvents();
        auto main = song.snapshot("main");
        QVERIFY(main.ok());
        QCOMPARE(mainVersions(song), before + 1);
        // The draft's change (the staged Bass note, pitch 43 in bar 1) and the person's main note are both in main.
        QVERIFY2(findNote(main.value().envelope.score, 43, mgtest::kModeBar / 2), "the draft's change is missing from main");
        QVERIFY2(findNote(main.value().envelope.score, 71, mainNoteAt), "the person's main edit was dropped by the promotion");
        QVERIFY(main.value().revision.parents.size() == 2);
        auto rd = song.store().read().take();
        auto ds = orch::sessionDecisions(*rd, sid.value()).take();
        QVERIFY(!ds.empty() && ds.back().subject == orch::DecisionSubject::Promotion);
        QVERIFY2(bar->statusText().contains(QStringLiteral("Promoted")), qPrintable(bar->statusText()));
        QVERIFY2(bar->statusText().contains(QStringLiteral("merged")), qPrintable(bar->statusText()));
        QVERIFY(findNote(w.document()->comp(), 71, mainNoteAt));  // the studio shows the merged song
    }

    void fastForwardEqualsDraft() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(storeSong(w));
        auto& song = *w.document()->workspaceService();
        QVERIFY(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        orch::SessionService sessions(song.store());
        auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto");
        QVERIFY(sid.ok());
        QVERIFY(addNote(song, "draft-auto", 52, 3 * mgtest::kModeBar).ok());
        const int before = mainVersions(song);
        auto* bar = runControls(w);
        QVERIFY(bar);
        bar->setConfirmer([](const QString&) { return true; });
        QVERIFY(bar->promote());
        auto main = song.snapshot("main");
        auto draft = song.snapshot("draft-auto");
        QVERIFY(main.ok() && draft.ok());
        QCOMPARE(mainVersions(song), before + 1);
        QCOMPARE(toJson(main.value().envelope.score).dump(), toJson(draft.value().envelope.score).dump());
        QVERIFY2(bar->statusText().contains(QStringLiteral("equal to draft")), qPrintable(bar->statusText()));
    }

    void conflictRefused() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(storeSong(w));
        auto& song = *w.document()->workspaceService();
        QVERIFY(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        orch::SessionService sessions(song.store());
        auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto");
        QVERIFY(sid.ok());
        QVERIFY(repitchFirst(song, "draft-auto", 36).ok());
        QVERIFY(repitchFirst(song, "main", 47).ok());
        QVERIFY(w.document()->followCommittedHead());
        const auto mainBefore = song.snapshot("main").take();
        auto* bar = runControls(w);
        QVERIFY(bar);
        bar->setConfirmer([](const QString&) { return true; });
        QVERIFY(!bar->promote());
        const auto mainAfter = song.snapshot("main").take();
        QCOMPARE(mainAfter.revision.id.str(), mainBefore.revision.id.str());
        QCOMPARE(mainAfter.envelope.score.tracks.front().notes.front().pitch, 47);
        const QString status = bar->statusText();
        QVERIFY2(status.contains(QStringLiteral("Not promoted")), qPrintable(status));
        QVERIFY2(status.contains(QStringLiteral("1 conflict")), qPrintable(status));
        QVERIFY2(status.contains(QStringLiteral("note ")), qPrintable(status));
        QVERIFY2(status.contains(QStringLiteral("Main is unchanged")), qPrintable(status));
    }

    void confirmationText() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(storeSong(w));
        auto& song = *w.document()->workspaceService();
        QVERIFY(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        orch::SessionService sessions(song.store());
        QVERIFY(mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto").ok());
        auto* bar = runControls(w);
        QVERIFY(bar);
        auto* promote = bar->findChild<QPushButton*>("sessionPromote");
        QVERIFY(promote);
        QCOMPARE(promote->text(), QStringLiteral("Pro&mote draft..."));  // keyboard mnemonic kept
        QVERIFY(!promote->accessibleName().isEmpty());
        QString asked;
        bar->setConfirmer([&](const QString& text) {
            asked = text;
            return false;
        });
        QVERIFY(!bar->promote());
        QVERIFY2(asked.contains(QStringLiteral("merged into main")), qPrintable(asked));
        QVERIFY2(asked.contains(QStringLiteral("kept")), qPrintable(asked));
        QVERIFY2(asked.contains(QStringLiteral("conflicting changes stop the promotion")), qPrintable(asked));
        QVERIFY(!asked.contains(QStringLiteral("exactly one new version equal to the draft")));
    }
};

MG_QTEST_MAIN(test_r6_promote_merges_main_edits, TestPromoteMergesMainEdits)
#include "test_promote_merges_main_edits.moc"
