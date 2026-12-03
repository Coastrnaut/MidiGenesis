// MG-426 drum lanes through real widgets (offscreen): PianoKeyboardWidget attached to a LayeredRollWidget bound to a
// StudioDocument through LayeredRollEditor. A channel-10 track shows drum lanes (GM names, no piano keys) in the strip;
// a drums-role track on channel 2 keeps piano keys with a notice; switching the active track flips the strip;
// Ctrl+Shift+D toggles pitch view; note labels of percussion tracks carry the drum name; the real audition path
// (MG-520 KeyAuditioner) builds its note on the percussion channel; the song never changes.
#include "mg_test_main.h"
#include <QHBoxLayout>
#include <QSignalSpy>
#include <QtTest>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "key_audition.h"
#include "midigenesis/pianoroll/drums.h"
#include "pianoroll_edit.h"
#include "pianoroll_keyboard.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

struct Rig {
    Composition song;
    StableId drums = 0, fakeDrums = 0, piano = 0;
    gui::StudioDocument doc;
    QWidget window;
    gui::PianoKeyboardWidget* kb = nullptr;
    gui::LayeredRollWidget* view = nullptr;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    Rig() {
        {
            Track& t = mtf::fxTrack(song, "Kit");
            t.channel = kPercussionChannel;
            t.role = TrackRole::Other;
            t.notes = {mtf::fxNote(song, 0, 1920, 36), mtf::fxNote(song, 480, 1920, 38), mtf::fxNote(song, 960, 1920, 42)};
            drums = t.id;
        }
        {
            Track& t = mtf::fxTrack(song, "Drums");
            t.channel = 1;
            t.role = TrackRole::Drums;
            t.notes = {mtf::fxNote(song, 0, 480, 36)};
            fakeDrums = t.id;
        }
        {
            Track& t = mtf::fxTrack(song, "Piano");
            t.channel = 0;
            t.role = TrackRole::Piano;
            t.notes = {mtf::fxNote(song, 0, 480, 60)};
            piano = t.id;
        }
        doc.setComposition(song, QStringLiteral("fixture"));
        auto* lay = new QHBoxLayout(&window);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->setSpacing(0);
        kb = new gui::PianoKeyboardWidget(&window);
        kb->setFixedWidth(120);
        view = new gui::LayeredRollWidget(&window);
        lay->addWidget(kb);
        lay->addWidget(view);
        window.resize(640, 240);
        window.show();
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, view);
        kb->attachRoll(view);
        Viewport vp = view->viewport();
        vp.rowHeight = 12;
        vp.scrollY = std::int64_t(127 - 50) * vp.rowHeight;  // pitches ~50 down to ~31 visible
        vp.zoom = {1, 8};
        view->setViewport(vp);
    }
    std::string json() const { return toJson(doc.comp()).dump(); }
    void activate(StableId id) { QVERIFY(editor->setActiveTrack(id).ok()); }
};

void sendKey(QWidget* w, int key, Qt::KeyboardModifiers m) {
    QKeyEvent press(QEvent::KeyPress, key, m);
    QApplication::sendEvent(w, &press);
}

}  // namespace

class TestLayeredRollDrums : public QObject {
    Q_OBJECT
private slots:
    void drumTrackShowsNamedLanes();
    void channelDecidesNotRoleOrName();
    void pitchViewToggle();
    void noteLabelsCarryDrumNames();
    void auditionUsesPercussionChannel();
    void songNeverChanges();
};

void TestLayeredRollDrums::drumTrackShowsNamedLanes() {
    Rig r;
    r.activate(r.drums);
    const LanePresentation p = r.view->lanePresentation();
    QCOMPARE(p.kind, LaneMode::DrumLanes);
    QCOMPARE(r.kb->lanePresentation(), p);
    const DrumLaneLayout l = r.kb->currentLaneLayout();
    QVERIFY(!l.rows.empty());
    QVERIFY(l.labelsShown);
    bool saw36 = false;
    for (const LaneRow& row : l.rows) {
        QCOMPARE(row.label, laneLabel(row.pitch));
        QVERIFY(row.label != keyLabel(row.pitch));
        if (row.pitch == 36) {
            saw36 = true;
            QCOMPARE(row.label, std::string("Bass Drum 1"));
        }
    }
    QVERIFY(saw36);
    // The strip's accessible description names the drum, not a piano key.
    r.kb->setFocusedPitch(38);
    QVERIFY(r.kb->accessibleDescription().contains(QStringLiteral("Drum lane Acoustic Snare (38)")));
    QVERIFY(!r.kb->accessibleDescription().contains(QStringLiteral("Piano key")));
    QVERIFY(r.view->modeText().contains(QStringLiteral("Drum lanes (percussion channel 10)")));
    // Painting the strip in drum-lane mode works offscreen (no crash, non-empty image).
    QImage img = r.kb->grab().toImage();
    QVERIFY(!img.isNull());
}

void TestLayeredRollDrums::channelDecidesNotRoleOrName() {
    Rig r;
    QSignalSpy spy(r.view, &gui::LayeredRollWidget::lanePresentationChanged);
    r.activate(r.fakeDrums);
    QCOMPARE(r.view->lanePresentation().kind, LaneMode::PianoKeys);
    QCOMPARE(r.view->lanePresentation().notice, ChannelNotice::DrumRoleOffChannel);
    QVERIFY(r.view->modeText().contains(QStringLiteral("Track uses channel 2, not the percussion channel 10: rows show pitches")));
    QVERIFY(r.view->accessibleDescription().contains(QStringLiteral("not the percussion channel 10")));
    QVERIFY(r.kb->currentLaneLayout().rows.empty() || r.kb->lanePresentation().kind == LaneMode::PianoKeys);
    r.kb->setFocusedPitch(36);
    QVERIFY(r.kb->accessibleDescription().contains(QStringLiteral("Piano key")));
    const int before = spy.count();
    for (int i = 0; i < 6; ++i) {
        r.activate(i % 2 ? r.drums : r.piano);
        QCOMPARE(r.kb->lanePresentation().kind, i % 2 ? LaneMode::DrumLanes : LaneMode::PianoKeys);
    }
    QVERIFY(spy.count() >= before + 6);
}

void TestLayeredRollDrums::pitchViewToggle() {
    Rig r;
    r.activate(r.drums);
    r.view->setFocus();
    sendKey(r.view, Qt::Key_D, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(r.view->pitchView());
    QCOMPARE(r.view->lanePresentation().kind, LaneMode::PercussionPitchView);
    QVERIFY(r.view->modeText().contains(QStringLiteral("Pitch view (percussion channel 10)")));
    r.kb->setFocusedPitch(36);
    QVERIFY(r.kb->accessibleDescription().contains(QStringLiteral("Piano key")));
    // Kept while a pitched track is active (no effect there) and applies again on a drum track.
    r.activate(r.piano);
    QCOMPARE(r.view->lanePresentation().kind, LaneMode::PianoKeys);
    r.activate(r.drums);
    QCOMPARE(r.view->lanePresentation().kind, LaneMode::PercussionPitchView);
    sendKey(r.view, Qt::Key_D, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(r.view->lanePresentation().kind, LaneMode::DrumLanes);
    // Ctrl+D (duplicate) is not swallowed by the toggle: pitch view unchanged.
    sendKey(r.view, Qt::Key_D, Qt::ControlModifier);
    QVERIFY(!r.view->pitchView());
}

void TestLayeredRollDrums::noteLabelsCarryDrumNames() {
    Rig r;
    RenderTheme th = r.view->theme();
    th.trackColor = [](StableId) { return Rgba{90, 90, 200, 255}; };
    th.noteLabel = [](const NoteItem& n, bool) { return std::to_string(n.trackId); };  // MG-410-style track cue
    r.view->setTheme(th);
    r.activate(r.drums);
    const DrawList dl = r.view->currentDrawList();
    int drumLabels = 0;
    for (const DrawBatch& b : dl.batches) {
        if (b.layer != DrawLayer::Label || b.kind != CmdKind::Texts) continue;
        for (const TextCmd& t : b.texts) {
            if (t.text.find("Bass Drum 1") != std::string::npos || t.text.find("Acoustic Snare") != std::string::npos ||
                t.text.find("Closed Hi Hat") != std::string::npos)
                ++drumLabels;
        }
    }
    QVERIFY(drumLabels >= 1);
    // Pitch view: the same notes carry no drum names.
    r.view->setPitchView(true);
    const DrawList pv = r.view->currentDrawList();
    for (const DrawBatch& b : pv.batches)
        if (b.layer == DrawLayer::Label)
            for (const TextCmd& t : b.texts) QVERIFY(t.text.find("Bass Drum") == std::string::npos);
}

void TestLayeredRollDrums::auditionUsesPercussionChannel() {
    Rig r;
    r.activate(r.drums);
    const Composition one = gui::KeyAuditioner::noteComposition(r.doc.comp(), r.drums, 36);
    QCOMPARE(one.tracks.size(), std::size_t(1));
    QCOMPARE(one.tracks[0].channel, r.view->lanePresentation().auditionChannel);
    QCOMPARE(one.tracks[0].channel, kPercussionChannel);
    r.activate(r.fakeDrums);
    const Composition two = gui::KeyAuditioner::noteComposition(r.doc.comp(), r.fakeDrums, 36);
    QCOMPARE(two.tracks[0].channel, r.view->lanePresentation().auditionChannel);
    QCOMPARE(two.tracks[0].channel, 1);
}

void TestLayeredRollDrums::songNeverChanges() {
    Rig r;
    const std::string before = r.json();
    const bool undoBefore = r.doc.canUndo();
    QSignalSpy changes(&r.doc, &gui::StudioDocument::changed);
    for (int i = 0; i < 100; ++i) {
        r.activate(i % 3 == 0 ? r.drums : i % 3 == 1 ? r.fakeDrums : r.piano);
        r.view->setPitchView(i % 2 == 0);
        (void)r.view->currentDrawList();
    }
    QCOMPARE(r.json(), before);
    QCOMPARE(r.doc.canUndo(), undoBefore);
    QCOMPARE(changes.count(), 0);  // no document change, so no undo step and no write
}

MG_QTEST_MAIN(test_layered_roll_drums, TestLayeredRollDrums)
#include "test_layered_roll_drums.moc"
