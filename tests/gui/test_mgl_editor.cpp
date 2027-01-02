// MG-162 MGL studio editor (offscreen): typed valid and invalid edits, diagnostics with caret jumps, format, preview, apply ->
// undo -> redo with exact composition comparison, and refusals (invalid plan, stale preview, locked track) that change nothing.
// Oracles: direct core calls (checkPlan / compile with the same seed) and hand-written expectations. Plans are original.
// Slots are defined out of line (moc and raw strings inside the class body do not mix).
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QAccessible>
#include <QCompleter>
#include <QDockWidget>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextLayout>
#include <QScrollArea>
#include <QtTest>

#include <algorithm>

#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;
using namespace mg::gui;
namespace mgl = mg::mgl;

namespace {
const char* kPlan =
    "MGL 1\n"
    "COMPOSITION \"Editor study\"\n"
    "PPQ 480\n"
    "TEMPO 100\n"
    "METER 4/4\n"
    "KEY C_MAJOR\n"
    "SECTION A 4 BARS\n"
    "HARMONY main { C | F | G | C }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE bass; FOLLOW HARMONY main; REGISTER C2..C3 }\n";

std::string dump(const Composition& c) { return toJson(c).dump(); }

Composition compiled(const std::string& plan, std::uint64_t seed, const Composition* base = nullptr) {
    auto p = mgl::parseText(plan);
    mgl::CompileOptions o;
    o.seed = seed;
    o.base = base;
    // MG-1544 amendment 005: an MGL plan applied into a song with no note is a new song, so the editor compiles it with the
    // pad and bass guard on and stores the setting; the expected song is compiled the same way.
    const gen::PadBassGuard guard = gen::padBassGuardFor(base, gen::newSongGuard(base, {}), {});
    o.guardPadBass = guard.on;
    o.oneNoteRiff = guard.oneNoteRiff;
    auto r = mgl::compile(*p.document, o);
    return r.composition.value_or(Composition{});
}

bool hasCode(const MglEditorPanel& p, const std::string& prefix) {
    for (const auto& d : p.diagnostics()) if (d.code.rfind(prefix, 0) == 0) return true;
    return false;
}

void typeAtEnd(MglEditorPanel& p, const QString& s) {
    auto c = p.textEdit()->textCursor();
    c.movePosition(QTextCursor::End);
    p.textEdit()->setTextCursor(c);
    QTest::keyClicks(p.textEdit(), s);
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
}  // namespace

class TestMglEditor : public QObject {
    Q_OBJECT
private slots:
    void typedValidAndInvalidEdits();
    void diagnosticActivationMovesCaret();
    void noEffectWarningIsVisibleAndKeyboardReachable();
    void formatValidAndInvalid();
    void previewShowsEstimate();
    void applyUndoRedoExact();
    void refusalsChangeNothing();
    void lockedTrackIsNeverChanged();
    void tuningStaysUnderALock();
    void regionLockStopsThePlan();  // MG-3933
    void highlightingAndCompletion();
    void accessibleNamesAndDock();
    void jsonAndCommentOnlyPlans();
    void applyFixAndUndo();  // MG-1397
    void previewFixChangesNothing();  // MG-2708
    void contextCompletion();  // MG-1412
    void renamedPartInPreview();  // MG-5374
};

// MG-5374: the dry run names renamed or replaced parts before anything changes, and stays silent when parts are added, removed or moved.
void TestMglEditor::renamedPartInPreview() {
    const auto part = [](const QString& name) { return QStringLiteral("TRACK %1 { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n").arg(name); };
    const auto plan = [&part](const QStringList& names) {
        QString text = QStringLiteral("MGL 1\nKEY C_MAJOR\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n");
        for (const auto& name : names) text += part(name);
        return text;
    };
    StudioDocument doc;
    MglEditorPanel p(&doc);
    p.setPlanText(plan({"DRUMS", "BASS", "LEAD"}));
    QVERIFY(p.previewPlan());
    auto* preview = p.findChild<QPlainTextEdit*>("mglPreview");
    QVERIFY(preview != nullptr);
    QVERIFY2(!preview->toPlainText().contains("Renamed or replaced"), "an empty song has no part to rename");
    QVERIFY(p.applyPlan());
    const std::string song = dump(doc.comp());
    const QString version = doc.revisionToken();

    struct Case {
        QStringList names;
        QString line;  // empty: no line
    };
    const QList<Case> cases{
        {{"BEATS", "BASS", "LEAD"}, "Renamed or replaced: the song has DRUMS, this plan has BEATS instead. The engine notes of BEATS are drawn again."},
        {{"LOW", "LEAD", "BEATS"}, "Renamed or replaced: the song has DRUMS, BASS, this plan has LOW, BEATS instead. The engine notes of LOW, BEATS are drawn again."},
        {{"PAD", "DRUMS", "BASS", "LEAD"}, {}},
        {{"BASS", "LEAD"}, {}},
        {{"LEAD", "DRUMS", "BASS"}, {}},
    };
    for (const auto& c : cases) {
        const QString text = plan(c.names);
        p.setPlanText(text);
        QVERIFY(p.previewPlan());
        const QString shown = preview->toPlainText();
        QCOMPARE(shown.count("Renamed or replaced"), c.line.isEmpty() ? 0 : 1);
        if (!c.line.isEmpty()) {
            QCOMPARE(shown.section('\n', 0, 0), c.line);
            auto* spoken = QAccessible::queryAccessibleInterface(preview);
            QVERIFY(spoken != nullptr);
            QVERIFY(spoken->text(QAccessible::Value).contains(c.line));
        }
        QVERIFY(p.applyButton()->isEnabled());
        QCOMPARE(p.planText(), text);
        QCOMPARE(dump(doc.comp()), song);
        QCOMPARE(doc.revisionToken(), version);
    }
    p.setPlanText("not a plan");
    QVERIFY(!p.previewPlan());
    QVERIFY(!preview->toPlainText().contains("Renamed or replaced"));
    // None of the looks above is a step: one Undo goes back to the empty song, and Redo brings the song again.
    doc.undo();
    QCOMPARE(dump(doc.comp()), dump(Composition{}));
    QVERIFY(!doc.canUndo());
    doc.redo();
    QCOMPARE(dump(doc.comp()), song);
}

void TestMglEditor::jsonAndCommentOnlyPlans() {
    StudioDocument doc;
    MglEditorPanel p(&doc);
    p.setPlanText("// only a comment\n/* and a block\n   comment */\n");
    QVERIFY(!p.check());
    QVERIFY(!p.applyPlan());
    QVERIFY(!doc.canUndo());
    const std::string json = mgl::dumpCanonical(*mgl::parseText(kPlan).document);
    p.setPlanText(QString::fromStdString(json));
    QVERIFY(p.check());
    QVERIFY(p.previewPlan());
    QVERIFY(p.applyPlan());
    QCOMPARE(dump(doc.comp()), dump(compiled(kPlan, 1)));
    doc.undo();
    QCOMPARE(dump(doc.comp()), dump(Composition{}));
}

void TestMglEditor::typedValidAndInvalidEdits() {
    StudioDocument doc;
    MglEditorPanel p(&doc);
    p.setPlanText(kPlan);
    QVERIFY(p.check());
    QVERIFY(p.applyButton()->isEnabled());
    QVERIFY(p.statusText().startsWith("Plan is valid"));
    QCOMPARE(p.diagnosticsList()->count(), static_cast<int>(p.diagnostics().size()));
    // semantic error typed by the user, picked up by the debounced check
    typeAtEnd(p, "TRACK X { ENGINE nope }");
    QTRY_VERIFY_WITH_TIMEOUT(hasCode(p, "mgl.sem.unknown_engine"), 3000);
    QVERIFY(!p.applyButton()->isEnabled());
    // the list shows exactly the CLI pipeline's diagnostics for the same text
    auto oracle = mgl::checkPlan(p.planText().toStdString());
    QCOMPARE(p.diagnostics().size(), oracle.diagnostics.size());
    QCOMPARE(p.diagnosticsList()->count(), static_cast<int>(oracle.diagnostics.size()));
    for (std::size_t i = 0; i < oracle.diagnostics.size(); ++i) {
        QCOMPARE(QString::fromStdString(p.diagnostics()[i].code), QString::fromStdString(oracle.diagnostics[i].code));
        QCOMPARE(p.diagnostics()[i].location.line, oracle.diagnostics[i].location.line);
    }
    // fix it with the editor's own undo: valid again
    p.textEdit()->selectAll();
    p.textEdit()->insertPlainText(kPlan);
    QTRY_VERIFY_WITH_TIMEOUT(!mgl::hasErrors(p.diagnostics()) && p.applyButton()->isEnabled(), 3000);
    // syntax error
    typeAtEnd(p, "TRACK {");
    QVERIFY(!p.check());
    QVERIFY(hasCode(p, "mgl.parse."));
    QVERIFY(!p.applyButton()->isEnabled());
    QVERIFY(p.statusText().contains("error"));
}

void TestMglEditor::diagnosticActivationMovesCaret() {
    StudioDocument doc;
    MglEditorPanel p(&doc);
    p.setPlanText(QString(kPlan) + "TRACK X { ENGINE nope }\n");
    QVERIFY(!p.check());
    int row = -1;
    for (int i = 0; i < static_cast<int>(p.diagnostics().size()); ++i)
        if (p.diagnostics()[i].code == "mgl.sem.unknown_engine") row = i;
    QVERIFY(row >= 0);
    const auto loc = p.diagnostics()[row].location;
    QCOMPARE(loc.line, 10);
    p.activateDiagnostic(row);
    auto c = p.textEdit()->textCursor();
    QCOMPARE(c.blockNumber() + 1, loc.line);
    QCOMPARE(c.positionInBlock() + 1, loc.column);
    p.activateDiagnostic(9999);  // out of range: ignored
}

// MG-637 (FR-012): a plan directive without effect (VOICING) is a warning row of the diagnostics list, counted in the
// status, reachable with the keyboard; Return on the row moves the caret to the directive's statement.
void TestMglEditor::noEffectWarningIsVisibleAndKeyboardReachable() {
    StudioDocument doc;
    MglEditorPanel p(&doc);
    QString plan = QString(kPlan);
    plan.replace("HARMONY main { C | F | G | C }", "HARMONY main { C | F | G | C; VOICING OPEN }");
    p.setPlanText(plan);
    QVERIFY(p.check());  // a warning never blocks the plan
    int row = -1;
    for (int i = 0; i < static_cast<int>(p.diagnostics().size()); ++i)
        if (p.diagnostics()[i].code == "mgl.compile.no_effect" && p.diagnostics()[i].path == "/harmonies/0/voicing") row = i;
    QVERIFY(row >= 0);
    QCOMPARE(p.diagnostics()[row].severity, mgl::Severity::Warning);
    QVERIFY(p.diagnosticsList()->item(row)->text().contains("VOICING has no effect"));
    QVERIFY(p.diagnosticsList()->item(row)->text().contains("warning"));
    QVERIFY(p.statusText().contains("1 warning"));
    QVERIFY(p.diagnosticsList()->focusPolicy() & Qt::TabFocus);
    p.diagnosticsList()->setFocus();
    p.diagnosticsList()->setCurrentRow(row);
    QTest::keyClick(p.diagnosticsList(), Qt::Key_Return);
    const auto loc = p.diagnostics()[row].location;
    QCOMPARE(loc.line, 8);  // the HARMONY statement
    QCOMPARE(p.textEdit()->textCursor().blockNumber() + 1, loc.line);
}

void TestMglEditor::formatValidAndInvalid() {
    StudioDocument doc;
    MglEditorPanel p(&doc);
    const QString loose = "MGL 1\n// comment\nTEMPO    100\nSECTION A 2 BARS {   TYPE verse }\n";
    p.setPlanText(loose);
    QVERIFY(p.formatPlan());
    auto canon = mgl::formatSource(loose.toStdString(), mgl::OutputForm::Text);
    QVERIFY(canon.ok());
    QCOMPARE(p.planText(), QString::fromStdString(*canon.text));
    const QString bad = "MGL 1\nTEMPO\n";
    p.setPlanText(bad);
    QVERIFY(!p.formatPlan());
    QCOMPARE(p.planText(), bad);
    QVERIFY(hasCode(p, "mgl.editor.invalid_plan"));
}

void TestMglEditor::previewShowsEstimate() {
    StudioDocument doc;
    const std::string before = dump(doc.comp());
    MglEditorPanel p(&doc);
    p.setPlanText(kPlan);
    QVERIFY(p.previewPlan());
    QVERIFY(p.hasCurrentPreview());
    const QString text = p.previewView()->toPlainText();
    QVERIFY(text.contains("bars: 4"));
    QVERIFY(text.contains("tracks: 1"));
    QVERIFY(text.contains("note upper bound"));
    QCOMPARE(dump(doc.comp()), before);  // preview never changes the composition
    QVERIFY(!doc.canUndo());
}

void TestMglEditor::applyUndoRedoExact() {
    StudioDocument doc;
    const std::string before = dump(doc.comp());
    MglEditorPanel p(&doc);
    p.setPlanText(kPlan);
    p.setSeed(7);
    QSignalSpy appliedSpy(&p, &MglEditorPanel::applied);
    QVERIFY(p.previewPlan());
    QVERIFY(p.applyPlan());
    QCOMPARE(appliedSpy.count(), 1);
    const std::string after = dump(compiled(kPlan, 7));
    QCOMPARE(dump(doc.comp()), after);
    QVERIFY(!doc.comp().tracks.empty() && !doc.comp().tracks[0].notes.empty());
    // the user keeps editing the plan; undo restores the composition and leaves the text alone
    typeAtEnd(p, "// later edit");
    const QString textAfterEdit = p.planText();
    QVERIFY(doc.canUndo());
    doc.undo();
    QCOMPARE(dump(doc.comp()), before);
    QCOMPARE(p.planText(), textAfterEdit);
    QVERIFY(doc.canRedo());
    doc.redo();
    QCOMPARE(dump(doc.comp()), after);
    // a different seed gives a different but equally reversible step
    p.setSeed(8);
    QVERIFY(p.previewPlan());
    QVERIFY(p.applyPlan());
    QCOMPARE(dump(doc.comp()), dump(compiled(kPlan, 8)));
    doc.undo();
    QCOMPARE(dump(doc.comp()), after);
}

void TestMglEditor::refusalsChangeNothing() {
    StudioDocument doc;
    MglEditorPanel p(&doc);
    // invalid plan
    p.setPlanText("MGL 1\nTRACK {\n");
    const std::string s0 = dump(doc.comp());
    QVERIFY(!p.applyPlan());
    QCOMPARE(dump(doc.comp()), s0);
    QVERIFY(!doc.canUndo());
    // no preview yet: refused, preview shown
    p.setPlanText(kPlan);
    QVERIFY(!p.applyPlan());
    QVERIFY(hasCode(p, "mgl.editor.stale_preview"));
    QVERIFY(p.hasCurrentPreview());
    QCOMPARE(dump(doc.comp()), s0);
    QVERIFY(!doc.canUndo());
    // composition changed after the preview: stale
    Composition other;
    other.title = "Changed elsewhere";
    doc.setComposition(other, "external");
    QVERIFY(!p.hasCurrentPreview());
    QVERIFY(!p.applyPlan());
    QVERIFY(hasCode(p, "mgl.editor.stale_preview"));
    QCOMPARE(QString::fromStdString(doc.comp().title), QString("Changed elsewhere"));
    // plan text changed after the preview: stale as well
    typeAtEnd(p, "SECTION B 2 BARS");
    QVERIFY(!p.hasCurrentPreview());
    QVERIFY(!p.applyPlan());
    QCOMPARE(QString::fromStdString(doc.comp().title), QString("Changed elsewhere"));
    // after the refreshed preview the apply goes through
    QVERIFY(p.hasCurrentPreview());
    QVERIFY(p.applyPlan());
    QCOMPARE(QString::fromStdString(doc.comp().title), QString("Editor study"));
}

void TestMglEditor::lockedTrackIsNeverChanged() {
    StudioDocument doc;
    MglEditorPanel p(&doc);
    const std::string withKeep = std::string(kPlan) + "TRACK KEEP { ENGINE bass_octave; ROLE bass; REGISTER C3..C4 }\n";
    p.setPlanText(QString::fromStdString(withKeep));
    QVERIFY(p.previewPlan());
    QVERIFY(p.applyPlan());
    QVERIFY(doc.apply("lock KEEP", [](Composition& c) {
        for (auto& t : c.tracks) if (t.name == "KEEP") t.locked = true;
        return okStatus();
    }));
    const std::string locked = dump(doc.comp());
    QVERIFY(mgl::compositionHasLocks(doc.comp()));
    // plan without the locked track: the preview reports the compiler's refusal, the apply is refused, nothing changes
    p.setPlanText(kPlan);
    QVERIFY(!p.previewPlan());
    QVERIFY(hasCode(p, "mgl.compile.locked_track"));
    QVERIFY(!p.applyPlan());
    QVERIFY(hasCode(p, "mgl.compile.locked_track"));
    QCOMPARE(dump(doc.comp()), locked);
    // plan keeping the track with another seed: applied over the base, the locked track is byte-identical
    p.setPlanText(QString::fromStdString(withKeep));
    p.setSeed(99);
    QVERIFY(p.previewPlan());
    QVERIFY(p.applyPlan());
    const Track* keepAfter = nullptr;
    const Track* keepBefore = nullptr;
    Composition lockedComp = compositionFromJson(Json::parse(locked).value()).value();
    for (const auto& t : doc.comp().tracks) if (t.name == "KEEP") keepAfter = &t;
    for (const auto& t : lockedComp.tracks) if (t.name == "KEEP") keepBefore = &t;
    QVERIFY(keepAfter && keepBefore);
    QVERIFY(keepAfter->locked);
    QCOMPARE(keepAfter->notes.size(), keepBefore->notes.size());
    for (std::size_t i = 0; i < keepAfter->notes.size(); ++i) QVERIFY(keepAfter->notes[i] == keepBefore->notes[i]);
    doc.undo();
    QCOMPARE(dump(doc.comp()), locked);
}

// MG-4818: a locked lead in EDO19. A plan with another TUNING is refused and both tunings are named; a plan without one is applied, the
// song keeps its tuning and the status says so. In a classic song and in a song folder.
void TestMglEditor::tuningStaysUnderALock() {
    const auto plan = [](const char* tuning) {
        return QString("MGL 1\nCOMPOSITION \"Steps\"\nPPQ 480\nTEMPO 100\nKEY D_MAJOR\n%1SECTION A 4 BARS\nHARMONY main { D | G | A | D }\n"
                       "THEME T { MOTIF D5 E5 F#5 A5; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK LEAD { ROLE LEAD; THEME T }\n")
            .arg(tuning);
    };
    QTemporaryDir dir;
    StudioDocument classic, folder;
    QVERIFY(folder.attachWorkspace(dir.path(), "Steps").ok());
    for (StudioDocument* doc : {&classic, &folder}) {
        MglEditorPanel p(doc);
        p.setPlanText(plan("TUNING EDO19 0 189.474 378.947 505.263 694.737 884.211 1073.684\n"));
        QVERIFY(p.previewPlan());
        QVERIFY2(p.applyPlan(), qPrintable(p.statusText()));
        QVERIFY(doc->apply("lock the lead", [](Composition& c) { c.tracks[0].locked = true; return okStatus(); }));
        const std::string locked = dump(doc->comp());
        p.setPlanText(plan("TUNING JUST 0 203.91 386.314 498.045 701.955 884.359 1088.269\n"));
        QVERIFY(!p.previewPlan());
        const auto it = std::find_if(p.diagnostics().begin(), p.diagnostics().end(), [](const auto& d) { return d.code == "locks.refused"; });
        QVERIFY(it != p.diagnostics().end());
        QVERIFY2(it->message.find("tuning would change from edo19 to just") != std::string::npos, it->message.c_str());
        QVERIFY(!p.applyPlan());
        QCOMPARE(dump(doc->comp()), locked);
        p.setPlanText(plan(""));
        QVERIFY2(p.previewPlan(), qPrintable(p.statusText()));
        QVERIFY2(p.applyPlan(), qPrintable(p.statusText()));
        QVERIFY2(p.statusText().contains("keeps its tuning edo19"), qPrintable(p.statusText()));
        QCOMPARE(doc->comp().metadata.at("mgl.tuning").substr(0, 5), std::string("edo19"));
    }
}

// MG-3933: the only lock of the song is a region lock on bars 5 to 8 of the bass. A plan with other notes there is refused in
// the preview, one that changes the pad only is applied. The same in a classic song and in a song folder.
void TestMglEditor::regionLockStopsThePlan() {
    const auto plan = [](const char* bass, const char* pad) {
        return QString("MGL 1\nCOMPOSITION \"Region study\"\nPPQ 480\nTEMPO 100\nMETER 4/4\nKEY C_MAJOR\nSECTION A 8 BARS\n"
                       "HARMONY main { C | F | G | C | Am | F | G | C }\n"
                       "TRACK BASS { ENGINE bass_octave; ROLE bass; FOLLOW HARMONY main; REGISTER %1 }\n"
                       "TRACK PAD { ENGINE pad_voice_led; ROLE pad; FOLLOW HARMONY main; REGISTER %2 }\n")
            .arg(bass, pad);
    };
    const QString first = plan("C2..C3", "C4..C5"), otherBass = plan("C3..C4", "C4..C5"), otherPad = plan("C2..C3", "C5..C6");
    const auto lockedNotes = [](const Composition& c) {
        std::vector<Note> out;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                if (t.name == "BASS" && n.start >= 4 * 1920) out.push_back(n);
        return out;
    };
    QTemporaryDir dir;
    StudioDocument classic, folder;
    QVERIFY(folder.attachWorkspace(dir.path(), "Region study").ok());
    for (StudioDocument* doc : {&classic, &folder}) {
        MglEditorPanel p(doc);
        p.setPlanText(first);
        QVERIFY(p.previewPlan());
        QVERIFY2(p.applyPlan(), qPrintable(p.statusText()));
        QString why;
        QVERIFY2(doc->apply("Lock bars 5 to 8", [](Composition& c) {
            RegionLock l;
            l.id = "rl1";
            l.start = 4 * 1920;
            l.end = 8 * 1920;
            l.reason = "approved riff";
            for (const auto& t : c.tracks)
                if (t.name == "BASS") l.tracks = {t.id};
            return setRegionLocks(c, {l});
        }, &why), qPrintable(why));
        const std::string locked = dump(doc->comp());
        const QString version = doc->revisionToken();
        const auto riff = lockedNotes(doc->comp());
        const auto locks = regionLocksOf(doc->comp()).value();
        QVERIFY(!riff.empty());

        p.setPlanText(otherBass);
        QVERIFY(!p.previewPlan());
        QVERIFY(!p.applyButton()->isEnabled());
        QVERIFY(!p.previewView()->toPlainText().isEmpty());
        const auto it = std::find_if(p.diagnostics().begin(), p.diagnostics().end(), [](const auto& d) { return d.code == "locks.refused"; });
        QVERIFY(it != p.diagnostics().end());
        for (const char* part : {"rl1", "bars 5-8", "approved riff"}) QVERIFY2(it->message.find(part) != std::string::npos, it->message.c_str());
        QVERIFY(!p.applyPlan());
        QVERIFY(hasCode(p, "locks.refused"));
        QCOMPARE(dump(doc->comp()), locked);
        QCOMPARE(doc->revisionToken(), version);

        p.setPlanText(otherPad);
        QVERIFY2(p.previewPlan(), qPrintable(p.statusText()));
        QVERIFY(p.applyButton()->isEnabled());
        // One Apply in both: a song folder asks for a second one after notes were edited by hand (MG-464), and a lock edits none.
        QVERIFY2(p.applyPlan(), qPrintable(p.statusText()));
        QVERIFY(dump(doc->comp()) != locked);
        QVERIFY(lockedNotes(doc->comp()) == riff);
        QVERIFY(regionLocksOf(doc->comp()).value() == locks);
        doc->undo();
        QCOMPARE(dump(doc->comp()), locked);
    }

    // Apply checks the song it is about to make: with another seed than that of the preview the melody has other notes.
    // (The bass engines play the same notes with every seed.)
    const QString melody = QString(first).replace("ENGINE bass_octave; ROLE bass; FOLLOW HARMONY main; REGISTER C2..C3",
                                                  "ENGINE contour_arch; ROLE lead; FOLLOW HARMONY main; REGISTER C4..C5");
    QVERIFY(melody != first);
    StudioDocument doc;
    MglEditorPanel p(&doc);
    p.setPlanText(melody);
    p.setSeed(1);
    QVERIFY(p.previewPlan());
    QVERIFY(p.applyPlan());
    int other = 0;
    const auto riff = lockedNotes(compiled(melody.toStdString(), 1));
    for (int seed = 2; seed < 40 && other == 0; ++seed) {
        const auto notes = lockedNotes(compiled(melody.toStdString(), static_cast<std::uint64_t>(seed)));
        if (notes.size() != riff.size() || !std::equal(notes.begin(), notes.end(), riff.begin(), [](const Note& a, const Note& b) { return a.pitch == b.pitch; })) other = seed;
    }
    QVERIFY(other != 0);
    QVERIFY(doc.apply("Lock bars 5 to 8", [](Composition& c) {
        RegionLock l;
        l.id = "rl1";
        l.start = 4 * 1920;
        l.end = 8 * 1920;
        l.reason = "approved riff";
        return setRegionLocks(c, {l});
    }));
    QVERIFY2(p.previewPlan(), qPrintable(p.statusText()));
    const std::string locked = dump(doc.comp());
    p.setSeed(other);
    QVERIFY(!p.applyPlan());
    QVERIFY(hasCode(p, "locks.refused"));
    QCOMPARE(dump(doc.comp()), locked);
}

void TestMglEditor::highlightingAndCompletion() {
    StudioDocument doc;
    MglEditorPanel p(&doc);
    p.setPlanText(kPlan);
    QVERIFY(p.highlighter() != nullptr);
    auto first = p.textEdit()->document()->firstBlock();  // "MGL 1": keyword then number
    const auto formats = first.layout()->formats();
    QVERIFY(formats.size() >= 2);
    QCOMPARE(formats[0].start, 0);
    QCOMPARE(formats[0].length, 3);
    QCOMPARE(formats[0].format.foreground().color(), MglHighlighter::formatFor(mgl::HighlightKind::Keyword).foreground().color());
    QCOMPARE(formats[1].format.foreground().color(), MglHighlighter::formatFor(mgl::HighlightKind::Number).foreground().color());
    // completion of an engine id after ENGINE, and insertion of the chosen candidate
    typeAtEnd(p, "TRACK LEAD { ENGINE bass_o");
    const QStringList engines = p.completeAtCursor();
    QVERIFY(engines.contains("bass_octave"));
    for (const auto& e : engines) QVERIFY(e.startsWith("bass_o"));
    p.completer()->popup()->hide();
    // section names after SECTIONS
    typeAtEnd(p, "ctave; SECTIONS ");
    const QStringList sections = p.completeAtCursor();
    QCOMPARE(sections, QStringList{"A"});
    p.completer()->popup()->hide();
    emit p.completer()->activated(QString("A"));
    QVERIFY(p.planText().endsWith("SECTIONS A"));
    typeAtEnd(p, " }");
    QVERIFY(p.check());
}

void TestMglEditor::accessibleNamesAndDock() {
    StudioDocument doc;
    MglEditorPanel p(&doc);
    p.show();
    int named = 0;
    for (QWidget* c : p.findChildren<QWidget*>()) {
        const bool interactive = qobject_cast<QAbstractButton*>(c) || qobject_cast<QLineEdit*>(c) || qobject_cast<QAbstractSpinBox*>(c) ||
                                 qobject_cast<QPlainTextEdit*>(c) || qobject_cast<QAbstractItemView*>(c);
        if (!interactive || c->objectName().startsWith("qt_") || c->inherits("QScrollBar") || qobject_cast<QAbstractSpinBox*>(c->parentWidget())) continue;
        QVERIFY2(!c->accessibleName().isEmpty(), (c->metaObject()->className() + QString(" ") + c->objectName()).toUtf8().constData());
        ++named;
    }
    QVERIFY(named >= 9);
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(w.mglEditor() != nullptr);
    auto* dock = w.findChild<QDockWidget*>("dockMgl");
    QVERIFY(dock != nullptr);
    QCOMPARE(qobject_cast<QScrollArea*>(dock->widget())->widget(), static_cast<QWidget*>(w.mglEditor()));  // MG-534: panels sit in a scroll area
    QVERIFY(!dock->accessibleName().isEmpty());
}

// MG-1397 (gui.mgl_editor.apply_fix_and_undo): a diagnostic's MG-750 fix is applied from the editor. Only the fix's ranges
// change (the result equals the core's applyFix), the plan is re-checked at once with that diagnostic gone and no new
// error, one Undo restores the bytes and Redo applies it again. No fix, no selection or a stale fix changes nothing.
void TestMglEditor::applyFixAndUndo() {
    StudioDocument doc;
    MglEditorPanel p(&doc);
    QString plan = QString::fromUtf8(kPlan);
    plan.replace(QStringLiteral("ENGINE bass_octave"), QStringLiteral("ENGINE bass_octav"));
    plan.prepend(QString::fromUtf8("// Caf\xC3\xA9 \xE2\x99\xAA \xF0\x9D\x84\x9E sketch\n"));  // non-ASCII (one surrogate pair) before the range
    p.setPlanText(plan);
    QVERIFY(!p.check());
    QVERIFY(!p.fixButton()->isEnabled());  // nothing selected
    QVERIFY(!p.applyFix(-1));
    QCOMPARE(p.planText(), plan);
    int row = -1, errorsBefore = 0;
    for (int i = 0; i < static_cast<int>(p.diagnostics().size()); ++i) {
        const auto& d = p.diagnostics()[static_cast<std::size_t>(i)];
        errorsBefore += d.severity == mgl::Severity::Error;
        if (d.code == "mgl.sem.unknown_engine" && !d.fixes.empty()) row = i;
    }
    QVERIFY2(row >= 0, "the unknown engine offers a fix");
    const mgl::Fix fix = p.diagnostics()[static_cast<std::size_t>(row)].fixes.front();
    const std::string beforeBytes = plan.toStdString();
    auto expected = mgl::applyFix(beforeBytes, fix);
    QVERIFY(expected.ok());
    p.diagnosticsList()->setCurrentRow(row);
    QVERIFY(p.fixButton()->isEnabled());
    QCOMPARE(p.fixButton()->toolTip(), QString::fromStdString(fix.rationale));
    QVERIFY(!p.fixButton()->accessibleName().isEmpty() && !p.fixButton()->accessibleDescription().isEmpty());
    QVERIFY(p.fixButton()->focusPolicy() != Qt::NoFocus);  // keyboard reachable

    // A stale fix (text edited after the check) changes nothing.
    typeAtEnd(p, QStringLiteral(" "));
    QVERIFY(!p.fixButton()->isEnabled());
    const QString edited = p.planText();
    QVERIFY(!p.applyFix(row));
    QCOMPARE(p.planText(), edited);
    p.textEdit()->undo();
    QCOMPARE(p.planText(), plan);
    QVERIFY(!p.check());
    p.diagnosticsList()->setCurrentRow(row);

    // Apply: only the ranges change, as the core applies them.
    QTest::mouseClick(p.fixButton(), Qt::LeftButton);
    const std::string afterBytes = p.planText().toStdString();
    QCOMPARE(afterBytes, expected.value());
    std::size_t lo = beforeBytes.size(), hiBefore = 0;
    for (const auto& e : fix.edits) { lo = std::min(lo, e.start); hiBefore = std::max(hiBefore, e.end); }
    QCOMPARE(afterBytes.substr(0, lo), beforeBytes.substr(0, lo));  // bytes before the first range
    const std::size_t tail = beforeBytes.size() - hiBefore;
    QCOMPARE(afterBytes.substr(afterBytes.size() - tail), beforeBytes.substr(hiBefore));  // bytes after the last range
    QVERIFY(!hasCode(p, "mgl.sem.unknown_engine"));  // re-checked at once
    int errorsAfter = 0;
    for (const auto& d : p.diagnostics()) {
        errorsAfter += d.severity == mgl::Severity::Error;
        if (d.severity == mgl::Severity::Error) {
            bool before = false;  // no error code that was not there before
            for (const auto& b : mgl::checkPlan(beforeBytes).diagnostics) before = before || b.code == d.code;
            QVERIFY2(before, d.code.c_str());
        }
    }
    QVERIFY(errorsAfter < errorsBefore);
    QVERIFY(!doc.canUndo());  // the song is not compiled or changed

    // One Undo restores the exact bytes; Redo applies the fix again.
    p.textEdit()->undo();
    QCOMPARE(p.planText().toStdString(), beforeBytes);
    p.textEdit()->redo();
    QCOMPARE(p.planText().toStdString(), expected.value());

    // A row without a fix: the button stays disabled and nothing changes.
    p.setPlanText(QString::fromUtf8(kPlan));
    p.check();
    for (int i = 0; i < static_cast<int>(p.diagnostics().size()); ++i) {
        if (!p.diagnostics()[static_cast<std::size_t>(i)].fixes.empty()) continue;
        p.diagnosticsList()->setCurrentRow(i);
        QVERIFY(!p.fixButton()->isEnabled());
        QVERIFY(!p.applyFix(i));
        QCOMPARE(p.planText(), QString::fromUtf8(kPlan));
    }
}

// MG-2708: "Preview fix" shows the change, the metre, the locks and the notes in the preview area, limited to the section at the
// caret, and changes neither the text nor the song. It is enabled exactly when "Apply fix" is.
void TestMglEditor::previewFixChangesNothing() {
    StudioDocument doc;
    MglEditorPanel p(&doc);
    QString plan = QString::fromUtf8(kPlan);
    plan.replace(QStringLiteral("ENGINE bass_octave"), QStringLiteral("ENGINE bass_octav"));
    p.setPlanText(plan);
    QVERIFY(!p.check());
    auto* button = p.previewFixButton();
    auto* area = p.findChild<QPlainTextEdit*>(QStringLiteral("mglPreview"));
    QVERIFY(button && area);
    QCOMPARE(button->objectName(), QStringLiteral("mglPreviewFix"));
    QVERIFY(!button->isEnabled());
    QVERIFY(!p.previewFix(-1));
    int row = -1;
    for (int i = 0; i < static_cast<int>(p.diagnostics().size()); ++i)
        if (p.diagnostics()[static_cast<std::size_t>(i)].code == "mgl.sem.unknown_engine") row = i;
    QVERIFY(row >= 0);
    p.diagnosticsList()->setCurrentRow(row);
    QVERIFY(button->isEnabled() && p.fixButton()->isEnabled());
    QVERIFY(!button->accessibleName().isEmpty() && !button->accessibleDescription().isEmpty());
    QVERIFY(button->focusPolicy() != Qt::NoFocus);  // keyboard reachable
    const std::string song = toJson(doc.comp()).dump();

    // The caret is outside every section: the whole song.
    QTextCursor caret(p.textEdit()->document()->firstBlock());
    p.textEdit()->setTextCursor(caret);
    button->setFocus();
    QTest::keyClick(button, Qt::Key_Space);
    const QString whole = area->toPlainText();
    QVERIFY2(whole.contains(QStringLiteral("bass_octav")) && whole.contains(QStringLiteral("+ ")) && whole.contains(QStringLiteral("metre: unchanged")), qPrintable(whole));
    QVERIFY2(whole.contains(QStringLiteral("notes after (whole song)")) && whole.contains(QStringLiteral("safe to apply")), qPrintable(whole));
    QVERIFY(p.statusText().contains(QStringLiteral("safe to apply")));

    // The caret on a section: its bars.
    const QTextBlock section = p.textEdit()->document()->find(QRegularExpression(QStringLiteral("^\\s*SECTION "))).block();
    QVERIFY(section.isValid());
    p.textEdit()->setTextCursor(QTextCursor(section));
    QVERIFY(p.previewFix(row));
    QVERIFY2(area->toPlainText().contains(QStringLiteral("notes after (bars 1-")), qPrintable(area->toPlainText()));

    QCOMPARE(p.planText(), plan);
    QCOMPARE(toJson(doc.comp()).dump(), song);
    QVERIFY(!doc.canUndo());

    typeAtEnd(p, QStringLiteral(" "));
    QVERIFY(!button->isEnabled());
    QVERIFY(!p.previewFix(row));
}

// MG-1412 (CAP-0112 AC-2): at each marked place the editor offers the plan's own bars, durations, roles and tracks, and
// every offered value validates there. Planted: a bar after the section's end and a duration longer than the room fail.
void TestMglEditor::contextCompletion() {
    // @n marks a place; the plan is valid with any offered value there.
    const std::string marked =
        "MGL 1\nPPQ 480\nTEMPO 100\nMETER 4/4\nKEY C_MAJOR\n"
        "SECTION A 4 BARS { BAR @1 INTENSITY 0.5 }\n"
        "SECTION B 8 BARS { BARS 2..@2 POLYPHONY 1 }\n"
        "HARMONY main { C | F | G | C ; MODULATE A_MINOR AT BAR @3 }\n"
        "THEME HOOK { MOTIF C4 D4 E4; RHYTHM 1/4 1/8 @4 }\n"
        "THEME CALL { PICKUP @5; MOTIF G4 C5 E5 G5; RHYTHM 1/8 1/8 1/4 1/2 }\n"
        "TRACK BASS { ENGINE bass_octave; ROLE bass; FOLLOW HARMONY main; REGISTER C2..C3; IN A { ANCHOR C3 AT BAR @6 LENGTH 1/4 } }\n"
        "TRACK KEYS { ENGINE bass_octave; ROLE @7; FOLLOW HARMONY main; REGISTER C3..C4 }\n"
        "TEMPO 120 AT BAR @8\n"
        "PATCH TRACK BASS BARS 2..@9 { CLEAR NOTES; NOTE C3 AT BAR 2 BEAT 4 LENGTH @10 }\n";
    // The plan with `fill` at marker n and a valid default at the others; returns the offset of marker n.
    const auto place = [&](int n, const std::string& fill, std::string* text) {
        static const char* defaults[] = {"", "2", "3", "2", "1/8", "1/4", "2", "pad", "2", "3", "1/4"};
        std::size_t caret = 0;
        text->clear();
        for (std::size_t i = 0; i < marked.size(); ++i) {
            if (marked[i] != '@') {
                text->push_back(marked[i]);
                continue;
            }
            std::size_t j = i + 1;
            while (j < marked.size() && std::isdigit(static_cast<unsigned char>(marked[j]))) ++j;
            const int k = std::stoi(marked.substr(i + 1, j - i - 1));
            if (k == n) caret = text->size();
            text->append(k == n ? fill : defaults[k]);
            i = j - 1;
        }
        return caret;
    };
    StudioDocument doc;
    MglEditorPanel p(&doc);
    const auto offered = [&](int n, std::string* text) {
        const std::size_t caret = place(n, "", text);
        p.setPlanText(QString::fromStdString(*text));
        QTextCursor c = p.textEdit()->textCursor();
        c.setPosition(static_cast<int>(caret));
        p.textEdit()->setTextCursor(c);
        const QStringList items = p.completeAtCursor();
        p.completer()->popup()->hide();
        return items;
    };
    const auto errorsWith = [&](int n, const QString& value) {
        std::string t;
        place(n, value.toStdString(), &t);
        int errors = 0;
        for (const auto& d : mgl::checkPlan(t).diagnostics) errors += d.severity == mgl::Severity::Error ? 1 : 0;
        return errors;
    };
    std::string t;
    QCOMPARE(offered(1, &t), (QStringList{"1", "2", "3", "4"}));  // the bars of section A
    QCOMPARE(offered(2, &t), (QStringList{"2", "3", "4", "5", "6", "7", "8"}));  // a range in section B ends after its start
    QCOMPARE(offered(3, &t), (QStringList{"1", "2", "3", "4"}));  // harmony bars
    const QStringList durations = offered(4, &t);
    QVERIFY(durations.contains("1/4") && durations.contains("1/8.") && durations.contains("1/16t") && durations.size() == 18);
    QCOMPARE(offered(5, &t), (QStringList{"1/2", "1/4", "1/8"}));  // the theme's upbeat: its first notes, not all of them
    QCOMPARE(offered(6, &t), (QStringList{"1", "2", "3", "4"}));  // bars of A, counted inside the section
    const QStringList roles = offered(7, &t);
    QCOMPARE(roles.first(), QString("bass"));  // the role the plan uses comes first
    QVERIFY(roles.size() > 5 && roles.contains("pad"));
    QCOMPARE(offered(8, &t).size(), 11);  // song bars 2..12: bar 1 has TEMPO 100
    QVERIFY(!offered(8, &t).contains("1"));
    QCOMPARE(offered(9, &t), (QStringList{"2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12"}));
    QCOMPARE(offered(10, &t), (QStringList{"1/1", "1/2.", "1/1t", "1/2", "1/4.", "1/2t", "1/4", "1/8.", "1/4t", "1/8", "1/16.", "1/8t",
                                           "1/16", "1/32.", "1/16t", "1/32", "1/32t"}));  // beat 4 of bar 2 up to the end of bar 3
    int places = 0;
    for (int n = 1; n <= 10; ++n)
        for (const QString& v : offered(n, &t)) {
            QVERIFY2(errorsWith(n, v) == 0, qPrintable(QString("place %1 value %2").arg(n).arg(v)));
            ++places;
        }
    QVERIFY(places > 60);
    QVERIFY(errorsWith(1, "5") > 0);    // planted: a bar after the end of A is refused, and it is not offered
    QVERIFY(errorsWith(10, "1/1.") > 0);  // planted: longer than the patch region
    // MG-1412 FR-002: bar 5 of the section has a level already, so the range from bar 2 ends at bar 4 at the latest, and
    // a new single level is offered for the other bars only.
    for (const bool range : {true, false}) {
        const QString plan = QStringLiteral("MGL 1\nMETER 4/4\nSECTION A 8 BARS { BAR 5 INTENSITY 0.4; %1 INTENSITY 0.5 }\n")
                                 .arg(range ? QStringLiteral("BARS 2..") : QStringLiteral("BAR "));
        p.setPlanText(plan);
        QTextCursor at = p.textEdit()->textCursor();
        at.setPosition(static_cast<int>(plan.indexOf(QStringLiteral(" INTENSITY 0.5"))));
        p.textEdit()->setTextCursor(at);
        const QStringList bars = p.completeAtCursor();
        p.completer()->popup()->hide();
        QCOMPARE(bars, range ? (QStringList{"2", "3", "4"}) : (QStringList{"1", "2", "3", "4", "6", "7", "8"}));
    }
    // a half-typed duration is replaced as a whole; the track names after FOLLOW TRACK are the declared tracks
    p.setPlanText("MGL 1\nTRACK BASS { ROLE bass }\nTHEME X { MOTIF C4; RHYTHM 1/8 }\nTRACK LEAD { ROLE lead; FOLLOW TRACK  }\n");
    QTextCursor c = p.textEdit()->textCursor();
    c.setPosition(static_cast<int>(p.planText().indexOf("RHYTHM 1/8 }\nTRACK") + 10));
    p.textEdit()->setTextCursor(c);
    QStringList half = p.completeAtCursor();
    p.completer()->popup()->hide();
    QCOMPARE(half, (QStringList{"1/8.", "1/8", "1/8t"}));
    c.setPosition(static_cast<int>(p.planText().indexOf("TRACK  }") + 6));
    p.textEdit()->setTextCursor(c);
    QVERIFY(p.completeAtCursor().contains("BASS"));
    p.completer()->popup()->hide();
}

MG_QTEST_MAIN(test_mgl_editor, TestMglEditor)
#include "test_mgl_editor.moc"
