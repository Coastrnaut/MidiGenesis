// MG-3840 (MG-2199 part 3): window user flows of research's area-7 audit, each driven through the main window's own
// command as a person meets it (offscreen, scripted, offline). CTest gui.window_user_flows.
//   viewPanelsOpenPanels (W7-43): every View > Panels command shows its hidden panel; the song is unchanged.
//   registerPlannerFromWindow (W7-47): Tools > Register planner opens over a crowded song, opening changes nothing,
//     Apply is one undo step with the shown "after" collisions, Edit > Undo restores the song.
//   previewFallsBackWhenFluidSynthMissing (W7-54): FluidSynth library and SoundFont missing, FluidSynth chosen,
//     Transport > Play plays with the original oscillator synth, the status bar names it and the fallback is shown.
//   candidateDecisionsFromWindow (W7-67): Edit > Candidate decisions on a song workspace with one assistant candidate:
//     preview a part, accept it; main has a new version and the window shows it.
//   openAsDraftSwitchesTheBranch (MG-3853): "Open as draft" of the compare panel switches the window's branch.
// Each function runs its flow check as shipped (must hold) and with one planted fault (must name the failing step);
// the planted runs are part of every run of this test, never a manual step. No provider, no network.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <algorithm>
#include <functional>

#include "candidate_decisions_panel.h"
#include "compare_dock.h"
#include "document.h"
#include "instrument_preview.h"
#include "mainwindow.h"
#include "register_planner_dialog.h"
#include "studio_shell.h"
#include "midigenesis/arrange/register_planner.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/qt/fluidsynth_loader.h"
#include "midigenesis/qt/transport.h"
#include "midigenesis/qt/usersettings.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr Tick kBar = 1920;

MainWindow::Options options(const QTemporaryDir& d, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = workspace;
    return o;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
std::string canon(const Composition& c) { return toJson(c).dump(); }
QAction* action(MainWindow& w, const char* name) { return w.findChild<QAction*>(name); }

Composition lead() {
    Composition c;
    c.title = "W7 flows";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 8; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, 60 + (i % 5), 90});
    c.tracks.push_back(t);
    return c;
}

// Pad and keys in the same middle notes over a low bass (the register planner's crowded song).
Composition crowded(bool lockAll) {
    Composition c;
    auto track = [&](const char* name, TrackRole role, int program, int channel) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        t.program = program;
        t.channel = channel;
        t.locked = lockAll;
        return t;
    };
    Track bass = track("bass", TrackRole::Bass, 33, 0), pad = track("pad", TrackRole::Pad, 89, 1), keys = track("keys", TrackRole::Piano, 0, 2);
    for (int b = 0; b < 4; ++b) {
        bass.notes.push_back({c.allocateId(), b * kBar, kBar, 33, 80});
        for (int p : {57, 60, 64}) pad.notes.push_back({c.allocateId(), b * kBar, kBar, p, 70});
        for (int k = 0; k < 4; ++k) keys.notes.push_back({c.allocateId(), b * kBar + k * 480, 480, 58 + 2 * (k % 3), 80});
    }
    Section s;
    s.label = "verse";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 4;
    c.sections.push_back(s);
    c.tracks = {bass, pad, keys};
    return c;
}

Composition bassSong() {
    Composition c;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) t.notes.push_back({c.allocateId(), b * kBar, 480, 40, 90});
    c.tracks.push_back(t);
    return c;
}

int undoDepth(StudioDocument& doc) {
    int n = 0;
    while (doc.canUndo()) {
        doc.undo();
        ++n;
    }
    for (int i = 0; i < n; ++i) doc.redo();
    return n;
}

const char* const kPanels[][2] = {
    {"actionShowTracks", "dockTracks"},           {"actionShowChords", "dockChords"},
    {"actionShowQuality", "dockQuality"},         {"actionShowVariations", "dockVariations"},
    {"actionShowModels", "dockModels"},           {"actionShowEvaluation", "dockEvaluation"},
    {"actionShowMgl", "dockMgl"},                 {"actionShowGenerators", "dockGenerators"},
    {"actionShowComposerSession", "dockComposerSession"}, {"actionShowProviderStudio", "dockProviderStudio"},
    {"actionShowJobs", "dockJobs"},               {"actionShowLibrary", "dockLibrary"},
};

// W7-43. Plant "rehide": the panel is hidden again right after its command, as a broken command would leave it.
QString checkPanels(bool plantRehide) {
    QTemporaryDir d;
    MainWindow w(options(d));
    w.show();
    if (!QTest::qWaitForWindowExposed(&w)) return "window: not exposed";
    w.document()->setComposition(lead(), "seed");
    const std::string before = canon(w.document()->comp());
    for (const auto& p : kPanels) {
        QAction* a = action(w, p[0]);
        auto* dock = w.findChild<QDockWidget*>(p[1]);
        if (!a || !dock) return QStringLiteral("panel %1: command or panel missing").arg(p[1]);
        dock->hide();
        settle();
        a->trigger();
        settle();
        if (plantRehide) dock->hide();
        settle();
        if (!dock->isVisible()) return QStringLiteral("panel %1 not visible after %2").arg(p[1], p[0]);
    }
    if (canon(w.document()->comp()) != before) return "song changed by opening panels";
    return {};
}

// W7-47. Plant "locked": every track locked, so the planner has nothing it may move.
QString checkRegisterPlanner(bool plantLocked) {
    QTemporaryDir d;
    MainWindow w(options(d));
    w.show();
    if (!QTest::qWaitForWindowExposed(&w)) return "window: not exposed";
    StudioDocument& doc = *w.document();
    doc.setComposition(crowded(plantLocked), "load");
    const std::string before = canon(doc.comp());
    const int depth = undoDepth(doc);
    QString failure;
    bool seen = false;
    std::size_t shownAfter = 0;
    // The planner is modal: a queued step answers it from inside its own event loop, and a guard closes any modal
    // left open so a dialog that misbehaves fails the test instead of hanging it.
    QTimer poll;
    QElapsedTimer t;
    t.start();
    QObject::connect(&poll, &QTimer::timeout, [&] {
        QWidget* modal = QApplication::activeModalWidget();
        auto* dlg = qobject_cast<RegisterPlannerDialog*>(modal);
        if (!dlg) {
            if (t.elapsed() > 5000) {
                failure = "planner did not open";
                poll.stop();
                if (modal) modal->close();
            }
            return;
        }
        poll.stop();
        seen = true;
        if (dlg->table()->rowCount() != 3) failure = QStringLiteral("planner lists %1 tracks, not 3").arg(dlg->table()->rowCount());
        else if (canon(doc.comp()) != before) failure = "opening the planner changed the song";
        else {
            shownAfter = dlg->plan().after.collidingNotes;
            QString why;
            if (!dlg->applyProposal(&why)) failure = "apply refused: " + why;
        }
        dlg->close();
    });
    poll.start(50);
    QAction* a = action(w, "actionRegisterPlanner");
    if (!a) return "Tools > Register planner missing";
    a->trigger();  // returns when the dialog closes
    poll.stop();
    settle();
    if (!failure.isEmpty()) return failure;
    if (!seen) return "planner did not open";
    if (canon(doc.comp()) == before) return "apply changed nothing";
    if (undoDepth(doc) != depth + 1) return "apply was not one undo step";
    if (arrange::registerCollisions(doc.comp()).collidingNotes != shownAfter) return "collisions differ from the shown after value";
    QAction* undo = action(w, "actionUndo");
    if (!undo || !undo->isEnabled()) return "Edit > Undo unavailable after apply";
    undo->trigger();
    settle();
    if (canon(doc.comp()) != before) return "Edit > Undo did not restore the song";
    return {};
}

// W7-54. Plant "configured-none": nothing configured and the automatic source, so no fallback is announced.
QString checkPreviewFallback(bool plantNothingConfigured) {
    QTemporaryDir d;
    if (!plantNothingConfigured) {  // the settings of an earlier start: the window reads them when it opens
        qt::AudioBackendSettings chosen;
        chosen.library = d.filePath("missing/libfluidsynth-3.dll");
        chosen.soundFont = d.filePath("missing/gm.sf2");
        chosen.source = exporter::InstrumentSource::FluidSynth;
        chosen.save(*qt::openUserSettings(options(d).settingsFile));
    }
    MainWindow w(options(d));
    w.show();
    if (!QTest::qWaitForWindowExposed(&w)) return "window: not exposed";
    w.document()->setComposition(lead(), "seed");
    InstrumentPreviewPanel* p = w.instrumentPreview();
    if (!p) return "instrument preview missing";
    auto* banner = p->findChild<QLabel*>("instrumentFallback");
    auto* source = p->findChild<QComboBox*>("instrumentSource");
    auto* lib = p->findChild<QLineEdit*>("fluidLibraryPath");
    auto* sf = p->findChild<QLineEdit*>("soundFontPath");
    if (!banner || !source || !lib || !sf) return "instrument preview controls missing";
    if (!plantNothingConfigured && (source->currentData().toString() != "fluidsynth" || lib->text().isEmpty() || sf->text().isEmpty()))
        return "the window did not read the instrument settings";
    settle();
    if (p->resolution().usingFluidSynth) return "FluidSynth reported in use although it is missing";
    QAction* play = action(w, "actionPlay");
    if (!play) return "Transport > Play/Pause missing";
    play->trigger();
    settle();
    const QString status = w.statusBar()->currentMessage();
    if (!status.contains("original oscillator synth")) return "status does not name the oscillator synth: " + status;
    if (!w.transport()->isPlaying()) return "the song does not play";
    if (banner->isHidden() || banner->text().isEmpty()) return "no fallback banner";
    if (!banner->text().contains("cannot be used")) return "fallback banner gives no reason: " + banner->text();
    if (QAction* stop = action(w, "actionStop")) stop->trigger();
    return {};
}

// W7-67. Plant "stale-preview": the person changes the candidate's bars after previewing, so the accept is refused.
QString checkCandidateDecisions(bool plantStale) {
    QTemporaryDir d;
    MainWindow w(options(d, d.filePath("song.mgworkspace")));
    w.setCloseDecider([] { return 1; });
    w.show();
    if (!QTest::qWaitForWindowExposed(&w)) return "window: not exposed";
    StudioDocument& doc = *w.document();
    if (!doc.attached()) return "the window is not on a song workspace";
    if (!doc.apply("seed", [](Composition& c) { c = bassSong(); return okStatus(); })) return "seed refused";
    if (!doc.flushAutosave()) return "seed not stored";
    ws::WorkspaceService& s = *doc.workspaceService();
    const auto base = s.snapshot("main").value();
    orch::NotePatch patch;
    patch.add = {orch::NoteAdd{"Bass", 43, 2 * kBar + 960, 240, 90}};
    const auto checked = orch::checkNotePatch(base.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), patch);
    const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    auto stored = orch::storeIngestedCandidate(s, ws::processIdGenerator(), task,
                                               orch::CandidateProvenance{"bass_specialist", "pp_fake0123456789", "qwen-label", true}, base,
                                               checked, ws::UtcTime{1700000000000});
    if (!stored.ok()) return "fixture candidate not stored: " + QString::fromStdString(stored.error().message);
    const std::string mainBefore = s.snapshot("main")->token.str();
    const std::size_t notesBefore = doc.comp().tracks.front().notes.size();

    QAction* a = action(w, "actionCandidateDecisions");
    if (!a) return "Edit > Candidate decisions missing";
    a->trigger();
    settle();
    auto* panel = w.findChild<CandidateDecisionsPanel*>();
    if (!panel || !panel->isVisible()) return "candidate decisions did not open";
    if (panel->candidateCount() != 1) return QStringLiteral("%1 candidates listed, not 1").arg(panel->candidateCount());
    if (!panel->selectRow(0)) return "candidate row not selectable";
    if (!panel->setTrackChecked("Bass", true)) return "candidate track not selectable";
    panel->setBars(3, 3);
    if (!panel->previewSelected() || !panel->previewSafe()) return "preview not safe: " + panel->detailText();
    if (s.snapshot("main")->token.str() != mainBefore) return "preview changed main";
    if (plantStale) {
        (void)doc.apply("person edit", [](Composition& c) {
            c.tracks.front().notes[2].pitch += 1;  // bar 3, the previewed bars
            return okStatus();
        });
        (void)doc.flushAutosave();
    }
    const std::string beforeAccept = s.snapshot("main")->token.str();
    if (!panel->acceptPreviewed()) return "accept refused: " + panel->statusText();
    settle();
    const auto head = s.snapshot("main").value();
    if (head.token.str() == beforeAccept) return "accept refused: main did not change";
    if (canon(doc.comp()) != canon(head.envelope.score)) return "the window does not show main's new version";
    if (doc.comp().tracks.front().notes.size() != notesBefore + 1) return "the accepted part is not in the window's song";
    const auto& bass = head.envelope.score.tracks.front().notes;
    if (std::none_of(bass.begin(), bass.end(), [](const Note& n) { return n.pitch == 43 && n.start == 2 * kBar + 960 && n.duration == 240 && n.velocity == 90; }))
        return "the candidate's note is not in main";
    return {};
}

void expectFlow(const char* row, const std::function<QString(bool)>& check, const char* plant, const QString& failurePrefix) {
    const QString ok = check(false);
    QVERIFY2(ok.isEmpty(), qPrintable(QStringLiteral("%1: %2").arg(row, ok)));
    const QString planted = check(true);
    qInfo("%s planted %s: %s", row, plant, qPrintable(planted.isEmpty() ? QStringLiteral("NOT caught") : planted));
    QVERIFY2(!planted.isEmpty(), qPrintable(QStringLiteral("%1: planted %2 was not caught").arg(row, plant)));
    QVERIFY2(planted.startsWith(failurePrefix), qPrintable(QStringLiteral("%1: planted %2 caught as '%3'").arg(row, plant, planted)));
}
}  // namespace

class TestWindowUserFlows : public QObject {
    Q_OBJECT
private slots:
    void viewPanelsOpenPanels() { expectFlow("W7-43", checkPanels, "rehide", "panel "); }
    void registerPlannerFromWindow() { expectFlow("W7-47", checkRegisterPlanner, "locked", "apply refused"); }
    void previewFallsBackWhenFluidSynthMissing() { expectFlow("W7-54", checkPreviewFallback, "configured-none", "no fallback banner"); }
    void candidateDecisionsFromWindow() { expectFlow("W7-67", checkCandidateDecisions, "stale-preview", "accept refused"); }
    // MG-3853 FR-005: "Open as draft" in the candidate browser makes that branch the window's; a branch that isn't there is
    // refused with its code, and the window stays where it is.
    void openAsDraftSwitchesTheBranch() {
        QTemporaryDir d;
        MainWindow::Options o = options(d, d.filePath("song.mgworkspace"));
        o.shell = QStringLiteral("studio2");
        MainWindow w(o);
        w.setCloseDecider([] { return 1; });
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        StudioDocument& doc = *w.document();
        QVERIFY(doc.attached());
        QVERIFY(doc.apply("seed", [](Composition& c) { c = bassSong(); return okStatus(); }));
        QVERIFY(doc.flushAutosave());
        QVERIFY(doc.workspaceService()->createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        CompareDock* compare = w.studioShell()->compareDock();
        QVERIFY(compare);
        QCOMPARE(doc.activeBranch(), QStringLiteral("main"));
        emit compare->draftOpenRequested(QStringLiteral("no-such-branch"));
        QCOMPARE(doc.activeBranch(), QStringLiteral("main"));
        QVERIFY2(w.statusBar()->currentMessage().contains("ws.switch.unknown"), qPrintable(w.statusBar()->currentMessage()));
        emit compare->draftOpenRequested(QStringLiteral("draft-1"));
        QCOMPARE(doc.activeBranch(), QStringLiteral("draft-1"));
        QVERIFY2(w.statusBar()->currentMessage().contains("Active branch: draft-1"), qPrintable(w.statusBar()->currentMessage()));
    }
};

MG_QTEST_MAIN(window_user_flows, TestWindowUserFlows)
#include "window_user_flows_test.moc"
