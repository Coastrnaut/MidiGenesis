// Follow-ups of the MG-552..557 scripted journeys (offscreen Studio 2.0 window over a real song workspace folder):
// - F6 (MG-465/MG-327): an approval made in the AI composer's Approvals tab is shown by the studio's own song view and
//   revision at once (the studio document follows the committed head; no reopen needed).
// - Compare dock (MG-497..MG-506, MG-511): View > Compare candidates opens the Compare dock with the candidate browser,
//   the labelled before/after diff, side-by-side rolls, A/B audition, metrics, notes, preferences, revision request and
//   ranking; choosing a candidate fills the views, and A/B plays through the studio's single transport (MG-500/MG-512).
// - File > New song... (MG-448) opens the quick-start wizard on a first launch; Create song stores a song workspace
//   before anything is generated.
// - The autonomous session's own Promote draft control (MG-369) in the Run controls tab: the person's explicit
//   promotion adds exactly one main version equal to the draft, recorded as the session's promotion decision.
// Scripted MOCK candidates (no provider); nothing is sent.
#include "mg_test_main.h"
#include <QAction>
#include <QDockWidget>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "approval_inbox_panel.h"
#include "composer_workbench.h"
#include "document.h"
#include "mainwindow.h"
#include "review_hub.h"
#include "studio_shell.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/workspace/request_journal.h"
#include "session_controls_bar.h"

using namespace mg;
using namespace mg::gui;

namespace {

MainWindow::Options opts(QTemporaryDir& d, bool workspace) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    if (workspace) o.workspaceDir = d.filePath("followups.mgworkspace");
    return o;
}

std::string json(const Composition& c) { return toJson(c).dump(); }

QTabWidget* composerTabs(MainWindow& w) {
    auto* dock = w.findChild<QDockWidget*>("dockComposer");
    dock->show();
    dock->raise();
    return dock->findChild<QTabWidget*>("composerTabs");
}

QWidget* showTab(QTabWidget* tabs, const char* id) {
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) {
            tabs->setCurrentIndex(i);
            QCoreApplication::processEvents();
            return tabs->widget(i);
        }
    return nullptr;
}

QAction* menuAction(MainWindow& w, const char* name) { return w.findChild<QAction*>(QLatin1String(name)); }

QString menuOf(MainWindow& w, QAction* a) {
    for (QAction* top : w.menuBar()->actions())
        if (top->menu() && top->menu()->actions().contains(a)) return top->menu()->title();
    return {};
}

// Guided session with the song-wide tasks done and two bass candidates waiting for the person.
struct Guided {
    ws::SessionId session;
    std::vector<std::string> candidates;
};

Result<Guided> guidedWithCandidates(ws::WorkspaceService& song, const char* branch = "main") {
    orch::SessionService sessions(song.store());
    orch::GuidedMode guided(song, sessions);
    auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, branch);
    if (!sid.ok()) return sid.error();
    Guided g{sid.value(), {}};
    orch::ApprovalInboxActions actions(song, sessions);
    auto inbox = orch::buildApprovalInbox(song, sessions);
    if (!inbox.ok() || inbox.value().items.empty()) return Error{"test.inbox", "no plan waiting"};
    if (auto r = actions.decide(inbox.value().items.front(), orch::DecisionChoice::Approve, orch::TaskActor::user(), "plan"); !r.ok()) return r.error();
    const mgtest::Mover gated = [&](const ws::TaskId& t, orch::TaskState from, std::uint32_t n, orch::TaskState to, const orch::TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "mock agent");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& k, orch::TaskState to, const orch::TaskActor& a) { return mgtest::moveTask(sessions, g.session, k, to, a, gated); };
    for (const char* k : {"form@song", "harmony@song", "motif@song"})
        for (auto to : {orch::TaskState::Ready, orch::TaskState::Running, orch::TaskState::Succeeded})
            if (Status s = move(k, to, orch::TaskActor::systemActor()); !s.ok()) return s.error();
    int pitch = 43;
    for (const char* k : {"bass@s01", "bass@s02"}) {
        for (auto to : {orch::TaskState::Ready, orch::TaskState::Running})
            if (Status s = move(k, to, orch::TaskActor::systemActor()); !s.ok()) return s.error();
        auto c = mgtest::produceCandidate(song, sessions, g.session, k, branch, pitch++);
        if (!c.ok()) return c.error();
        g.candidates.push_back(c.value().recordHash);
        if (Status s = move(k, orch::TaskState::WaitingApproval, orch::TaskActor::agent("bass_specialist")); !s.ok()) return s.error();
    }
    return g;
}

bool storeSong(MainWindow& w) {
    w.document()->setComposition(mgtest::modeSong(), QStringLiteral("song"));
    QString why;
    return w.document()->flushAutosave(&why);
}

}  // namespace

class TestJourneyFollowups : public QObject {
    Q_OBJECT
private slots:
    void approvalInTheApprovalsTabIsShownByTheStudio() {
        QTemporaryDir d;
        MainWindow w(opts(d, true));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(storeSong(w));
        auto& song = *w.document()->workspaceService();
        auto g = guidedWithCandidates(song);
        QVERIFY2(g.ok(), g.ok() ? "" : g.error().message.c_str());
        // MG-596 x MG-600: the Approvals tab lives in the Review page's hub; opened as the palette and menus do.
        QVERIFY(w.studioShell()->openCataloguePanel("tab:dockComposer/approvals"));
        QCoreApplication::processEvents();
        auto* panel = w.findChild<ApprovalInboxPanel*>("approvalInboxPanel");
        QVERIFY(panel);
        panel->refresh();
        int row = -1;
        for (int i = 0; i < panel->itemCount(); ++i)
            if (panel->items()[static_cast<std::size_t>(i)].candidate == g.value().candidates.front()) row = i;
        QVERIFY(row >= 0);
        const std::string shownBefore = json(w.document()->comp());
        QVERIFY(panel->selectRow(row));
        QVERIFY2(panel->approveSelected(), qPrintable(panel->statusText()));
        auto head = song.snapshot("main");
        QVERIFY(head.ok());
        QVERIFY(json(head.value().envelope.score) != shownBefore);
        // The studio's own song view and revision follow the approval at once.
        QCOMPARE(json(w.document()->comp()), json(head.value().envelope.score));
        QCOMPARE(w.document()->committedRevisionToken(), QString::fromStdString(head.value().token.str()));
    }

    // F2 (MG-554/552 journeys): the composer workbench loads a plan that declares LOCK into the song workspace (the lock
    // goes through the person's lock change, not a refused content edit). F3: after a manual edit detaches the plan,
    // the workbench says why there are no proposals instead of claiming that no plan is stored.
    void workbenchPlanWithLockAndDetachedReason() {
        QTemporaryDir d;
        MainWindow w(opts(d, true));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        ComposerWorkbench* wb = w.composerWorkbench();
        QVERIFY(wb);
        const QString plan = QStringLiteral(
            "MGL 1\nCOMPOSITION \"Lock\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
            "HARMONY { C | Am | F | G; LOCK BAR 2 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n");
        QVERIFY2(wb->loadPlanText(plan, 5), qPrintable(wb->lastError()));
        auto head = w.document()->workspaceService()->snapshot("main");
        QVERIFY(head.ok() && !head.value().envelope.locks.chords.empty());
        QCOMPARE(w.document()->planStatus().state, QStringLiteral("attached"));
        // A manual edit detaches the plan; the workbench names the reason.
        Composition edited = w.document()->comp();
        for (auto& t : edited.tracks)
            if (!t.notes.empty() && !t.locked) {
                for (auto& n : t.notes)
                    if (!n.locked) {
                        n.velocity = n.velocity > 10 ? n.velocity - 1 : n.velocity + 1;
                        break;
                    }
                break;
            }
        QVERIFY(w.document()->apply(QStringLiteral("nudge"), [&edited](Composition& c) { c = edited; return okStatus(); }));
        QString why;
        QVERIFY(w.document()->flushAutosave(&why));
        QCoreApplication::processEvents();
        QCOMPARE(w.document()->planStatus().state, QStringLiteral("detached"));
        QVERIFY2(wb->statusText().contains(QStringLiteral("detached")), qPrintable(wb->statusText()));
        QVERIFY(!wb->statusText().contains(QStringLiteral("No plan is stored")));
    }

    void compareDockInTheShell() {
        QTemporaryDir d;
        MainWindow w(opts(d, true));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(storeSong(w));
        auto g = guidedWithCandidates(*w.document()->workspaceService());
        QVERIFY(g.ok());
        QAction* show = menuAction(w, "actionShowCompare");
        QVERIFY2(show, "View > Compare candidates is missing");
        QCOMPARE(menuOf(w, show).remove(QLatin1Char('&')), QStringLiteral("View"));
        QCOMPARE(show->text(), QStringLiteral("&Compare candidates"));
        QVERIFY(w.studioShell()->setLevel(shell::Level::Professional));  // every Compare tab (MG-602 hides some at Simple)
        show->trigger();
        QCoreApplication::processEvents();
        // MG-596 x MG-600: the Compare candidates panel lives in the Review page's hub (the dock says "Moved to Review").
        QWidget* dock = w.studioShell()->reviewHub()->view("compare");
        QVERIFY(dock && dock->isVisible());
        auto* tabs = dock->findChild<QTabWidget*>("compareTabs");
        QVERIFY(tabs);
        QStringList ids;
        for (int i = 0; i < tabs->count(); ++i) ids << tabs->widget(i)->property("mgTab").toString();
        QCOMPARE(ids, (QStringList{"browser", "diff", "side_by_side", "ab", "metrics", "notes", "preferences", "revision", "ranking"}));
        QVERIFY(dock->findChild<QPushButton*>("compareOpenDecisions"));
        // The browser lists the stored candidates; opening one fills the diff, side-by-side and A/B views.
        QVERIFY(showTab(tabs, "browser"));
        auto* table = dock->findChild<QTableWidget*>("candidateBrowserTable");
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 2);
        table->setCurrentCell(0, 0);
        dock->findChild<QPushButton*>("candidateBrowserOpen")->click();
        QCoreApplication::processEvents();
        QVERIFY(showTab(tabs, "diff"));
        QVERIFY(!dock->findChild<QWidget*>("candidateDiffPanel")->property("mgCandidate").toString().isEmpty());
        QVERIFY(showTab(tabs, "ab"));
        auto* hearB = dock->findChild<QPushButton*>("abAuditionHearB");
        QVERIFY(hearB && hearB->isEnabled());
        hearB->click();
        const auto snap = w.transport()->snapshot();  // the studio's single transport holds side B
        QCOMPARE(snap.owner, transport::TransportOwner::CandidateAudition);
        QCOMPARE(QString::fromStdString(snap.label), QStringLiteral("B"));
    }

    void newSongCommandOnFirstLaunch() {
        QTemporaryDir d;
        MainWindow w(opts(d, false));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QAction* a = menuAction(w, "actionNewSong");
        QVERIFY2(a, "File > New song... is missing");
        QCOMPARE(menuOf(w, a).remove(QLatin1Char('&')), QStringLiteral("File"));
        QCOMPARE(a->text(), QStringLiteral("Ne&w song..."));
        a->trigger();
        QCoreApplication::processEvents();
        auto* wizard = w.findChild<QDialog*>("quickStartWizard");
        QVERIFY(wizard && wizard->isVisible());
        QVERIFY(!w.document()->attached());
        wizard->reject();
    }

    void autonomousPromoteControl() {
        QTemporaryDir d;
        MainWindow w(opts(d, true));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(storeSong(w));
        auto& song = *w.document()->workspaceService();
        QVERIFY(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        orch::SessionService sessions(song.store());
        auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto");
        QVERIFY(sid.ok());
        // One staged result on the draft (scripted MOCK, admitted by the product's autonomy service; nothing is sent).
        {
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
        const int mainBefore = static_cast<int>(song.history("main", 1000).value().size());
        QTabWidget* tabs = composerTabs(w);
        QVERIFY(showTab(tabs, "run_controls"));
        auto* bar = w.findChild<SessionControlsBar*>("sessionControlsBar");
        QVERIFY(bar);
        auto* promote = bar->findChild<QPushButton*>("sessionPromote");
        QVERIFY2(promote, "the session's Promote draft control is missing");
        QCOMPARE(promote->text(), QStringLiteral("Pro&mote draft..."));
        QVERIFY(promote->isVisible() && promote->isEnabled());
        bar->setConfirmer([](const QString&) { return true; });
        promote->click();
        QCoreApplication::processEvents();
        auto main = song.snapshot("main");
        auto draft = song.snapshot("draft-auto");
        QVERIFY(main.ok() && draft.ok());
        QCOMPARE(static_cast<int>(song.history("main", 1000).value().size()), mainBefore + 1);
        QCOMPARE(json(main.value().envelope.score), json(draft.value().envelope.score));
        QCOMPARE(json(w.document()->comp()), json(main.value().envelope.score));  // the studio shows the promoted song
        auto rd = song.store().read().take();
        auto ds = orch::sessionDecisions(*rd, sid.value()).take();
        QVERIFY(!ds.empty() && ds.back().subject == orch::DecisionSubject::Promotion);
        QVERIFY(bar->statusText().contains(QStringLiteral("Promoted")));
    }
};

MG_QTEST_MAIN(test_journey_followups, TestJourneyFollowups)
#include "test_journey_followups.moc"
