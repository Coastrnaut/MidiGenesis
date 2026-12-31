// MG-293 composer workbench (offscreen): the full native journey inside the studio main window
//   load plan -> lock material -> proposals -> select -> compare -> audition -> revise (locked refusal, then valid)
//   -> approve -> undo -> redo
// with the piece fingerprint (MG-159 revision of stored plan + piece), full JSON and the lock digest checked after
// every step. Oracles: the Qt-free core (independent applyTransaction on a project built from the stored plan) and
// fingerprints recorded before each step. Plans are original (tests/fixtures/mgl/workbench/plan.mgl).
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAccessible>
#include <QApplication>
#include <QAction>
#include <QComboBox>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QFile>
#include <QLineEdit>
#include <QLabel>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QScrollArea>
#include <QtTest>

#include <algorithm>

#include "composer_workbench.h"
#include "mainwindow.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/range.h"
#include "midigenesis/timeline/selection.h"
#include "studio_shell.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/workbench.h"

using namespace mg;
using namespace mg::gui;
namespace wb = mg::orch::wb;
namespace mgl = mg::mgl;

namespace {
QString fixtureText() {
    QFile f(QStringLiteral(MG_FIXTURE_DIR) + "/mgl/workbench/plan.mgl");
    if (!f.open(QIODevice::ReadOnly)) qFatal("fixture missing");
    return QString::fromUtf8(f.readAll()).remove(QLatin1Char('\r'));  // checkout may use CRLF
}
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
std::string dump(const Composition& c) { return toJson(c).dump(); }
// MG-3314 AC-5: what of the shared selection must survive a rejected proposal.
struct SelectionSnapshot {
    std::vector<StableId> tracks, notes;
    StableId active = 0;
    bool hasRange = false;
    Tick begin = 0, end = 0;
    std::vector<StableId> rangeTracks;
    bool operator==(const SelectionSnapshot&) const = default;
};
SelectionSnapshot snapshotOf(const tl::SharedSelection& s) {
    SelectionSnapshot o;
    o.tracks = s.tracks();
    o.notes = s.notes();
    o.active = s.activeTrack();
    if (s.range()) {
        o.hasRange = true;
        o.begin = s.range()->begin;
        o.end = s.range()->end;
        o.rangeTracks = s.range()->tracks;
    }
    return o;
}
int rowOfRole(ComposerWorkbench& w, const std::string& role) {
    for (std::size_t i = 0; i < w.proposals().size(); ++i)
        if (w.proposals()[i].role == role) return static_cast<int>(i);
    return -1;
}
struct State {
    std::string fp, json, locks;
};
State stateOf(const StudioDocument& d) { return {wb::fingerprint(d.comp()), dump(d.comp()), wb::lockDigest(d.comp())}; }
}  // namespace

class TestComposerWorkbench : public QObject {
    Q_OBJECT
private slots:
    void dockAndAccessibility();
    void fullJourneyPreservesUndoAndLocks();
    void approvalRequiresCurrentPreview();
    void invalidPlanAndNoPlan();
    void toolBrowserAndRoles();
    void reviseFormDiscardsPreview();
    void proposalChangesDropCandidateAudio();  // MG-518
    void rejectDropsTheProposal();             // MG-568 follow-up (KJ-F3/F4)
    void rejectKeepsTheSharedSelection();      // MG-3314 AC-5
    void outlineTellsSectionsOfOneNameApart();  // MG-3561
    void loadPlanKeepsRegionLock();             // MG-3933
    void comparisonNamesTheRegionLock();        // MG-3933
    void renamedPartBeforeLoad();               // MG-5374
};

// MG-5374: Load plan replaces the song at once, so the line about renamed or replaced parts stands under the text before the button is pressed.
void TestComposerWorkbench::renamedPartBeforeLoad() {
    const auto plan = [](const QStringList& names) {
        QString text = QStringLiteral("MGL 1\nKEY C_MAJOR\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n");
        for (const auto& name : names) text += QStringLiteral("TRACK %1 { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n").arg(name);
        return text;
    };
    QTemporaryDir d;
    MainWindow w(opts(d));
    auto* bench = w.composerWorkbench();
    const State first = stateOf(*w.document());
    QVERIFY(bench->loadPlanText(plan({"DRUMS", "BASS"}), 1));
    auto* input = bench->findChild<QPlainTextEdit*>("wbPlanInput");
    auto* line = bench->findChild<QLabel*>("wbRenamedParts");
    QVERIFY(input != nullptr);
    QVERIFY2(line != nullptr, "the workbench has no place for the line");
    QVERIFY(line->isHidden());
    const State before = stateOf(*w.document());
    const QString version = w.document()->revisionToken();
    const QString said = "Renamed or replaced: the song has DRUMS, this plan has BEATS instead. The engine notes of BEATS are drawn again.";

    input->setPlainText(plan({"BEATS", "BASS"}));
    QTRY_VERIFY_WITH_TIMEOUT(!line->isHidden(), 3000);
    QCOMPARE(line->text(), said);
    QCOMPARE(line->textFormat(), Qt::PlainText);
    auto* spoken = QAccessible::queryAccessibleInterface(line);
    QVERIFY(spoken != nullptr);
    QCOMPARE(spoken->text(QAccessible::Name), said);
    QVERIFY(bench->findChild<QPushButton*>("wbLoadPlan")->isEnabled());
    QCOMPARE(stateOf(*w.document()).json, before.json);
    QCOMPARE(w.document()->revisionToken(), version);

    // Two renamed parts: one line with all four names.
    input->setPlainText(plan({"BEATS", "LOW"}));
    const QString both = "Renamed or replaced: the song has DRUMS, BASS, this plan has BEATS, LOW instead. The engine notes of BEATS, LOW are drawn again.";
    QTRY_COMPARE_WITH_TIMEOUT(line->text(), both, 3000);
    QVERIFY(!line->isHidden());
    QCOMPARE(stateOf(*w.document()).json, before.json);

    // It goes away with its reason, and there is none for parts that are added, removed or moved, or for a text that isn't a plan.
    for (const auto& text : {plan({"DRUMS", "BASS"}), plan({"PAD", "DRUMS", "BASS"}), plan({"BASS"}), plan({"BASS", "DRUMS"}), QString("not a plan"), QString()}) {
        input->setPlainText(plan({"BEATS", "BASS"}));
        QTRY_VERIFY_WITH_TIMEOUT(!line->isHidden(), 3000);
        input->setPlainText(text);
        QTRY_VERIFY_WITH_TIMEOUT(line->isHidden(), 3000);
        QVERIFY(line->text().isEmpty());
    }
    input->setPlainText(plan({"BEATS", "BASS"}));
    QTRY_VERIFY_WITH_TIMEOUT(!line->isHidden(), 3000);
    bench->findChild<QPushButton*>("wbLoadPlan")->click();
    QTRY_VERIFY_WITH_TIMEOUT(line->isHidden(), 3000);
    // The line made no step of its own: the first Undo takes the new plan back, the second the plan before it.
    w.document()->undo();
    QCOMPARE(stateOf(*w.document()).json, before.json);
    w.document()->undo();
    QCOMPARE(stateOf(*w.document()).json, first.json);
}

void TestComposerWorkbench::dockAndAccessibility() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(w.composerWorkbench() != nullptr);
    auto* dock = w.findChild<QDockWidget*>("dockComposerWorkbench");
    QVERIFY(dock != nullptr);
    QCOMPARE(qobject_cast<QScrollArea*>(dock->widget())->widget(), static_cast<QWidget*>(w.composerWorkbench()));  // MG-534: panels sit in a scroll area
    QVERIFY(!dock->accessibleName().isEmpty());
    QVERIFY(w.findChild<QAction*>("actionComposerWorkbench") != nullptr);
    // the pre-existing docks are still there (no regression of the studio layout)
    QVERIFY(w.findChild<QDockWidget*>("dockMgl") != nullptr);
    QVERIFY(w.findChild<QDockWidget*>("instrumentPreviewDock") != nullptr);
    // every interactive control of the workbench (its own widgets; Qt-internal parts such as spin box editors, scroll
    // bars and header buttons excluded) has an object name and an accessible name
    int controls = 0;
    for (auto* c : w.composerWorkbench()->findChildren<QWidget*>()) {
        const bool interactive = qobject_cast<QAbstractButton*>(c) || qobject_cast<QLineEdit*>(c) || qobject_cast<QSpinBox*>(c) ||
                                 qobject_cast<QListWidget*>(c) || qobject_cast<QTableWidget*>(c) || qobject_cast<QTreeWidget*>(c) ||
                                 qobject_cast<QPlainTextEdit*>(c) || qobject_cast<QTabWidget*>(c) || qobject_cast<QComboBox*>(c);
        if (!interactive || c->objectName().startsWith("qt_")) continue;
        auto* p = c->parentWidget();
        bool internal = false;  // part of a composite Qt widget (e.g. the table corner button)
        for (; p && p != w.composerWorkbench(); p = p->parentWidget())
            if (qobject_cast<QTableWidget*>(p) || qobject_cast<QTreeWidget*>(p) || qobject_cast<QListWidget*>(p) || qobject_cast<QSpinBox*>(p) || qobject_cast<QTabBar*>(p) || qobject_cast<QComboBox*>(p)) internal = true;
        if (internal) continue;
        ++controls;
        QVERIFY2(c->objectName().startsWith("wb"), qPrintable(c->metaObject()->className() + QString(" '") + c->objectName() + "'"));
        QVERIFY2(!c->accessibleName().isEmpty(), qPrintable(c->metaObject()->className() + QString(" ") + c->objectName()));
    }
    QVERIFY(controls >= 20);
    // offline: the workbench owns no network access object
    QVERIFY(w.composerWorkbench()->findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestComposerWorkbench::fullJourneyPreservesUndoAndLocks() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioDocument* doc = w.document();
    ComposerWorkbench& wbp = *w.composerWorkbench();

    // 1. load plan: one undo step that stores the plan with the piece
    const State empty = stateOf(*doc);
    QVERIFY(wbp.loadPlanText(fixtureText(), 5));
    QVERIFY(doc->comp().metadata.count(wb::kPlanMetadataKey) == 1);
    QVERIFY(wbp.planView()->toPlainText().contains("HARMONY"));
    QCOMPARE(wbp.planView()->toPlainText().toStdString(), doc->comp().metadata.at(wb::kPlanMetadataKey));
    QVERIFY(wbp.outline()->topLevelItemCount() > 0);

    // 2. lock material through the studio document (separate undo steps)
    QVERIFY(doc->apply("Lock PAD", [](Composition& c) {
        for (auto& t : c.tracks)
            if (t.name == "PAD") t.locked = true;
        return okStatus();
    }));
    QVERIFY(doc->apply("Lock first BASS note", [](Composition& c) {
        for (auto& t : c.tracks)
            if (t.name == "BASS" && !t.notes.empty()) t.notes[0].locked = true;
        return okStatus();
    }));
    QVERIFY(doc->comp().chords.size() >= 2 && doc->comp().chords[1].locked);  // plan LOCK BAR 2
    const State base = stateOf(*doc);
    const std::string lockedSnapshot = wb::lockSnapshot(doc->comp());
    QVERIFY(lockedSnapshot.find("PAD") != std::string::npos);
    QVERIFY(wbp.outline()->findItems("locked", Qt::MatchContains | Qt::MatchRecursive).size() >= 2);

    auto unchanged = [&](const char* step) {
        const State s = stateOf(*doc);
        QVERIFY2(s.fp == base.fp && s.json == base.json, step);
    };

    // 3. proposals (no change)
    QVERIFY(wbp.generateProposals());
    unchanged("generate");
    QVERIFY(wbp.proposalList()->count() >= 4);
    for (const auto& p : wbp.proposals()) QCOMPARE(QString::fromStdString(p.provenance.label()), QStringLiteral("offline algorithmic (no model)"));
    QVERIFY(!wbp.approveButton()->isEnabled());

    // 4. select the combined revision proposal (harmony + expression), no change; approve refused without a preview
    const int row = rowOfRole(wbp, "revision_specialist");
    QVERIFY(row >= 0);
    wbp.selectProposal(row);
    unchanged("select");
    QVERIFY(!wbp.approveSelected());
    QCOMPARE(wbp.lastError(), QStringLiteral("workbench.no_preview"));
    unchanged("approve without preview");

    // 5. revise onto the locked chord bar -> compare refuses with the lock code, nothing changes
    {
        const auto& ops = wbp.proposals()[static_cast<std::size_t>(row)].transaction.ops;
        const auto it = std::find_if(ops.begin(), ops.end(), [](const mgl::TxOp& o) { return o.kind == mgl::TxOpKind::ReviseChord; });
        QVERIFY(it != ops.end());
        wb::OpRevision r;
        r.op = static_cast<std::size_t>(it - ops.begin());
        r.bar = 2;
        QVERIFY(wbp.reviseSelected(r));
        QVERIFY(!wbp.compareSelected());
        QVERIFY(wbp.compareView()->toPlainText().contains("mgl.tx.locked_chord"));
        QVERIFY(!wbp.approveButton()->isEnabled());
        unchanged("compare locked revision");
        QVERIFY(!wbp.approveSelected());
        QCOMPARE(wbp.lastError(), QStringLiteral("workbench.refused_preview"));
        unchanged("approve refused preview");
        // revise back to an unlocked bar with other chords
        wb::OpRevision back;
        back.op = r.op;
        back.bar = 3;
        back.chords = std::vector<std::string>{"Dm"};
        QVERIFY(wbp.reviseSelected(back));
    }

    // 6. compare (timed) and audition, no change
    QElapsedTimer timer;
    timer.start();
    QVERIFY(wbp.compareSelected());
    QVERIFY2(timer.elapsed() < 5000, "compare took too long");
    unchanged("compare");
    QVERIFY(wbp.approveButton()->isEnabled());
    QVERIFY(wbp.compareView()->toPlainText().contains("critic"));
    const wb::Preview pv0 = *wbp.currentPreview();
    QVERIFY(wbp.auditionCandidate());
    QVERIFY(w.player()->duration() > 0.0);
    // MG-512: the candidate owns the single transport and plays; a song edit does not interrupt it
    QCOMPARE(w.transport()->snapshot().owner, transport::TransportOwner::CandidateAudition);
    QCOMPARE(w.transport()->snapshot().label, pv0.proposalId);
    QVERIFY(w.transport()->isPlaying());
    w.transport()->invalidate(transport::TransportOwner::Song);
    QVERIFY(w.transport()->isPlaying());
    w.findChild<QAction*>("actionPlay")->trigger();  // main Play takes the transport from the candidate
    QCOMPARE(w.transport()->snapshot().owner, transport::TransportOwner::Song);
    QVERIFY(wbp.statusText().contains("another source took over"));
    QVERIFY(wbp.auditionCurrent());
    QCOMPARE(w.transport()->snapshot().owner, transport::TransportOwner::Song);  // the candidate was preempted
    QVERIFY(w.transport()->isPlaying());
    QVERIFY(wbp.statusText().contains("Auditioning the current piece"));  // own claim replaces the notice
    w.transport()->stop();
    unchanged("audition");
    const wb::Preview pv = *wbp.currentPreview();
    QCOMPARE(pv.beforeRevision, base.fp);

    // independent oracle: apply the revised transaction to a project built from the stored plan text
    mgl::Project q{*mgl::parseText(doc->comp().metadata.at(wb::kPlanMetadataKey)).document, doc->comp()};
    const mgl::Transaction tx = wbp.proposals()[static_cast<std::size_t>(row)].transaction;
    QVERIFY(mgl::applyTransaction(q, tx).ok);
    Composition oracle = q.score;
    oracle.metadata[wb::kPlanMetadataKey] = *mgl::formatText(q.plan).text;

    // 7. approve: exactly one undo step, equals preview and oracle, locks identical
    QVERIFY(wbp.approveSelected());
    const State after = stateOf(*doc);
    QVERIFY(after.fp != base.fp);
    QCOMPARE(after.fp, pv.afterRevision);
    QCOMPARE(after.json, dump(*pv.candidate));
    QCOMPARE(after.json, dump(oracle));
    QCOMPARE(after.locks, base.locks);
    QCOMPARE(wb::lockSnapshot(doc->comp()), lockedSnapshot);
    QVERIFY(wbp.planView()->toPlainText().contains("Dm"));
    QVERIFY(!wbp.approveButton()->isEnabled());  // the preview is stale now

    // 8. undo through the studio Edit menu: exact prior state; plan view follows
    auto* undo = w.findChild<QAction*>("actionUndo");
    auto* redo = w.findChild<QAction*>("actionRedo");
    QVERIFY(undo && redo);
    undo->trigger();
    {
        const State s = stateOf(*doc);
        QCOMPARE(s.fp, base.fp);
        QCOMPARE(s.json, base.json);
        QCOMPARE(s.locks, base.locks);
        QVERIFY(!wbp.planView()->toPlainText().contains("Dm"));
    }
    // 9. redo: exact approved state
    redo->trigger();
    {
        const State s = stateOf(*doc);
        QCOMPARE(s.fp, after.fp);
        QCOMPARE(s.json, after.json);
        QCOMPARE(s.locks, base.locks);
    }
    // 10. undo back past approval and locks to the load, and before it
    undo->trigger();
    undo->trigger();
    undo->trigger();
    undo->trigger();
    QCOMPARE(stateOf(*doc).json, empty.json);
}

void TestComposerWorkbench::approvalRequiresCurrentPreview() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioDocument* doc = w.document();
    ComposerWorkbench& wbp = *w.composerWorkbench();
    QVERIFY(wbp.loadPlanText(fixtureText(), 5));
    QVERIFY(wbp.generateProposals());
    const int row = rowOfRole(wbp, "expression_specialist");
    QVERIFY(row >= 0);
    wbp.selectProposal(row);
    QVERIFY(wbp.compareSelected());
    QVERIFY(wbp.approveButton()->isEnabled());
    // the piece changes after the preview: approval is refused as stale and nothing changes
    QVERIFY(doc->apply("Transpose MEL", [](Composition& c) {
        for (auto& t : c.tracks)
            if (t.name == "MEL")
                for (auto& n : t.notes) n.pitch += 1;
        return okStatus();
    }));
    QVERIFY(!wbp.approveButton()->isEnabled());
    const std::string before = dump(doc->comp());
    QVERIFY(!wbp.approveSelected());
    QCOMPARE(wbp.lastError(), QStringLiteral("workbench.stale_preview"));
    QCOMPARE(dump(doc->comp()), before);
    // undo of the unrelated edit makes the same preview current again (same fingerprint)
    doc->undo();
    QVERIFY(wbp.approveButton()->isEnabled());
    QVERIFY(wbp.approveSelected());
}

void TestComposerWorkbench::invalidPlanAndNoPlan() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioDocument* doc = w.document();
    ComposerWorkbench& wbp = *w.composerWorkbench();
    QVERIFY(wbp.planView()->toPlainText().isEmpty());
    QVERIFY(wbp.statusText().contains("no plan", Qt::CaseInsensitive));
    QVERIFY(!wbp.generateButton()->isEnabled());
    const std::string before = dump(doc->comp());
    const bool couldUndo = doc->canUndo();
    QVERIFY(!wbp.loadPlanText("MGL 1\nTRACK {", 1));
    QVERIFY(!wbp.diagnosticsText().isEmpty());
    QCOMPARE(dump(doc->comp()), before);
    QCOMPARE(doc->canUndo(), couldUndo);
    QVERIFY(!wbp.generateProposals());
}

void TestComposerWorkbench::toolBrowserAndRoles() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    ComposerWorkbench& wbp = *w.composerWorkbench();
    const auto reg = mcp::builtinRegistry();
    QCOMPARE(static_cast<std::size_t>(wbp.toolTable()->rowCount()), reg.size());
    QCOMPARE(wbp.visibleToolCount(), static_cast<int>(reg.size()));
    QCOMPARE(wbp.toolTable()->item(0, 0)->text().toStdString(), reg.tools().front()->name);
    wbp.toolFilter()->setText("mgl.validate");
    QVERIFY(wbp.visibleToolCount() >= 1);
    QVERIFY(wbp.visibleToolCount() < static_cast<int>(reg.size()));
    wbp.toolFilter()->setText("zz-no-such-tool");
    QCOMPARE(wbp.visibleToolCount(), 0);
    QCOMPARE(static_cast<std::size_t>(wbp.roleList()->count()), orch::builtinRoleProfiles().size());
}

void TestComposerWorkbench::reviseFormDiscardsPreview() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioDocument* doc = w.document();
    ComposerWorkbench& wbp = *w.composerWorkbench();
    QVERIFY(wbp.loadPlanText(fixtureText(), 5));
    QVERIFY(wbp.generateProposals());
    const int row = rowOfRole(wbp, "harmony_specialist");
    QVERIFY(row >= 0);
    wbp.selectProposal(row);
    QVERIFY(wbp.compareSelected());
    QVERIFY(wbp.approveButton()->isEnabled());
    const std::string before = dump(doc->comp());
    // the revise form: new chords for op 0 through the widgets
    wbp.reviseOpBox()->setValue(0);
    wbp.reviseChordsEdit()->setText("Em");
    QTest::mouseClick(wbp.reviseButton(), Qt::LeftButton);
    QVERIFY(!wbp.currentPreview().has_value());
    QVERIFY(!wbp.approveButton()->isEnabled());
    QCOMPARE(wbp.proposals()[static_cast<std::size_t>(row)].transaction.ops[0].chords, std::vector<std::string>{"Em"});
    QCOMPARE(dump(doc->comp()), before);
    // a field that does not fit the op kind is refused
    wbp.reviseChordsEdit()->clear();
    wbp.reviseSeedBox()->setValue(42);
    QTest::mouseClick(wbp.reviseButton(), Qt::LeftButton);
    QCOMPARE(wbp.lastError(), QStringLiteral("workbench.revise.not_applicable"));
    wbp.reviseSeedBox()->setValue(0);
    // mute through the form: refused on a revise_chord op, accepted on the expression proposal's adjust_track op
    wbp.reviseMuteBox()->setCurrentIndex(1);
    QTest::mouseClick(wbp.reviseButton(), Qt::LeftButton);
    QCOMPARE(wbp.lastError(), QStringLiteral("workbench.revise.not_applicable"));
    {
        const int expr = rowOfRole(wbp, "expression_specialist");
        QVERIFY(expr >= 0);
        wbp.selectProposal(expr);
        wbp.reviseOpBox()->setValue(0);
        QTest::mouseClick(wbp.reviseButton(), Qt::LeftButton);
        QVERIFY(wbp.lastError().isEmpty());
        QVERIFY(wbp.proposals()[static_cast<std::size_t>(expr)].transaction.ops[0].mute.value_or(false));
        QCOMPARE(dump(doc->comp()), before);
        wbp.reviseMuteBox()->setCurrentIndex(0);
        wbp.selectProposal(row);
    }
    QVERIFY(wbp.compareSelected());
    QVERIFY(wbp.approveSelected());
    QVERIFY(doc->comp().metadata.at(wb::kPlanMetadataKey).find("Em") != std::string::npos);
}

// MG-518: audio rendered for proposal candidates is cached under the proposal; a new proposal set, a revision and an
// approval drop every candidate entry, and a candidate entry is never served as the song.
void TestComposerWorkbench::proposalChangesDropCandidateAudio() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    ComposerWorkbench& wbp = *w.composerWorkbench();
    auto cache = w.transport()->renderCache();
    auto candidates = [&] { return cache->invalidatePrefix("candidate:"); };  // counts and drops
    QVERIFY(wbp.loadPlanText(fixtureText(), 5));
    QVERIFY(wbp.generateProposals());
    int row = rowOfRole(wbp, "harmony_specialist");
    QVERIFY(row >= 0);
    wbp.selectProposal(row);
    QVERIFY(wbp.compareSelected());
    QVERIFY(wbp.auditionCandidate());
    QCOMPARE(cache->stats().entries, std::size_t(1));
    QVERIFY(wbp.generateProposals());  // a new proposal set
    QCOMPARE(candidates(), std::size_t(0));
    row = rowOfRole(wbp, "harmony_specialist");
    wbp.selectProposal(row);
    QVERIFY(wbp.compareSelected());
    QVERIFY(wbp.auditionCandidate());
    wb::OpRevision r;
    r.op = 0;
    r.chords = std::vector<std::string>{"Em"};
    QVERIFY(wbp.reviseSelected(r));  // a revision
    QCOMPARE(candidates(), std::size_t(0));
    QVERIFY(wbp.compareSelected());
    QVERIFY(wbp.auditionCandidate());
    const int songRenders = w.transport()->renderCount();
    QVERIFY(wbp.approveSelected());  // an approval
    QCOMPARE(candidates(), std::size_t(0));
    QVERIFY(wbp.auditionCurrent());  // the approved piece is rendered as song audio, not served from the candidate
    QCOMPARE(w.transport()->renderCount(), songRenders + 1);
}

// MG-568 follow-up (KJ-F3/F4): a Reject button next to Approve, reachable by Tab, removes the selected proposal (song
// unchanged, no undo step) and is disabled without a selection.
void TestComposerWorkbench::rejectDropsTheProposal() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioDocument* doc = w.document();
    ComposerWorkbench& wbp = *w.composerWorkbench();
    QVERIFY(wbp.rejectButton() != nullptr);
    QCOMPARE(wbp.rejectButton()->objectName(), QStringLiteral("wbReject"));
    QVERIFY(wbp.rejectButton()->accessibleName().contains(QStringLiteral("Reject")));
    QVERIFY(wbp.rejectButton()->focusPolicy() & Qt::TabFocus);
    QVERIFY(wbp.loadPlanText(fixtureText(), 5));
    QVERIFY(wbp.generateProposals());
    QVERIFY(!wbp.rejectButton()->isEnabled());
    QVERIFY(!wbp.rejectSelected());
    QCOMPARE(wbp.lastError(), QStringLiteral("workbench.no_selection"));
    const int row = rowOfRole(wbp, "expression_specialist");
    QVERIFY(row >= 0);
    const std::string id = wbp.proposals()[std::size_t(row)].id;
    wbp.selectProposal(row);
    QVERIFY(wbp.compareSelected());
    QVERIFY(wbp.rejectButton()->isEnabled());
    const std::string before = dump(doc->comp());
    const std::size_t count = wbp.proposals().size();
    QVERIFY(wbp.rejectSelected());
    QCOMPARE(dump(doc->comp()), before);
    QCOMPARE(wbp.proposals().size(), count - 1);
    QCOMPARE(wbp.proposalList()->count(), int(count - 1));
    for (const auto& p : wbp.proposals()) QVERIFY(p.id != id);
    QVERIFY(!wbp.currentPreview().has_value());
    QVERIFY(!wbp.approveButton()->isEnabled());
    QVERIFY(wbp.statusText().contains(QStringLiteral("Rejected")));
}

// MG-3314 AC-5 (CX016-0060): a keyboard user rejects a proposal without losing the shared selection. In the Studio 2.0
// shell (whose selection the roll and timeline write) one track, the active track, two notes and bars 1-2 are
// selected; Reject is reached by focus and pressed with Space; the proposal goes, the selection stays identical and the
// focus stays in the workbench. A planted changed selection is refused by the same comparison.
void TestComposerWorkbench::rejectKeepsTheSharedSelection() {
    QTemporaryDir d;
    MainWindow::Options o = opts(d);
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("sel.mgworkspace");
    o.extensionDir = d.filePath("extensions");
    MainWindow w(o);
    QVERIFY(w.studioShell() != nullptr);
    {
        // A song with two tracks of four notes each (the starting song has no notes to select).
        Composition seed = w.document()->comp();
        for (int k = 0; k < 2; ++k) {
            Track tr;
            tr.id = seed.allocateId();
            tr.name = k == 0 ? "Sel Bass" : "Sel Keys";
            tr.role = k == 0 ? TrackRole::Bass : TrackRole::Piano;
            tr.channel = 10 + k;
            for (int i = 0; i < 4; ++i) {
                Note n;
                n.id = seed.allocateId();
                n.start = i * 1920;
                n.duration = 480;
                n.pitch = 40 + 20 * k + i;
                tr.notes.push_back(n);
            }
            seed.tracks.push_back(tr);
        }
        w.document()->setComposition(seed, "seed");
    }
    ComposerWorkbench& wbp = *w.composerWorkbench();
    tl::SharedSelection& sel = w.studioShell()->selection();
    const Composition& c = w.document()->comp();
    QVERIFY(c.tracks.size() >= 2);
    const Track& t0 = c.tracks[c.tracks.size() - 2];
    const Track& t1 = c.tracks.back();
    QVERIFY(sel.selectTrack(t0.id));
    QVERIFY(sel.activeTrack() == t0.id || sel.setActiveTrack(t0.id));
    QVERIFY(sel.setNotes({t0.notes[0].id, t1.notes[0].id}));
    auto tlm = tl::Timeline::build(c);
    QVERIFY(tlm.ok());
    auto scope = tl::selectBars(tlm.value(), c, 0, 2);
    QVERIFY(scope.ok());
    QVERIFY(sel.setRange(scope.value()));
    const SelectionSnapshot before = snapshotOf(sel);
    QVERIFY(before.hasRange && before.notes.size() == 2 && before.active == t0.id);

    QVERIFY(wbp.loadPlanText(fixtureText(), 5));
    QVERIFY(wbp.generateProposals());
    const int row = rowOfRole(wbp, "expression_specialist");
    QVERIFY(row >= 0);
    const std::string id = wbp.proposals()[std::size_t(row)].id;
    wbp.selectProposal(row);
    QVERIFY(wbp.compareSelected());
    const std::size_t count = wbp.proposals().size();
    QVERIFY(wbp.rejectButton()->isEnabled());
    wbp.rejectButton()->setFocus(Qt::TabFocusReason);
    // The selection the person holds when they press Reject. (Generating and comparing proposals before this narrows
    // the range's track list to the tracks that are lanes; tracks, active track, notes and bar span are kept.)
    const SelectionSnapshot beforeReject = snapshotOf(sel);
    QVERIFY(beforeReject.tracks == before.tracks && beforeReject.active == before.active && beforeReject.notes == before.notes);
    QVERIFY(beforeReject.hasRange && beforeReject.begin == before.begin && beforeReject.end == before.end);
    QTest::keyClick(wbp.rejectButton(), Qt::Key_Space);
    QCOMPARE(wbp.proposals().size(), count - 1);
    for (const auto& p : wbp.proposals()) QVERIFY(p.id != id);
    QVERIFY(snapshotOf(sel) == beforeReject);
    QWidget* focus = QApplication::focusWidget();
    QVERIFY(focus == nullptr || focus == &wbp || wbp.isAncestorOf(focus) || !w.isActiveWindow());
    // Planted: a selection that lost its notes is not the same selection.
    SelectionSnapshot lost = beforeReject;
    lost.notes.clear();
    QVERIFY(!(lost == beforeReject));
}

// The song holds two sections "B": the one at bar 1 is locked, the plan's own B at bar 3 is not.
void TestComposerWorkbench::outlineTellsSectionsOfOneNameApart() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioDocument* doc = w.document();
    ComposerWorkbench& wbp = *w.composerWorkbench();
    QVERIFY(wbp.loadPlanText(fixtureText(), 5));
    auto rows = [&] {
        QStringList out;
        for (int i = 0; i < wbp.outline()->topLevelItem(0)->childCount(); ++i) out << wbp.outline()->topLevelItem(0)->child(i)->text(0);
        return out;
    };
    QCOMPARE(rows(), (QStringList{"A (2 bars)", "B (2 bars)"}));
    QVERIFY(doc->apply("Lock B", [](Composition& c) {
        c.sections[0].label = "B";
        c.sections[0].locked = true;
        return okStatus();
    }));
    QCOMPARE(rows(), (QStringList{"A (2 bars)", "B, bar 3 (2 bars)"}));
    QVERIFY(doc->apply("Lock the other B", [](Composition& c) {
        c.sections[1].locked = true;
        return okStatus();
    }));
    QCOMPARE(rows(), (QStringList{"A (2 bars)", "B, bar 3 (2 bars) locked"}));
}

namespace {
// MG-3933: bar 3 of `name` as a region lock.
bool lockBar3(StudioDocument& doc, const std::string& name) {
    return doc.apply("Lock bar 3", [&](Composition& c) {
        RegionLock l;
        l.id = "rl1";
        l.start = c.timeMap.barToTick(2);  // not from the PPQ of the plan: the song has its own
        l.end = c.timeMap.barToTick(3);
        l.reason = "approved riff";
        for (const auto& t : c.tracks)
            if (t.name == name) l.tracks = {t.id};
        return setRegionLocks(c, {l});
    });
}
}  // namespace

// MG-3933: Load plan over a song whose only lock is a region lock, in a classic song and in a song folder.
void TestComposerWorkbench::loadPlanKeepsRegionLock() {
    const QString first = fixtureText().remove("; LOCK BAR 2");
    const QString otherBass = QString(first).replace("C2..C3", "C3..C4"), otherLead = QString(first).replace("C5 E5 G5", "C5 D5 G5");
    QVERIFY(otherBass != first && otherLead != first);
    for (const bool inFolder : {false, true}) {
        QTemporaryDir d, folder;
        MainWindow w(opts(d));
        StudioDocument* doc = w.document();
        ComposerWorkbench& wbp = *w.composerWorkbench();
        if (inFolder) QVERIFY(doc->attachWorkspace(folder.path(), "Region").ok());
        QVERIFY2(wbp.loadPlanText(first, 5), qPrintable(wbp.statusText()));
        QVERIFY(lockBar3(*doc, "BASS"));
        const std::string locked = dump(doc->comp());
        const QString version = doc->revisionToken();
        const std::string record = wb::lockSnapshot(doc->comp());

        QVERIFY(!wbp.loadPlanText(otherBass, 5));
        QCOMPARE(wbp.lastError(), QStringLiteral("workbench.bad_plan"));
        QVERIFY2(wbp.statusText().contains("region lock rl1"), qPrintable(wbp.statusText()));
        QVERIFY(wbp.diagnosticsText().contains("locks.refused"));
        QCOMPARE(dump(doc->comp()), locked);
        QCOMPARE(doc->revisionToken(), version);

        QVERIFY2(wbp.loadPlanText(otherLead, 5), qPrintable(wbp.statusText()));
        QVERIFY(dump(doc->comp()) != locked);
        QCOMPARE(wb::lockSnapshot(doc->comp()), record);
    }
}

// MG-3933: a chord proposal moved to a locked bar is refused where the person compares, with the lock named.
void TestComposerWorkbench::comparisonNamesTheRegionLock() {
    // One section, so that bar 3 of the harmony is bar 3 of the song (each section starts the harmony again). The bass is
    // locked, not the pad: the pad is voiced as a whole, so another chord in bar 4 moves its notes in bar 3 too.
    const QString plan = fixtureText().replace("SECTION A 2 BARS", "SECTION A 4 BARS").remove("SECTION B 2 BARS { ENERGY 0.7 }\n");
    QVERIFY(plan.contains("A 4 BARS") && !plan.contains("SECTION B"));
    for (const bool inFolder : {false, true}) {
        QTemporaryDir d, folder;
        MainWindow w(opts(d));
        StudioDocument* doc = w.document();
        ComposerWorkbench& wbp = *w.composerWorkbench();
        if (inFolder) QVERIFY(doc->attachWorkspace(folder.path(), "Region").ok());
        QVERIFY(wbp.loadPlanText(plan, 5));
        QVERIFY(lockBar3(*doc, "BASS"));
        const std::string locked = dump(doc->comp());
        const std::string record = wb::lockSnapshot(doc->comp());
        QVERIFY2(wbp.generateProposals(), qPrintable(wbp.statusText()));
        const int row = rowOfRole(wbp, "harmony_specialist");
        QVERIFY(row >= 0);
        wbp.selectProposal(row);
        wb::OpRevision onLockedBar;
        onLockedBar.bar = 3;
        onLockedBar.chords = std::vector<std::string>{"Dm"};
        QVERIFY(wbp.reviseSelected(onLockedBar));
        QVERIFY(!wbp.compareSelected());
        QVERIFY2(wbp.compareView()->toPlainText().contains("region lock rl1"), qPrintable(wbp.compareView()->toPlainText()));
        QVERIFY(!wbp.approveButton()->isEnabled());
        QVERIFY(!wbp.approveSelected());
        QCOMPARE(dump(doc->comp()), locked);

        wb::OpRevision onFreeBar;
        onFreeBar.bar = 4;
        QVERIFY(wbp.reviseSelected(onFreeBar));
        QVERIFY2(wbp.compareSelected(), qPrintable(wbp.compareView()->toPlainText()));
        QVERIFY(wbp.approveButton()->isEnabled());
        QVERIFY2(wbp.approveSelected(), qPrintable(wbp.statusText()));
        QVERIFY(dump(doc->comp()) != locked);
        QCOMPARE(wb::lockSnapshot(doc->comp()), record);
    }
}

MG_QTEST_MAIN(test_composer_workbench, TestComposerWorkbench)
#include "test_composer_workbench.moc"
