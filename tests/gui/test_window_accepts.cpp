// The window's ways to two accepts (offscreen, offline, no provider): each case goes the person's way, checks the text
// the person sees and what is stored, and where it stores opens the song again in a new window.
//   developEditReport (MG-3022 FR-005): Develop an idea > answer > Accept says that exactly the notes seen were changed.
//   refusedAcceptReport (MG-3022 FR-003): another writer was first: the report says that the song is as it was.
//   combinedAcceptance (MG-3359): Edit > Candidate decisions...: a part of two candidates each, Preview combined names
//     both, Accept combined stores one version with both parts; an overlap is refused; Undo after the reopen.
//   combinedAfterAnotherWriter (MG-3359 FR-005, MG-5370): a newer version of the branch is named before anything is stored.
#include "mg_test_main.h"
#include <QAction>
#include <QPushButton>
#include <QLabel>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>
#include <memory>

#include "candidate_decisions_panel.h"
#include "develop_idea_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "studio_shell.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr Tick kBar = 1920;

MainWindow::Options options(const QTemporaryDir& d, const QString& workspace, bool studio2 = false) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = workspace;
    if (studio2) o.shell = QStringLiteral("studio2");
    return o;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
std::string canon(const Composition& c) { return toJson(c).dump(); }
QAction* action(MainWindow& w, const char* name) { return w.findChild<QAction*>(name); }

std::unique_ptr<MainWindow> openWindow(const QTemporaryDir& d, const QString& workspace, bool studio2 = false) {
    auto w = std::make_unique<MainWindow>(options(d, workspace, studio2));
    w->setCloseDecider([] { return 1; });
    w->show();
    if (!QTest::qWaitForWindowExposed(w.get()) || !w->document()->attached()) return nullptr;
    settle();
    return w;
}

Composition bassSong() {
    Composition c;
    c.title = "Window accepts";
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) t.notes.push_back({c.allocateId(), b * kBar, 480, 40, 90});
    c.tracks.push_back(t);
    return c;
}
bool storeEdit(StudioDocument& doc, const QString& label, const std::function<void(Composition&)>& f) {
    return doc.apply(label, [&](Composition& c) { f(c); return okStatus(); }) && doc.flushAutosave();
}
std::size_t versions(ws::WorkspaceService& s, const std::string& branch = "main") {
    auto h = s.history(branch, 1000);
    return h.ok() ? h->size() : 0;
}
// Another writer stores a version of main in which the first note of the first track has another pitch.
bool otherWriterMovesNote(ws::WorkspaceService& s, int pitch) {
    auto b = ws::DocumentBridge::attach(s, "main");
    if (!b.ok()) return false;
    Composition c = b->score();
    c.tracks[0].notes[0].pitch = pitch;
    return b->edit(c, "another writer").ok();
}
// A song with three lead notes in bar 1.
bool storeLeadSong(StudioDocument& doc) {
    return storeEdit(doc, "seed", [](Composition& c) {
        c = Composition{};
        c.title = "answer";
        c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
        Track lead;
        lead.id = c.allocateId();
        lead.name = "Lead";
        lead.role = TrackRole::Lead;
        for (int i = 0; i < 3; ++i) lead.notes.push_back({c.allocateId(), static_cast<Tick>(i) * 480, 480, 60 + 2 * i, 90});
        c.tracks.push_back(lead);
    });
}
// Develop an idea > Answer: the answer of bar 1 at bar 3, 5 semitones up, as a pending proposal.
void proposeAnswer(DevelopIdeaPanel* panel) {
    panel->findChild<QSpinBox*>("developAnswerFrom")->setValue(1);
    panel->findChild<QSpinBox*>("developAnswerTo")->setValue(1);
    panel->findChild<QSpinBox*>("developAnswerAt")->setValue(3);
    panel->findChild<QSpinBox*>("developAnswerInterval")->setValue(5);
    panel->findChild<QPushButton*>("developAnswer")->click();
}
// Two stored candidates: a new bass note in bar 3 (the lower version) and one in bar 5.
bool storeCandidates(ws::WorkspaceService& s) {
    const auto base = s.snapshot("main").value();
    for (int bar : {3, 5}) {
        orch::NotePatch patch;
        patch.add = {orch::NoteAdd{"Bass", 43 + bar, (bar - 1) * kBar + 960, 240, 90}};
        const auto checked = orch::checkNotePatch(base.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), patch);
        const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        auto c = orch::storeIngestedCandidate(s, ws::processIdGenerator(), task,
                                              orch::CandidateProvenance{"bass_specialist", "pp_fake0123456789", "qwen-label", true}, base,
                                              checked, ws::UtcTime{1700000000000 + bar});
        if (!c.ok()) return false;
    }
    return true;
}
}  // namespace

class TestWindowAccepts : public QObject {
    Q_OBJECT
private slots:
    void developEditReport();
    void refusedAcceptReport();
    void combinedAcceptance();
    void combinedAfterAnotherWriter();
};

void TestWindowAccepts::developEditReport() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    std::size_t stored = 0;
    std::string head;
    {
        auto w = openWindow(d, song, true);
        QVERIFY(w);
        StudioDocument& doc = *w->document();
        QVERIFY(storeLeadSong(doc));
        DevelopIdeaPanel* panel = w->studioShell()->developIdeaPanel();
        QVERIFY(panel);
        proposeAnswer(panel);
        QVERIFY2(panel->proposalState() == QStringLiteral("pending"), qPrintable(panel->statusLabel()->text()));
        QVERIFY(!panel->editReportLabel()->isVisible());
        ws::WorkspaceService& s = *doc.workspaceService();
        const std::size_t before = versions(s);
        panel->acceptButton()->click();
        settle();
        QVERIFY2(panel->proposalState() == QStringLiteral("accepted"), qPrintable(panel->statusLabel()->text()));
        QCOMPARE(panel->editReportLabel()->text(),
                 QStringLiteral("The accept changed exactly the notes you saw. Notes proposed: 3 added, 0 removed, 0 altered. Notes changed in the song: 3."));
        QVERIFY(panel->editReportLabel()->isVisible());
        QVERIFY(panel->editReportLabel()->accessibleDescription().contains(QStringLiteral("What the last accept changed")));
        QCOMPARE(versions(s), before + 1);
        stored = doc.comp().tracks[0].notes.size();
        QCOMPARE(stored, std::size_t{6});
        head = s.snapshot("main")->token.str();
    }
    auto w = openWindow(d, song, true);
    QVERIFY(w);
    QCOMPARE(w->document()->comp().tracks[0].notes.size(), stored);
    QCOMPARE(w->document()->workspaceService()->snapshot("main")->token.str(), head);
}

// MG-3022 FR-003: another window changed the song first: the report says that nothing was changed; a new proposal ends it.
void TestWindowAccepts::refusedAcceptReport() {
    QTemporaryDir d;
    auto w = openWindow(d, d.filePath("song.mgworkspace"), true);
    QVERIFY(w);
    StudioDocument& doc = *w->document();
    QVERIFY(storeLeadSong(doc));
    DevelopIdeaPanel* panel = w->studioShell()->developIdeaPanel();
    QVERIFY(panel);
    proposeAnswer(panel);
    QVERIFY2(panel->proposalState() == QStringLiteral("pending"), qPrintable(panel->statusLabel()->text()));
    ws::WorkspaceService& s = *doc.workspaceService();
    QVERIFY(otherWriterMovesNote(s, 72));
    const std::string theirs = s.snapshot("main")->token.str();
    panel->acceptButton()->click();
    settle();
    QCOMPARE(s.snapshot("main")->token.str(), theirs);
    QCOMPARE(panel->editReportLabel()->text(),
             QStringLiteral("Notes proposed: 3 added, 0 removed, 0 altered. This accept changed nothing in the song."));
    QVERIFY(panel->editReportLabel()->isVisible());
    QVERIFY(panel->repropose() || panel->answerMotif());
    QVERIFY(!panel->editReportLabel()->isVisible());
}

// MG-3359: Edit > Candidate decisions... > Add part to combination (twice) > Preview combined > Accept combined.
void TestWindowAccepts::combinedAcceptance() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    std::string head;
    Composition expected;
    {
        auto w = openWindow(d, song);
        QVERIFY(w);
        StudioDocument& doc = *w->document();
        QVERIFY(storeEdit(doc, "seed", [](Composition& c) { c = bassSong(); }));
        ws::WorkspaceService& s = *doc.workspaceService();
        QVERIFY(storeCandidates(s));
        const std::size_t before = versions(s), notes = doc.comp().tracks[0].notes.size();
        action(*w, "actionCandidateDecisions")->trigger();
        settle();
        auto* panel = w->findChild<CandidateDecisionsPanel*>();
        QVERIFY(panel && panel->isVisible());
        QCOMPARE(panel->candidateCount(), 2);
        auto* add = panel->findChild<QPushButton*>("candidateDecisionsAddPart");
        auto* preview = panel->findChild<QPushButton*>("candidateDecisionsPreviewCombined");
        auto* accept = panel->findChild<QPushButton*>("candidateDecisionsAcceptCombined");
        QVERIFY(add && preview && accept);
        QCOMPARE(add->text(), QStringLiteral("Add part to combination"));
        QCOMPARE(preview->text(), QStringLiteral("Preview combined"));
        QCOMPARE(accept->text(), QStringLiteral("Accept combined"));
        const int first = panel->candidates()[0].sequence < panel->candidates()[1].sequence ? 0 : 1;
        // FR-002/SC-002: the same bar of the same track twice overlaps; the preview names it and nothing can be accepted.
        auto* clear = panel->findChild<QPushButton*>("candidateDecisionsClearParts");
        QVERIFY(clear);
        QVERIFY(panel->selectRow(first));
        QVERIFY(panel->setTrackChecked("Bass", true));
        panel->setBars(3, 3);
        add->click();
        add->click();
        preview->click();
        QVERIFY2(!panel->combinationSafe(), qPrintable(panel->detailText()));
        QCOMPARE(panel->statusText(), QStringLiteral("These parts cannot be accepted together; see the problems in the details."));
        QVERIFY(!accept->isEnabled());
        QCOMPARE(versions(s), before);
        clear->click();
        QCOMPARE(panel->combinationSize(), 0);
        for (int row : {first, 1 - first}) {
            QVERIFY(panel->selectRow(row));
            QVERIFY(panel->setTrackChecked("Bass", true));
            const int bar = row == first ? 3 : 5;
            panel->setBars(bar, bar);
            QVERIFY(add->isEnabled());
            add->click();
        }
        QCOMPARE(panel->combinationSize(), 2);
        QCOMPARE(panel->statusText(), QStringLiteral("2 part(s) in the combination. Preview combined shows the result; nothing is saved."));
        QVERIFY(!accept->isEnabled());
        preview->click();
        QVERIFY2(panel->combinationSafe(), qPrintable(panel->detailText()));
        QCOMPARE(panel->statusText(), QStringLiteral("Combined preview ready: nothing has been saved. Accept combined takes exactly this."));
        QCOMPARE(versions(s), before);  // preview stored nothing
        QVERIFY(accept->isEnabled());
        accept->click();
        settle();
        QCOMPARE(panel->statusText(), QStringLiteral("Parts accepted together as a new version."));
        QVERIFY2(panel->detailText().startsWith(QStringLiteral("Accepted 2 part(s) together as version ")), qPrintable(panel->detailText()));
        QCOMPARE(versions(s), before + 1);
        QCOMPARE(doc.comp().tracks[0].notes.size(), notes + 2);
        QCOMPARE(canon(doc.comp()), canon(s.snapshot("main")->envelope.score));
        head = s.snapshot("main")->token.str();
        expected = doc.comp();
    }
    auto w = openWindow(d, song);
    QVERIFY(w);
    QCOMPARE(canon(w->document()->comp()), canon(expected));
    QCOMPARE(w->document()->workspaceService()->snapshot("main")->token.str(), head);
    // FR-007: Edit > Undo after the reopen takes the combined acceptance back to the exact song before it.
    QAction* undo = action(*w, "actionUndo");
    QVERIFY(undo && undo->isEnabled());
    undo->trigger();
    settle();
    QCOMPARE(w->document()->comp().tracks[0].notes.size(), expected.tracks[0].notes.size() - 2);
}

// MG-5370's rule for a combination: a version that another writer stored after the preview is shown and named, this press
// stores nothing, and the next one takes the new preview, with the other writer's change kept.
void TestWindowAccepts::combinedAfterAnotherWriter() {
    QTemporaryDir d;
    auto w = openWindow(d, d.filePath("song.mgworkspace"));
    QVERIFY(w);
    StudioDocument& doc = *w->document();
    QVERIFY(storeEdit(doc, "seed", [](Composition& c) { c = bassSong(); }));
    ws::WorkspaceService& s = *doc.workspaceService();
    QVERIFY(storeCandidates(s));
    action(*w, "actionCandidateDecisions")->trigger();
    settle();
    auto* panel = w->findChild<CandidateDecisionsPanel*>();
    QVERIFY(panel);
    QCOMPARE(panel->candidateCount(), 2);
    const int first = panel->candidates()[0].sequence < panel->candidates()[1].sequence ? 0 : 1;
    for (int row : {first, 1 - first}) {
        QVERIFY(panel->selectRow(row));
        QVERIFY(panel->setTrackChecked("Bass", true));
        const int bar = row == first ? 3 : 5;
        panel->setBars(bar, bar);
        QVERIFY(panel->addPart());
    }
    QVERIFY(panel->previewCombination());
    QVERIFY2(panel->combinationSafe(), qPrintable(panel->detailText()));
    QVERIFY(otherWriterMovesNote(s, 52));
    const std::string theirs = s.snapshot("main")->token.str();
    const std::size_t notes = doc.comp().tracks[0].notes.size();
    auto* accept = panel->findChild<QPushButton*>("candidateDecisionsAcceptCombined");
    accept->click();
    settle();
    QCOMPARE(s.snapshot("main")->token.str(), theirs);
    QVERIFY2(panel->statusText().startsWith(QStringLiteral("Branch main has a new version, so the preview was made again. Nothing was accepted.")),
             qPrintable(panel->statusText()));
    QVERIFY2(panel->detailText().contains(QStringLiteral("Branch main changed since this window last showed it:")), qPrintable(panel->detailText()));
    QCOMPARE(doc.comp().tracks[0].notes[0].pitch, 52);  // the window shows the other writer's change
    QVERIFY(accept->isEnabled());
    accept->click();
    settle();
    QCOMPARE(panel->statusText(), QStringLiteral("Parts accepted together as a new version."));
    QCOMPARE(doc.comp().tracks[0].notes.size(), notes + 2);
    QCOMPARE(doc.comp().tracks[0].notes[0].pitch, 52);
}

MG_QTEST_MAIN(test_window_accepts, TestWindowAccepts)
#include "test_window_accepts.moc"
