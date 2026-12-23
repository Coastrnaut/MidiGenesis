// MG-1565 (CAP-0198 AC-1, AC-2) through real widget input (offscreen): LayeredRollWidget + LayeredRollEditor +
// StudioDocument. Enter on a voice-leading finding (found by the real MG-742 checker on a planted parallel-fifth passage)
// selects exactly its two notes, one per voice, the note cursor on the upper voice's note; a stale finding is refused with
// the selection kept; a note outside the edit scope is left out and its track named (MG-1564). Shift+F10 opens the note menu at the cursor note; Escape returns
// focus to the roll with the same cursor note and no song change; a chosen action is one undo step; no cursor note, no menu.
// MG-3777: paste modes from the keyboard (slot pasteModes).
#include "mg_test_main.h"
#include <QApplication>
#include <QListWidget>
#include <QMenu>
#include <QSignalSpy>
#include <QtTest>
#include <algorithm>
#include <cstdlib>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "midigenesis/theory/checkers.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

struct Rig {
    Composition song;
    StableId S = 0, B = 0;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    Rig() {
        mtf::fxTrack(song, "Soprano");
        mtf::fxTrack(song, "Bass");
        S = song.tracks[0].id;
        B = song.tracks[1].id;
        const int sp[] = {64, 67, 69, 67};
        const int bp[] = {60, 60, 62, 59};
        for (int i = 0; i < 4; ++i) {
            song.tracks[0].notes.push_back(mtf::fxNote(song, i * 480, 480, sp[i]));
            song.tracks[1].notes.push_back(mtf::fxNote(song, i * 480, 480, bp[i]));
        }
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(S);
        view.setViewport(mtf::multiTrackView());
    }
    std::vector<theory::Finding> fifths() const {
        auto passage = theory::voicedPassageFromComposition(doc.comp(), {0, 1});
        theory::VoiceCheckOptions o;
        o.rules = {"vl.parallel_fifths"};
        auto report = theory::checkVoiceLeading(passage.value(), o);
        return report.ok() ? report.value().findings : std::vector<theory::Finding>{};
    }
    const Note* note(StableId id) const {
        for (const auto& t : doc.comp().tracks)
            for (const auto& n : t.notes)
                if (n.id == id) return &n;
        return nullptr;
    }
};

}  // namespace

class TestLayeredRollInteract : public QObject {
    Q_OBJECT
private slots:
    void enterSelectsFindingPair();
    void shiftF10NoteMenu();
    void pasteModes();
    void scopedUndo();
};

void TestLayeredRollInteract::enterSelectsFindingPair() {
    Rig r;
    r.editor->setMultiTrack({r.S, r.B});
    const auto findings = r.fifths();
    QVERIFY(!findings.empty());
    const std::string before = toJson(r.doc.comp()).dump();
    r.view.setVoiceFindings(findings);
    QListWidget* list = r.view.voiceFindingsList();
    QVERIFY(list && !list->isHidden());
    QCOMPARE(list->count(), int(findings.size()));
    QVERIFY(list->item(0)->text().startsWith(QStringLiteral("vl.parallel_fifths, bar 1 beat ")));
    list->setCurrentRow(0);
    QTest::keyClick(list, Qt::Key_Return);
    const auto sel = r.view.gesture().selectedIds();
    QCOMPARE(sel.size(), std::size_t(2));  // not the bar, not one note
    const Note* a = r.note(sel[0]);
    const Note* b = r.note(sel[1]);
    QVERIFY(a && b);
    QCOMPARE(a->start, findings[0].tick);
    QCOMPARE(b->start, findings[0].tick);
    QCOMPARE(std::abs(a->pitch - b->pitch), 7);
    std::vector<StableId> tracks;
    for (const auto& t : r.view.gesture().selection()) tracks.push_back(t.trackId);
    std::sort(tracks.begin(), tracks.end());
    QCOMPARE(tracks, (std::vector<StableId>{std::min(r.S, r.B), std::max(r.S, r.B)}));
    const Note* cur = r.note(r.view.gesture().cursor());
    QVERIFY(cur && cur->pitch == std::max(a->pitch, b->pitch));  // the upper voice's note
    QVERIFY(r.view.selectionText().contains(QStringLiteral("2 notes selected")));
    QCOMPARE(toJson(r.doc.comp()).dump(), before);  // selecting is not an edit

    // One note out of scope (focus mode on Soprano): the other is selected and the status names the Bass (MG-1564, which
    // replaced the refusal of the whole pair).
    r.editor->setFocusMode();
    QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
    r.view.adoptSelection({});
    QVERIFY(r.view.selectFinding(0));
    QCOMPARE(refused.count(), 0);
    QCOMPARE(r.view.gesture().selectedIds().size(), std::size_t(1));
    QCOMPARE(r.view.gesture().selection().front().trackId, r.S);
    QVERIFY(r.view.statusText().contains(QStringLiteral("The finding's other note is on Bass")));

    // Stale: the Bass note at the finding's tick is gone; Enter refuses and selects nothing else.
    r.editor->setMultiTrack({r.S, r.B});
    QVERIFY(r.doc.apply(QStringLiteral("remove"), [&](Composition& c) {
        auto& ns = c.tracks[1].notes;
        ns.erase(std::remove_if(ns.begin(), ns.end(), [&](const Note& n) { return n.start == findings[0].tick; }), ns.end());
        return okStatus();
    }));
    r.view.adoptSelection({});
    QTest::keyClick(list, Qt::Key_Return);
    QVERIFY(r.view.gesture().selectedIds().empty());
    QVERIFY(r.view.statusText().contains(QStringLiteral("no longer in the song")));
}

void TestLayeredRollInteract::shiftF10NoteMenu() {
    Rig r;
    r.view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&r.view));
    r.view.activateWindow();
    r.view.setFocus();
    // No note under the cursor: no menu.
    QTest::keyClick(&r.view, Qt::Key_F10, Qt::ShiftModifier);
    QVERIFY(!r.view.noteMenu() || !r.view.noteMenu()->isVisible());
    QCOMPARE(r.view.statusText(), QStringLiteral("No note under the cursor"));

    QTest::keyClick(&r.view, Qt::Key_Right, Qt::ControlModifier);  // the note cursor onto the first Soprano note
    const StableId cursor = r.view.gesture().cursor();
    QVERIFY(cursor != 0);
    const std::string before = toJson(r.doc.comp()).dump();
    QTest::keyClick(&r.view, Qt::Key_F10, Qt::ShiftModifier);
    QMenu* menu = r.view.noteMenu();
    QVERIFY(menu && menu->isVisible());
    const QStringList names = [&] { QStringList l; for (auto* a : menu->actions()) l << a->text(); return l; }();
    QCOMPARE(names, (QStringList{"Copy", "Duplicate", "Delete", "Louder", "Softer"}));
    // At the note: the menu's top-left is the note's top-left (inside the roll).
    const NoteItem* n = r.view.scene()->findNote(cursor);
    QVERIFY(n);
    const PixelRect rect = r.view.viewport().noteRect(*n);
    const QPoint expected = r.view.mapToGlobal(QPoint(int(std::max<std::int64_t>(0, rect.x)), int(std::max<std::int64_t>(0, rect.y))));
    QVERIFY((menu->pos() - expected).manhattanLength() <= 2);
    // Escape: focus back on the roll, same cursor note, no change.
    QTest::keyClick(menu, Qt::Key_Escape);
    QTRY_VERIFY(!menu->isVisible());
    QTRY_VERIFY(r.view.hasFocus());
    QCOMPARE(r.view.gesture().cursor(), cursor);
    QCOMPARE(toJson(r.doc.comp()).dump(), before);

    // A chosen action runs once (one undo step) and focus returns.
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::keyClick(&r.view, Qt::Key_Menu);
    QVERIFY(menu->isVisible());
    menu->actions().at(3)->trigger();  // Louder
    menu->hide();
    QTRY_VERIFY(r.view.hasFocus());
    QCOMPARE(changed.count(), 1);
    QCOMPARE(r.note(cursor)->velocity, 98);
    QCOMPARE(r.view.gesture().cursor(), cursor);
    r.doc.undo();
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
}

// MG-3777: Ctrl+Alt+V cycles the paste mode; Ctrl+V in replace mode leaves only the pasted notes in the bar, as one
// document change; one undo restores the song.
void TestLayeredRollInteract::pasteModes() {
    Rig r;
    QCOMPARE(r.view.pasteMode(), PasteMode::Merge);
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);  // the Soprano notes (focus mode)
    QTest::keyClick(&r.view, Qt::Key_C, Qt::ControlModifier);
    QTest::keyClick(&r.view, Qt::Key_V, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(r.view.pasteMode(), PasteMode::Replace);
    QCOMPARE(r.view.statusText(), QStringLiteral("Paste mode: replace."));
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Paste mode: replace.")));
    // Add a different note in bar 2 of Soprano, then paste the bar-1 phrase over bar 2 in replace mode.
    QVERIFY(r.doc.apply(QStringLiteral("plant"), [&](Composition& c) {
        c.tracks[0].notes.push_back({c.allocateId(), 1920 + 240, 240, 71, 90});
        return okStatus();
    }));
    const std::string before = toJson(r.doc.comp()).dump();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QVERIFY(r.view.pasteAtBar(1));
    QCOMPARE(changed.count(), 1);
    int inBar2 = 0;
    for (const auto& n : r.doc.comp().tracks[0].notes)
        if (n.start >= 1920 && n.start < 3840) {
            ++inBar2;
            QVERIFY(n.pitch != 71);
        }
    QCOMPARE(inBar2, 4);  // only the 4 pasted notes
    r.doc.undo();
    QCOMPARE(toJson(r.doc.comp()).dump(), before);  // one undo
    QTest::keyClick(&r.view, Qt::Key_V, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(r.view.pasteMode(), PasteMode::Insert);
    QTest::keyClick(&r.view, Qt::Key_V, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(r.view.pasteMode(), PasteMode::Merge);
}

// MG-1576: Ctrl+Alt+Z undoes the latest Soprano change only; the later Bass change stays; one document step that one
// ordinary undo reverses. The document's scoped undo picks the latest step that touched the scope. (Conflicts are
// covered by backlog.cap_0204.ac04_scoped_undo_keeps_independent_changes.)
void TestLayeredRollInteract::scopedUndo() {
    Rig r;
    QVERIFY(r.doc.apply(QStringLiteral("Raise soprano"), [&](Composition& c) { c.tracks[0].notes[1].pitch = 71; return okStatus(); }));
    QVERIFY(r.doc.apply(QStringLiteral("Louder bass"), [&](Composition& c) { c.tracks[1].notes[0].velocity = 120; return okStatus(); }));
    const std::string withBoth = toJson(r.doc.comp()).dump();
    QCOMPARE(r.view.scopedUndoScope().tracks, std::vector<StableId>{r.S});
    QVERIFY(!r.view.scopedUndoScope().bars);
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::keyClick(&r.view, Qt::Key_Z, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(changed.count(), 1);
    QCOMPARE(r.doc.comp().tracks[0].notes[1].pitch, 67);       // Soprano back
    QCOMPARE(r.doc.comp().tracks[1].notes[0].velocity, 120);   // the later Bass change kept
    QVERIFY2(r.view.statusText().contains(QStringLiteral("Undo Raise soprano in Soprano")), qPrintable(r.view.statusText()));
    r.doc.undo();
    QCOMPARE(toJson(r.doc.comp()).dump(), withBoth);
    // A later edit of the same note: refused, nothing changes.
    QVERIFY(r.doc.apply(QStringLiteral("Soften soprano"), [&](Composition& c) { c.tracks[0].notes[1].velocity = 40; return okStatus(); }));
    QVERIFY(r.doc.apply(QStringLiteral("Bass again"), [&](Composition& c) { c.tracks[1].notes[1].velocity = 110; return okStatus(); }));
    QString message;
    mg::roll::UndoScope scope{{r.S}, std::nullopt};
    QVERIFY(r.doc.undoScoped(scope, &message));
    QVERIFY(message.contains(QStringLiteral("Soften soprano")));
    QCOMPARE(r.doc.comp().tracks[0].notes[1].velocity, 90);
    QCOMPARE(r.doc.comp().tracks[1].notes[1].velocity, 110);
}

MG_QTEST_MAIN(test_layered_roll_interact, TestLayeredRollInteract)
#include "test_layered_roll_interact.moc"
