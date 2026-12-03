// MG-162 MGL studio editor (offscreen): typed valid and invalid edits, diagnostics with caret jumps, format, preview, apply ->
// undo -> redo with exact composition comparison, and refusals (invalid plan, stale preview, locked track) that change nothing.
// Oracles: direct core calls (checkPlan / compile with the same seed) and hand-written expectations. Plans are original.
// Slots are defined out of line (moc and raw strings inside the class body do not mix).
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QCompleter>
#include <QDockWidget>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextLayout>
#include <QScrollArea>
#include <QtTest>

#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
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
    void highlightingAndCompletion();
    void accessibleNamesAndDock();
    void jsonAndCommentOnlyPlans();
};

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

MG_QTEST_MAIN(test_mgl_editor, TestMglEditor)
#include "test_mgl_editor.moc"
