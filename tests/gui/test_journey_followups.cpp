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
#include <algorithm>
#include <optional>
#include <QAction>
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "approval_inbox_panel.h"
#include "candidate_decisions_panel.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "composer_tabs.h"
#include "composer_workbench.h"
#include "document.h"
#include "mainwindow.h"
#include "review_hub.h"
#include "studio_shell.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/qt/paid_work_gate.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/request_journal.h"
#include "session_controls_bar.h"

using namespace mg;
using namespace mg::gui;

namespace {

MainWindow::Options opts(QTemporaryDir& d, bool workspace, int saveAfterMs = 500) {
    MainWindow::Options o;
    o.autosaveDebounceMs = saveAfterMs;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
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

// MG-4132 FR-007: the person's edit that is not stored yet (the last note softer; bar 20, outside every candidate here).
Note& lastNote(Composition& c) {
    return *std::max_element(c.tracks[0].notes.begin(), c.tracks[0].notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
}
int lastVelocity(Composition c) { return lastNote(c).velocity; }
bool softerLastNote(MainWindow& w) {
    return w.document()->apply(QStringLiteral("softer"), [](Composition& c) {
        lastNote(c).velocity = 41;
        return okStatus();
    }) && w.document()->hasPendingEdits();
}
int storedLastVelocity(ws::WorkspaceService& song) { return lastVelocity(song.snapshot("main").value().envelope.score); }

// MG-4132 FR-007 (reader round 2-d): another writer stores a version of main under the window's pending edit, so the save
// that runs before the action is refused as stale. Returns the other writer's stored song.
std::optional<Composition> otherWriterStores(ws::WorkspaceService& song) {
    auto b = ws::DocumentBridge::attach(song);
    if (!b.ok()) return std::nullopt;
    Composition c = b.value().score();
    c.title += " (other writer)";
    if (!b.value().edit(c, "other writer").ok()) return std::nullopt;
    return song.snapshot("main").value().envelope.score;
}
// The refused save stops the action: the words say what was not saved, the edit is still in the window, and main is the
// other writer's version (nothing was applied).
bool refusedAndKept(MainWindow& w, ws::WorkspaceService& song, const Composition& theirs, const QString& status) {
    return status.contains("were not saved") && status.contains("still in the window") &&
           lastVelocity(w.document()->comp()) == 41 && w.document()->hasPendingEdits() &&
           json(song.snapshot("main").value().envelope.score) == json(theirs);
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

    // MG-4707, MG-4688, MG-4871 (outside reading S1): a command that a refusal names is in that menu, with that text.
    void commandsNamedInMessagesExist() {
        QTemporaryDir d;
        MainWindow w(opts(d, false));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        StudioDocument::SaveNote::Now failing;
        failing.hasFolder = failing.failing = true;
        const QStringList messages{*StudioDocument::paidWorkPauseText(failing), QString::fromUtf8(mg::qt::kNoFolderPauseText),
                                   QStringLiteral("Edit > Restore version...")};  // the last: workspace_lock_going_back_check has the sentence
        const QRegularExpression command(QStringLiteral("(File|Edit) > ([A-Z][a-z]+(?: (?:song|save|version))?(?:\\.\\.\\.)?)"));
        for (const QString& m : messages) {
            int found = 0;
            for (auto it = command.globalMatch(m); it.hasNext(); ++found) {
                const auto hit = it.next();
                bool there = false;
                for (QAction* a : w.findChildren<QAction*>())
                    there = there || (a->text().remove(QLatin1Char('&')) == hit.captured(2) && menuOf(w, a).remove(QLatin1Char('&')) == hit.captured(1));
                QVERIFY2(there, qPrintable(hit.captured(0) + " is no command: " + m));
            }
            QVERIFY2(found > 0, qPrintable(m));
        }
    }

    // MG-4707 ruling 369 (outside reading S1): the three steps that the refusal of a song without a folder names end the refusal, with the
    // same music. The new-song page makes its folder by attachWorkspace.
    void wayOutOfNoFolderWorks() {
        QTemporaryDir d;
        MainWindow w(opts(d, false));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(w.document()->loadSong(mgtest::modeSong(), QStringLiteral("song")).ok());
        const auto held = mg::qt::paidRequestPause();
        QVERIFY(held && *held == mg::qt::kNoFolderPauseText);
        const QString file = d.filePath("kept.mgproj");
        QVERIFY(w.saveProjectAs(file).ok());
        const std::string music = toJson(w.document()->comp()).dump();
        QVERIFY(mg::qt::paidRequestPause());  // a project file alone isn't enough
        QVERIFY(w.document()->attachWorkspace(d.filePath("folder.mgworkspace"), QStringLiteral("Song")).ok());
        QVERIFY(w.openProject(file).ok());
        QVERIFY(!mg::qt::paidRequestPause());
        QCOMPARE(toJson(w.document()->comp()).dump(), music);
    }

    // The page for a new song's brief has no song behind it yet, so its line about private parts has nothing to read.
    void newSongWithoutASong_data() {
        QTest::addColumn<bool>("fromPanel");
        QTest::newRow("File > New song...") << false;
        QTest::newRow("a panel's New song... button") << true;
    }
    void newSongWithoutASong() {
        QFETCH(bool, fromPanel);
        QTemporaryDir d;
        MainWindow w(opts(d, false));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        if (fromPanel) {
            w.showPanel(QStringLiteral("dockAiActivity"));
            QPushButton* button = nullptr;
            const auto shown = [&] {
                for (auto* b : w.findChildren<QPushButton*>(QStringLiteral("panelHelpPrimary")))
                    if (b->isVisible() && b->text() == QStringLiteral("New song...")) button = b;
                return button != nullptr;
            };
            QVERIFY(QTest::qWaitFor(shown, 5000));
            QTest::mouseClick(button, Qt::LeftButton);
        } else {
            menuAction(w, "actionNewSong")->trigger();
        }
        QCoreApplication::processEvents();
        auto* wizard = w.findChild<QDialog*>("quickStartWizard");
        QVERIFY(wizard && wizard->isVisible());
        auto* line = wizard->findChild<QLabel*>("privateLine");
        QVERIFY(line);
        QCOMPARE(line->text(), QStringLiteral("No part of this song is marked private."));
        QTest::qWait(2200);  // the line reads again every two seconds
        QCOMPARE(line->text(), QStringLiteral("No part of this song is marked private."));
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

    // MG-4704 FR-002, the window's line: a draft note that is locked in main is left out and named by track and bar.
    void promoteNamesWhatIsLeftOut() {
        QTemporaryDir d;
        MainWindow w(opts(d, true));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(storeSong(w));
        auto& song = *w.document()->workspaceService();
        QVERIFY(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        orch::SessionService sessions(song.store());
        QVERIFY(mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto").ok());  // no milestones to approve first
        {
            auto draft = ws::DocumentBridge::attach(song, "draft-auto").take();
            Composition c = draft.score();
            c.tracks[0].notes[2].pitch = 50;
            c.tracks[0].notes[5].pitch = 52;
            QVERIFY(draft.edit(c, "two notes").ok());
        }
        QVERIFY(w.document()->apply(QStringLiteral("lock"), [](Composition& c) {
            c.tracks[0].notes[2].locked = true;
            return okStatus();
        }));
        QVERIFY(w.document()->flushAutosave());
        const int kept = w.document()->comp().tracks[0].notes[2].pitch;
        const int barNumber = w.document()->comp().timeMap.tickToBar(w.document()->comp().tracks[0].notes[2].start).bar + 1;
        QVERIFY(showTab(composerTabs(w), "run_controls"));
        auto* bar = w.findChild<SessionControlsBar*>("sessionControlsBar");
        QVERIFY(bar);
        auto* promote = bar->findChild<QPushButton*>("sessionPromote");
        QVERIFY(promote && promote->isEnabled());
        bar->setConfirmer([](const QString&) { return true; });
        promote->click();
        QCoreApplication::processEvents();
        const QString said = bar->statusText();
        QVERIFY2(said.contains(QStringLiteral("left out: track ")) && said.contains(QStringLiteral(" bar %1, 1 change (locked)").arg(barNumber)) && !said.contains(QStringLiteral("note:")),
                 qPrintable(said));
        QCOMPARE(w.document()->comp().tracks[0].notes[2].pitch, kept);
        QCOMPARE(w.document()->comp().tracks[0].notes[5].pitch, 52);
    }

    // MG-4132 FR-007 (the person's way): Approve in the Approvals tab with an edit not yet stored. The studio's shared
    // step stores it first (studio_shell.cpp wires it into the inbox), so it is in the song afterwards; the approval
    // then either lands on top or is refused with its reason, never over the edit.
    void approvalStoresPendingEditFirst_data() {
        QTest::addColumn<bool>("refused");
        QTest::newRow("stored") << false;
        QTest::newRow("refused") << true;
    }
    void approvalStoresPendingEditFirst() {
        QFETCH(bool, refused);
        QTemporaryDir d;
        MainWindow w(opts(d, true, 2000));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(storeSong(w));
        auto& song = *w.document()->workspaceService();
        auto g = guidedWithCandidates(song);
        QVERIFY2(g.ok(), g.ok() ? "" : g.error().message.c_str());
        // In the studio2 shell the Approvals view lives in the Review hub (MG-600), built when first shown.
        auto* hub = w.findChild<ReviewHub*>();
        QVERIFY(hub && hub->view(QStringLiteral("approvals")));
        if (auto* host = qobject_cast<WorkspacePanelHost*>(hub->view(QStringLiteral("approvals")))) (void)host->ensurePanel();
        auto* inbox = w.findChild<ApprovalInboxPanel*>();
        QVERIFY(inbox);
        inbox->refresh();
        QVERIFY(inbox->itemCount() >= 1);
        QVERIFY(softerLastNote(w));
        const int was = storedLastVelocity(song);
        QVERIFY(was != 41);
        if (refused) {
            const int items = inbox->itemCount();
            auto theirs = otherWriterStores(song);
            QVERIFY(theirs);
            QVERIFY(inbox->selectRow(0));
            (void)inbox->approveSelected();
            QVERIFY2(refusedAndKept(w, song, *theirs, inbox->statusText()), qPrintable(inbox->statusText()));
            QVERIFY2(inbox->statusText().contains("Nothing was decided"), qPrintable(inbox->statusText()));
            inbox->refresh();
            QCOMPARE(inbox->itemCount(), items);  // still waiting
            return;
        }
        QVERIFY(inbox->selectRow(0));
        (void)inbox->approveSelected();
        QCOMPARE(storedLastVelocity(song), 41);  // stored before the approval wrote the song
        QString why;
        QVERIFY(w.document()->flushAutosave(&why));
        QCOMPARE(storedLastVelocity(song), 41);
        QCOMPARE(lastVelocity(w.document()->comp()), 41);
    }

    // Run controls, Promote draft with an edit not yet stored: the edit is stored first and the three-way merge keeps
    // it, so the song has both the draft's change and the edit.
    void promoteStoresPendingEditFirst_data() {
        QTest::addColumn<bool>("refused");
        QTest::newRow("stored") << false;
        QTest::newRow("refused") << true;
    }
    void promoteStoresPendingEditFirst() {
        QFETCH(bool, refused);
        QTemporaryDir d;
        MainWindow w(opts(d, true, 2000));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(storeSong(w));
        auto& song = *w.document()->workspaceService();
        QVERIFY(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        orch::SessionService sessions(song.store());
        auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto");
        QVERIFY(sid.ok());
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
        const auto draft = song.snapshot("draft-auto").value().envelope.score;
        QTabWidget* tabs = composerTabs(w);
        QVERIFY(showTab(tabs, "run_controls"));
        auto* bar = w.findChild<SessionControlsBar*>("sessionControlsBar");
        QVERIFY(bar);
        auto* promote = bar->findChild<QPushButton*>("sessionPromote");
        QVERIFY(promote && promote->isEnabled());
        bar->setConfirmer([](const QString&) { return true; });
        QVERIFY(softerLastNote(w));
        if (refused) {
            auto theirs = otherWriterStores(song);
            QVERIFY(theirs);
            promote->click();
            QCoreApplication::processEvents();
            QVERIFY2(refusedAndKept(w, song, *theirs, bar->statusText()), qPrintable(bar->statusText()));
            QVERIFY2(bar->statusText().contains("Nothing was promoted"), qPrintable(bar->statusText()));
            QCOMPARE(json(song.snapshot("draft-auto").value().envelope.score), json(draft));  // the draft waits
            return;
        }
        promote->click();
        QCoreApplication::processEvents();
        QString why;
        QVERIFY(w.document()->flushAutosave(&why));
        const auto main = song.snapshot("main").value().envelope.score;
        QCOMPARE(lastVelocity(main), 41);  // the edit
        bool draftChangeKept = true;  // the draft's change (its bass notes outside bar 20)
        for (std::size_t i = 0; i + 1 < draft.tracks[0].notes.size() && i + 1 < main.tracks[0].notes.size(); ++i)
            if (draft.tracks[0].notes[i].pitch != main.tracks[0].notes[i].pitch) draftChangeKept = false;
        QVERIFY2(draftChangeKept && main.tracks[0].notes.size() == draft.tracks[0].notes.size(), qPrintable(bar->statusText()));
        QVERIFY(json(main) != json(draft));  // not the draft alone
        QCOMPARE(lastVelocity(w.document()->comp()), 41);
    }

    // MG-4704 FR-011: a draft with places that may sound wrong is held until the person says yes to them in Run controls. No keeps
    // main as it is; yes takes the whole draft. A yes to the first question alone is not enough.
    void promoteAsksAboutMusicalFindings() {
        QTemporaryDir d;
        MainWindow w(opts(d, true, 0));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(storeSong(w));
        auto& song = *w.document()->workspaceService();
        QVERIFY(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        orch::SessionService sessions(song.store());
        QVERIFY(mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto").ok());
        {
            auto draft = ws::DocumentBridge::attach(song, "draft-auto");
            QVERIFY(draft.ok());
            Composition c = draft->score();
            Track t;  // parallel fifths over the bass
            t.id = c.allocateId();
            t.name = "Fifths";
            t.channel = 1;
            for (Note n : c.tracks[0].notes) {
                n.id = c.allocateId();
                n.pitch += 7;
                t.notes.push_back(n);
            }
            c.tracks.push_back(t);
            QVERIFY(draft->edit(c, "fifths").ok());
        }
        const std::string before = song.snapshot("main")->token.str();
        QTabWidget* tabs = composerTabs(w);
        QVERIFY(showTab(tabs, "run_controls"));
        auto* bar = w.findChild<SessionControlsBar*>("sessionControlsBar");
        QVERIFY(bar);
        auto* promote = bar->findChild<QPushButton*>("sessionPromote");
        QVERIFY(promote && promote->isEnabled());
        QStringList asked;
        bool takeAnyway = false;
        bar->setConfirmer([&](const QString& q) {
            asked << q;
            return asked.size() % 2 == 1 || takeAnyway;  // the first question of a press: yes
        });
        promote->click();
        QCOMPARE(asked.size(), 2);
        QVERIFY2(asked[1].contains("may sound wrong") && asked[1].contains("Parallel fifths between"), qPrintable(asked[1]));
        QVERIFY2(asked[1].contains("Nothing checks how they sound") && asked[1].contains("this version of the draft only"), qPrintable(asked[1]));
        QVERIFY2(!asked[1].contains("semantic"), qPrintable(asked[1]));  // plain words, no internal keys
        QVERIFY2(bar->statusText().startsWith("Not promoted: ") && bar->statusText().endsWith("Main is unchanged."), qPrintable(bar->statusText()));
        QCOMPARE(QString::fromStdString(song.snapshot("main")->token.str()), QString::fromStdString(before));
        takeAnyway = true;
        promote->click();
        QCOMPARE(asked.size(), 4);
        QVERIFY2(bar->statusText().startsWith("Promoted: "), qPrintable(bar->statusText()));
        QCOMPARE(json(song.snapshot("main")->envelope.score), json(song.snapshot("draft-auto")->envelope.score));
    }

    // Candidate decisions, Accept part with an edit not yet stored: the edit is stored first, the accept (previewed on
    // the stored song) is refused as stale instead of the edit being stored over the accepted part; preview again and
    // accept: the song has both.
    void acceptPartStoresPendingEditFirst_data() {
        QTest::addColumn<bool>("refused");
        QTest::newRow("stored") << false;
        QTest::newRow("refused") << true;
    }
    void acceptPartStoresPendingEditFirst() {
        QFETCH(bool, refused);
        QTemporaryDir d;
        MainWindow w(opts(d, true, 2000));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(storeSong(w));
        auto& s = *w.document()->workspaceService();
        const auto base = s.snapshot("main").value();
        orch::NotePatch patch;
        patch.add = {orch::NoteAdd{"Bass", 43, 2 * mgtest::kModeBar + 960, 240, 90}};
        const auto checked = orch::checkNotePatch(base.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), patch);
        const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        auto stored = orch::storeIngestedCandidate(s, ws::processIdGenerator(), task,
                                                   orch::CandidateProvenance{"bass_specialist", "pp_fake0123456789", "qwen-label", true}, base,
                                                   checked, ws::UtcTime{1700000000000});
        QVERIFY(stored.ok());
        const std::size_t notesBefore = base.envelope.score.tracks[0].notes.size();
        auto* panel = w.openCandidateDecisions();
        QVERIFY(panel);
        auto preview = [&] {
            return panel->selectRow(0) && panel->setTrackChecked("Bass", true) && (panel->setBars(3, 3), true) && panel->previewSelected() &&
                   panel->previewSafe();
        };
        QVERIFY2(preview(), qPrintable(panel->detailText()));
        QVERIFY(softerLastNote(w));
        if (refused) {
            auto theirs = otherWriterStores(s);
            QVERIFY(theirs);
            QVERIFY(!panel->acceptPreviewed());
            QVERIFY2(refusedAndKept(w, s, *theirs, panel->statusText()), qPrintable(panel->statusText()));
            QVERIFY2(panel->statusText().contains("Nothing was accepted") && !panel->statusText().contains("Accepted"),
                     qPrintable(panel->statusText()));
            QCOMPARE(s.snapshot("main").value().envelope.score.tracks[0].notes.size(), notesBefore);
            return;
        }
        QVERIFY(!panel->acceptPreviewed());
        QCOMPARE(storedLastVelocity(s), 41);  // stored first
        QVERIFY2(!panel->statusText().contains("Accepted"), qPrintable(panel->statusText()));
        QVERIFY2(preview(), qPrintable(panel->detailText()));
        QVERIFY2(panel->acceptPreviewed(), qPrintable(panel->statusText()));
        QString why;
        QVERIFY(w.document()->flushAutosave(&why));
        const auto head = s.snapshot("main").value().envelope.score;
        QCOMPARE(head.tracks[0].notes.size(), notesBefore + 1);  // the accepted part
        QCOMPARE(lastVelocity(head), 41);                         // and the edit
        QCOMPARE(json(w.document()->comp()), json(head));
    }
};

MG_QTEST_MAIN(test_journey_followups, TestJourneyFollowups)
#include "test_journey_followups.moc"
