// MG-423 velocity lane through real widget input (offscreen): VelocityLaneWidget under a LayeredRollWidget +
// LayeredRollEditor + StudioDocument, audition into a RecordingAudition (no device, no listening claims).
// Dragging a bar to the top gives 127 as one document change (only velocity changes, note identity kept); a group
// drag keeps differences and stops at 1, Alt lets each note reach its own limit; Escape and focus loss cancel with no
// change and restore the selection; a Shift ramp line sets time-linear values; Up/Down/R keys; the dragged note sounds
// at each previewed velocity (note-off before each re-trigger) and is silent at the end.
#include "mg_test_main.h"
#include <QPainter>
#include <QPicture>
#include <QSignalSpy>
#include <QtTest>
#include <algorithm>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "velocity_lane.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

constexpr int kLaneH = 128;

struct Rig {
    Composition song;
    StableId A = 0, n0 = 0, n1 = 0;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    gui::VelocityLaneWidget lane;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    RecordingAudition rec;
    Rig() {
        mtf::fxTrack(song, "A");
        mtf::fxTrack(song, "B");
        A = song.tracks[0].id;
        song.tracks[0].notes = {mtf::fxNote(song, 480, 240, 64), mtf::fxNote(song, 720, 240, 62)};
        song.tracks[0].notes[0].velocity = 80;
        song.tracks[0].notes[1].velocity = 40;
        song.tracks[0].notes[0].articulation = Articulation::Tenuto;
        song.tracks[1].notes = {mtf::fxNote(song, 600, 480, 55)};
        n0 = song.tracks[0].notes[0].id;
        n1 = song.tracks[0].notes[1].id;
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(A);
        view.setViewport(mtf::multiTrackView());  // 8 ticks per pixel: tick 480 -> x 60, 720 -> x 90
        lane.resize(320, kLaneH);
        lane.attachRoll(&view);
        lane.setAuditionOutput(&rec);
    }
    ~Rig() { lane.setAuditionOutput(nullptr); }
    const Note* note(StableId id) const {
        for (const auto& t : doc.comp().tracks)
            for (const auto& n : t.notes)
                if (n.id == id) return &n;
        return nullptr;
    }
    QPoint bar(StableId id, int velocity) const { return QPoint(int(view.viewport().xOfTick(note(id)->start)), laneY(velocity, kLaneH)); }
    void moveTo(QPoint p, Qt::KeyboardModifiers mods) {
        QMouseEvent ev(QEvent::MouseMove, QPointF(p), lane.mapToGlobal(QPointF(p)), Qt::NoButton, Qt::LeftButton, mods);
        QApplication::sendEvent(&lane, &ev);
    }
    bool silentAndAlternating() const {
        int sounding = -1;
        for (const auto& e : rec.events()) {
            if (e.kind == AuditionEvent::Kind::On) {
                if (sounding != -1) return false;
                sounding = e.pitch;
            } else {
                if (sounding != e.pitch) return false;
                sounding = -1;
            }
        }
        return sounding == -1;
    }
};

}  // namespace

class TestVelocityLane : public QObject {
    Q_OBJECT
private slots:
    void dragToTopIsOneEditAndAuditions();
    void groupDragKeepsDifferencesAltPerNote();
    void escapeAndFocusLossCancel();
    void rampLine();
    void keys();
    void pictureMatchesPainter();  // MG-3081
};

void TestVelocityLane::dragToTopIsOneEditAndAuditions() {
    Rig r;
    QCOMPARE(r.lane.bars().size(), std::size_t(3));  // two in A (editable) and one context bar of B
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    const Note before = *r.note(r.n0);
    const QPoint p = r.bar(r.n0, 80);
    QTest::mousePress(&r.lane, Qt::LeftButton, {}, p);
    QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.n0});  // pressing selects the note
    r.moveTo(QPoint(p.x(), 30), {});
    r.moveTo(QPoint(p.x(), -40), {});  // above the lane: 127 at most
    QCOMPARE(changed.count(), 0);  // nothing written while dragging
    QVERIFY(r.lane.statusText().contains(QStringLiteral("now 127")));
    QTest::mouseRelease(&r.lane, Qt::LeftButton, {}, QPoint(p.x(), -40));
    QCOMPARE(changed.count(), 1);
    Note expect = before;
    expect.velocity = 127;
    QCOMPARE(*r.note(r.n0), expect);  // identity kept: only velocity changed
    // Audition: on at 80 first, re-triggered at the new values, silent at the end.
    QVERIFY(!r.rec.events().empty());
    QCOMPARE(r.rec.events().front().kind, AuditionEvent::Kind::On);
    QCOMPARE(r.rec.events().front().velocity, 80);
    QCOMPARE(r.rec.events().front().pitch, 64);
    const bool reached127 = std::any_of(r.rec.events().begin(), r.rec.events().end(),
                                        [](const AuditionEvent& e) { return e.kind == AuditionEvent::Kind::On && e.velocity == 127; });
    QVERIFY(reached127);
    QVERIFY(r.silentAndAlternating());
    r.doc.undo();
    QCOMPARE(r.note(r.n0)->velocity, 80);
}

void TestVelocityLane::groupDragKeepsDifferencesAltPerNote() {
    Rig r;
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);  // both notes of A
    QPoint p = r.bar(r.n0, 80);
    QTest::mousePress(&r.lane, Qt::LeftButton, {}, p);
    QTest::mouseRelease(&r.lane, Qt::LeftButton, {}, QPoint(p.x(), laneY(20, kLaneH)));  // -60: group stops at -39
    QCOMPARE(r.note(r.n0)->velocity, 41);
    QCOMPARE(r.note(r.n1)->velocity, 1);
    r.doc.undo();
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    p = r.bar(r.n0, 80);
    QTest::mousePress(&r.lane, Qt::LeftButton, Qt::AltModifier, p);
    r.moveTo(QPoint(p.x(), laneY(20, kLaneH)), Qt::AltModifier);
    QTest::mouseRelease(&r.lane, Qt::LeftButton, Qt::AltModifier, QPoint(p.x(), laneY(20, kLaneH)));
    QCOMPARE(r.note(r.n0)->velocity, 20);
    QCOMPARE(r.note(r.n1)->velocity, 1);
}

void TestVelocityLane::escapeAndFocusLossCancel() {
    Rig r;
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, QPoint(int(r.view.viewport().xOfTick(720)) + 10, int(r.view.viewport().yOfPitch(62) + 3)));
    QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.n1});
    const std::string before = toJson(r.doc.comp()).dump();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    for (int way = 0; way < 2; ++way) {
        const QPoint p = r.bar(r.n0, 80);  // unselected: the press selects it
        QTest::mousePress(&r.lane, Qt::LeftButton, {}, p);
        r.moveTo(QPoint(p.x(), 5), {});
        if (way == 0) {
            QTest::keyClick(&r.lane, Qt::Key_Escape);
        } else {
            QFocusEvent lost(QEvent::FocusOut, Qt::ActiveWindowFocusReason);
            QApplication::sendEvent(&r.lane, &lost);
        }
        QTest::mouseRelease(&r.lane, Qt::LeftButton, {}, QPoint(p.x(), 5));
        QCOMPARE(changed.count(), 0);
        QCOMPARE(toJson(r.doc.comp()).dump(), before);
        QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.n1});  // selection restored
        QCOMPARE(r.lane.audition().sounding(), -1);
    }
    QVERIFY(r.silentAndAlternating());
}

void TestVelocityLane::rampLine() {
    Rig r;
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    // x 55 -> tick 440, x 95 -> tick 760; 20 .. 100: note at 480 -> 30, note at 720 -> 90.
    QTest::mousePress(&r.lane, Qt::LeftButton, Qt::ShiftModifier, QPoint(55, laneY(20, kLaneH)));
    r.moveTo(QPoint(95, laneY(100, kLaneH)), Qt::ShiftModifier);
    QVERIFY(r.lane.statusText().contains(QStringLiteral("Ramp 2 notes: 20 to 100")));
    QTest::mouseRelease(&r.lane, Qt::LeftButton, Qt::ShiftModifier, QPoint(95, laneY(100, kLaneH)));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(r.note(r.n0)->velocity, 30);
    QCOMPARE(r.note(r.n1)->velocity, 90);
}

void TestVelocityLane::keys() {
    Rig r;
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    r.lane.setFocus();
    QTest::keyClick(&r.lane, Qt::Key_Up);
    QCOMPARE(changed.count(), 1);
    QCOMPARE(r.note(r.n0)->velocity, 81);
    QCOMPARE(r.note(r.n1)->velocity, 41);
    QTest::keyClick(&r.lane, Qt::Key_Down, Qt::ShiftModifier);
    QCOMPARE(r.note(r.n0)->velocity, 71);
    QTest::keyClick(&r.lane, Qt::Key_R);  // already a straight line between two notes: no change
    QCOMPARE(changed.count(), 2);
    QTest::keyClick(&r.lane, Qt::Key_End);  // focus the first editable bar
    QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.n0});
    QTest::keyClick(&r.lane, Qt::Key_End);
    QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.n1});
    QVERIFY(r.lane.accessibleDescription().contains(QStringLiteral("1 selected with velocity 31 to 31")));
}

// MG-3081: the lane's picture (bars filled directly) is the one QPainter draws: editable, context and selected bars.
void TestVelocityLane::pictureMatchesPainter() {
    Rig r;
    Composition many = r.doc.comp();
    for (Track& t : many.tracks)
        for (int i = 0; i < 400; ++i) {  // many bars on the same few columns, in both tracks
            t.notes.push_back(mtf::fxNote(many, (i * 37 % 160) * 8, 60, 50 + i % 24));
            t.notes.back().velocity = 1 + i * 53 % 127;
        }
    for (Track& t : many.tracks) t.sortEvents();
    r.doc.setComposition(many, QStringLiteral("many"));
    (void)r.editor->setActiveTrack(r.A);
    r.view.setViewport(mtf::multiTrackView());
    QVERIFY(r.lane.bars().size() > 500);
    QTest::mouseClick(&r.lane, Qt::LeftButton, {}, r.bar(r.n0, 80));  // selects a note
    QPicture recorded;  // not the software engine, so the lane draws with QPainter alone
    r.lane.render(&recorded, QPoint(), QRegion(), QWidget::RenderFlags());
    QImage want(r.lane.size(), QImage::Format_RGB32), got(r.lane.size(), QImage::Format_RGB32);
    for (QImage* img : {&want, &got}) img->fill(QColor(1, 2, 3));
    {
        QPainter p(&want);
        p.drawPicture(0, 0, recorded);
    }
    r.lane.render(&got, QPoint(), QRegion(), QWidget::RenderFlags());
    QCOMPARE(got, want);
    QVERIFY(got.pixel(2, 2) != QColor(1, 2, 3).rgb());
}

MG_QTEST_MAIN(test_velocity_lane, TestVelocityLane)
#include "test_velocity_lane.moc"
