// MG-414 explicit multi-track editing through real widget input (offscreen): LayeredRollWidget + LayeredRollEditor +
// StudioDocument. The scope banner names tracks in and out of scope; an unconfirmed edit across two tracks is refused
// with no change; Enter confirms; the bulk drag then applies once; keyboard select-all/transpose/shift/velocity are one
// undo step each; undo restores the exact song; tracks outside the scope never change; switching back to focus drops
// selected notes of other tracks.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QtTest>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

struct Rig {
    mtf::MultiTrack f = mtf::multiTrack();
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    Rig() {
        doc.setComposition(f.song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        auto layers = editor->layers();
        (void)layers.setVisible(f.d, false);
        (void)layers.setActive(f.b);
        editor->setLayers(layers);
        view.setViewport(mtf::multiTrackView());
        editor->setMultiTrack({f.a, f.c});
    }
    QPoint at(std::int64_t x, int pitch) const { return QPoint(int(x), int(view.viewport().yOfPitch(pitch) + 3)); }
    std::string json() const { return toJson(doc.comp()).dump(); }
    void selectAandC() {
        QTest::mouseClick(&view, Qt::LeftButton, {}, at(10, 60));                    // A note
        QTest::mouseClick(&view, Qt::LeftButton, Qt::ControlModifier, at(65, 60));   // C note (A ends at x 59)
    }
};

}  // namespace

class TestLayeredRollMultiEdit : public QObject {
    Q_OBJECT
private slots:
    void bannerShowsScope();
    void unconfirmedBulkRefusedThenConfirmed();
    void keyboardBulkEditsExactUndo();
    void scopeChangeNeedsReconfirmation();
    void backToFocusDropsOtherTracks();
};

void TestLayeredRollMultiEdit::bannerShowsScope() {
    Rig r;
    const QString d = r.view.scopeDescription();
    QVERIFY(d.contains(QStringLiteral("Multi-track edit: 2 tracks: 1 A, 10 C.")));
    QVERIFY(d.contains(QStringLiteral("6 B (not chosen)")));
    QVERIFY(d.contains(QStringLiteral("Press Enter")));
    QVERIFY(r.view.accessibleDescription().contains(d));
    QVERIFY(r.view.modeText().contains(QStringLiteral("Multi-track mode")));
    bool banner = false;
    for (const auto& b : r.view.currentDrawList().batches)
        for (const auto& t : b.texts) banner = banner || QString::fromStdString(t.text) == d;
    QVERIFY(banner);  // drawn as text in the roll, not only exposed to assistive technology
}

void TestLayeredRollMultiEdit::unconfirmedBulkRefusedThenConfirmed() {
    Rig r;
    const std::string before = r.json();
    const Composition orig = r.doc.comp();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QSignalSpy required(&r.view, &gui::LayeredRollWidget::scopeConfirmationRequired);
    r.selectAandC();
    QCOMPARE(r.view.gesture().selection().size(), std::size_t(2));
    auto drag = [&] {
        QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(10, 60));
        for (int i = 1; i <= 20; ++i) QTest::mouseMove(&r.view, r.at(10 + i, 60));
        QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(30, 60));
    };
    drag();
    QCOMPARE(changed.count(), 0);
    QCOMPARE(required.count(), 1);
    QVERIFY(required.at(0).at(0).toString().contains(QStringLiteral("1 A, 10 C")));
    QCOMPARE(r.json(), before);
    QTest::keyClick(&r.view, Qt::Key_Return);  // confirm the shown scope
    QCOMPARE(QString::fromStdString(r.editor->confirmedToken()), QString::fromStdString(r.editor->currentScope().token()));
    QVERIFY(r.view.scopeDescription().contains(QStringLiteral("Scope confirmed.")));
    drag();
    QCOMPARE(changed.count(), 1);
    QVERIFY(r.view.statusText().contains(QStringLiteral("Move 2 notes in 2 tracks")));
    const Composition& now = r.doc.comp();
    QVERIFY(now.tracks[1] == orig.tracks[1] && now.tracks[3] == orig.tracks[3]);  // B (active, not chosen) and D untouched
    QVERIFY(!(now.tracks[0] == orig.tracks[0]) && !(now.tracks[2] == orig.tracks[2]));
    r.doc.undo();
    QCOMPARE(r.json(), before);
}

void TestLayeredRollMultiEdit::keyboardBulkEditsExactUndo() {
    Rig r;
    QTest::keyClick(&r.view, Qt::Key_Return);
    const Composition orig = r.doc.comp();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QCOMPARE(r.view.gesture().selection().size(), orig.tracks[0].notes.size() + orig.tracks[2].notes.size());
    std::vector<std::string> states{r.json()};
    QTest::keyClick(&r.view, Qt::Key_Up);
    states.push_back(r.json());
    QTest::keyClick(&r.view, Qt::Key_Up, Qt::ShiftModifier);
    states.push_back(r.json());
    QTest::keyClick(&r.view, Qt::Key_Right);
    states.push_back(r.json());
    QTest::keyClick(&r.view, Qt::Key_Plus);
    states.push_back(r.json());
    QCOMPARE(changed.count(), 4);  // one edit per key press
    const Composition& now = r.doc.comp();
    QCOMPARE(now.tracks[2].notes.front().pitch, orig.tracks[2].notes.front().pitch + 13);
    QCOMPARE(now.tracks[2].notes.front().start, orig.tracks[2].notes.front().start + 480);
    QCOMPARE(now.tracks[2].notes.front().velocity, orig.tracks[2].notes.front().velocity + 8);
    QVERIFY(now.tracks[1] == orig.tracks[1] && now.tracks[3] == orig.tracks[3]);
    for (int i = 3; i >= 0; --i) {
        r.doc.undo();
        QCOMPARE(r.json(), states[std::size_t(i)]);  // each step undoes exactly
    }
}

void TestLayeredRollMultiEdit::scopeChangeNeedsReconfirmation() {
    Rig r;
    QTest::keyClick(&r.view, Qt::Key_Return);
    const std::string confirmed = r.editor->confirmedToken();
    // Lock track C: the scope shrinks to {A} (token changes); a later choice of A and B needs a new confirmation.
    Composition locked = r.doc.comp();
    locked.tracks[2].locked = true;
    r.doc.setComposition(locked, QStringLiteral("lock C"));
    QVERIFY(r.view.scopeDescription().contains(QStringLiteral("10 C (track locked)")));
    r.editor->setMultiTrack({r.f.a, r.f.b});
    QVERIFY(r.editor->currentScope().token() != confirmed);
    QVERIFY(r.view.scopeDescription().contains(QStringLiteral("Press Enter")));
    QSignalSpy required(&r.view, &gui::LayeredRollWidget::scopeConfirmationRequired);
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    const std::string before = r.json();
    QTest::keyClick(&r.view, Qt::Key_Down);
    QCOMPARE(required.count(), 1);
    QCOMPARE(r.json(), before);
}

void TestLayeredRollMultiEdit::backToFocusDropsOtherTracks() {
    Rig r;
    r.selectAandC();
    QCOMPARE(r.view.gesture().selection().size(), std::size_t(2));
    r.editor->setFocusMode();  // active track B: A and C notes leave the selection
    QVERIFY(r.view.gesture().selection().empty());
    QVERIFY(r.view.modeText().contains(QStringLiteral("Focus mode")));
    const std::string before = r.json();
    QTest::keyClick(&r.view, Qt::Key_Up);  // nothing selected: refused, no change
    QCOMPARE(r.json(), before);
}

MG_QTEST_MAIN(test_layered_roll_multiedit, TestLayeredRollMultiEdit)
#include "test_layered_roll_multiedit.moc"
