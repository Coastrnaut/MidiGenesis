// MG-422 copy, paste and duplicate through real widget input (offscreen): LayeredRollWidget + LayeredRollEditor +
// StudioDocument. Ctrl+D duplicates into the next bar as one document change (new notes selected, articulation kept,
// undo exact); Ctrl+C copies (status and accessible text describe the clipboard); pasting at a bar keeps the in-bar
// offset and relative timing; same-track pastes into a track outside the scope are refused and Ctrl+Shift+V pastes
// into the active track; an empty clipboard is refused. MG-5324: a copy keeps the release velocity of its original.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QtTest>
#include <algorithm>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

struct Rig {
    Composition song;
    StableId A = 0, B = 0;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    explicit Rig(int firstRelease = 0, int secondRelease = 0) {  // the release velocities of the two notes of A; 0 = none
        mtf::fxTrack(song, "A");
        mtf::fxTrack(song, "B");
        A = song.tracks[0].id;
        B = song.tracks[1].id;
        song.tracks[0].notes = {mtf::fxNote(song, 480, 240, 64), mtf::fxNote(song, 720, 240, 62)};
        song.tracks[0].notes[0].articulation = Articulation::Staccato;
        song.tracks[0].notes[0].releaseVelocity = firstRelease;
        song.tracks[0].notes[1].releaseVelocity = secondRelease;
        song.tracks[1].notes = {mtf::fxNote(song, 600, 480, 55)};
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(A);
        view.setViewport(mtf::multiTrackView());
    }
    std::vector<Note> notesOf(StableId track) const {
        for (const auto& t : doc.comp().tracks)
            if (t.id == track) return t.notes;
        return {};
    }
};

}  // namespace

class TestLayeredRollClipboard : public QObject {
    Q_OBJECT
private slots:
    void duplicateIsOneEditAndSelectsCopies();
    void copyAndPasteKeepTiming();
    void mappingRefusesAndActiveTrackPaste();
    void emptyClipboardRefused();
    void copiesKeepTheReleaseVelocity();
};

void TestLayeredRollClipboard::duplicateIsOneEditAndSelectsCopies() {
    Rig r;
    const std::string before = toJson(r.doc.comp()).dump();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);  // both notes of A (focus mode)
    QCOMPARE(r.view.gesture().selection().size(), std::size_t(2));
    QTest::keyClick(&r.view, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(changed.count(), 1);
    const auto notes = r.notesOf(r.A);
    QCOMPARE(notes.size(), std::size_t(4));
    QCOMPARE(notes[2].start, Tick(2400));
    QCOMPARE(notes[3].start, Tick(2640));
    QCOMPARE(notes[2].articulation, Articulation::Staccato);
    QCOMPARE(r.notesOf(r.B).size(), std::size_t(1));
    const auto sel = r.view.gesture().selectedIds();
    QCOMPARE(sel.size(), std::size_t(2));
    QVERIFY(std::find(sel.begin(), sel.end(), notes[2].id) != sel.end());
    QVERIFY(std::find(sel.begin(), sel.end(), notes[3].id) != sel.end());
    QVERIFY(notes[2].id != notes[0].id && notes[3].id != notes[1].id);
    // Again: continues after the copies.
    QTest::keyClick(&r.view, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(r.notesOf(r.A).size(), std::size_t(6));
    QCOMPARE(r.notesOf(r.A)[4].start, Tick(4320));
    r.doc.undo();
    r.doc.undo();
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
}

void TestLayeredRollClipboard::copyAndPasteKeepTiming() {
    Rig r;
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(&r.view, Qt::Key_C, Qt::ControlModifier);
    QVERIFY(r.view.statusText().contains(QStringLiteral("Copied 2 notes from 1 track")));
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Clipboard: 2 notes from 1 track, bar 1; paste same tracks.")));
    QCOMPARE(r.notesOf(r.A).size(), std::size_t(2));  // copying never edits
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QVERIFY(r.view.pasteAtBar(3));
    QCOMPARE(changed.count(), 1);
    auto notes = r.notesOf(r.A);
    QCOMPARE(notes.size(), std::size_t(4));
    QCOMPARE(notes[2].start, Tick(3 * 1920 + 480));
    QCOMPARE(notes[3].start - notes[2].start, Tick(240));
    QCOMPARE(r.view.nextPasteBar(), 4);
    // Keyboard paste: one more change, relative timing kept wherever it lands.
    QTest::keyClick(&r.view, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(changed.count(), 2);
    notes = r.notesOf(r.A);
    QCOMPARE(notes.size(), std::size_t(6));
    const auto sel = r.view.gesture().selectedIds();
    QCOMPARE(sel.size(), std::size_t(2));
    std::vector<Tick> starts;
    for (const auto& n : notes)
        if (std::find(sel.begin(), sel.end(), n.id) != sel.end()) starts.push_back(n.start);
    QCOMPARE(starts.size(), std::size_t(2));
    QCOMPARE(starts[1] - starts[0], Tick(240));
    QCOMPARE(starts[0] % 1920, Tick(480));  // in-bar offset kept (4/4)
}

void TestLayeredRollClipboard::mappingRefusesAndActiveTrackPaste() {
    Rig r;
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(&r.view, Qt::Key_C, Qt::ControlModifier);
    QVERIFY(r.editor->setActiveTrack(r.B).ok());  // focus scope is now B only
    const std::string before = toJson(r.doc.comp()).dump();
    QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
    QTest::keyClick(&r.view, Qt::Key_V, Qt::ControlModifier);  // same tracks: A is not in the scope
    QCOMPARE(refused.count(), 1);
    QCOMPARE(refused.front().front().toString(), QStringLiteral("pianoroll.paste_unmapped_track"));
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
    QTest::keyClick(&r.view, Qt::Key_V, Qt::ControlModifier | Qt::ShiftModifier);  // into the active track B
    QCOMPARE(r.notesOf(r.B).size(), std::size_t(3));
    QCOMPARE(r.notesOf(r.A).size(), std::size_t(2));
    // Explicit mapping A -> B via the API.
    TrackMapping m;
    m.mode = MappingMode::Explicit;
    m.pairs = {{r.A, r.B}};
    r.view.setPasteMapping(m);
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("mapped:")));
    QVERIFY(r.view.pasteAtBar(5));
    QCOMPARE(r.notesOf(r.B).size(), std::size_t(5));
}

void TestLayeredRollClipboard::emptyClipboardRefused() {
    Rig r;
    QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
    QTest::keyClick(&r.view, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(refused.count(), 1);
    QCOMPARE(refused.front().front().toString(), QStringLiteral("pianoroll.clipboard_empty"));
    QTest::keyClick(&r.view, Qt::Key_D, Qt::ControlModifier);  // nothing selected
    QCOMPARE(refused.count(), 2);
    QCOMPARE(refused.back().front().toString(), QStringLiteral("pianoroll.empty_selection"));
}

// MG-5324: duplicate, copy and paste, and a cut (copy, Delete, paste), each undone.
void TestLayeredRollClipboard::copiesKeepTheReleaseVelocity() {
    Rig r(20, 110);
    const std::string before = toJson(r.doc.comp()).dump();
    const auto values = [&r] {  // sorted, because the bar of a paste depends on where the mouse is
        std::vector<int> found;
        for (const Note& n : r.notesOf(r.A)) found.push_back(n.releaseVelocity);
        std::sort(found.begin(), found.end());
        return found;
    };
    const std::vector<int> once{20, 110}, twice{20, 20, 110, 110};
    QVERIFY(values() == once);

    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(&r.view, Qt::Key_D, Qt::ControlModifier);
    QVERIFY(values() == twice);
    r.doc.undo();
    QCOMPARE(toJson(r.doc.comp()).dump(), before);

    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(&r.view, Qt::Key_C, Qt::ControlModifier);
    QTest::keyClick(&r.view, Qt::Key_V, Qt::ControlModifier);
    QVERIFY(values() == twice);
    r.doc.undo();
    QCOMPARE(toJson(r.doc.comp()).dump(), before);

    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(&r.view, Qt::Key_C, Qt::ControlModifier);
    QTest::keyClick(&r.view, Qt::Key_Delete);
    QVERIFY(values().empty());
    QTest::keyClick(&r.view, Qt::Key_V, Qt::ControlModifier);
    QVERIFY(values() == once);
    r.doc.undo();
    r.doc.undo();
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
}

MG_QTEST_MAIN(test_layered_roll_clipboard, TestLayeredRollClipboard)
#include "test_layered_roll_clipboard.moc"
