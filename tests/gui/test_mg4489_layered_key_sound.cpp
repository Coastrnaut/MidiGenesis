// MG-4489: in the Studio 2.0 shell, a key of the layered roll's keyboard sounds with the layered roll's active track, not
// with the track of the single-track roll. The roll's drag sound and the velocity lane share that output. The
// single-track roll's own key strip keeps its own track. No active track gives piano. A key never edits the song.
#include "mg_test_main.h"
#include <QAction>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "editors.h"
#include "document.h"
#include "key_audition.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "pianoroll_edit.h"
#include "pianoroll_keyboard.h"
#include "pianoroll_raster.h"
#include "roll_audition_bridge.h"
#include "studio_shell.h"
#include "velocity_lane.h"

using namespace mg;
using namespace mg::gui;

namespace {
// Track 1: piano (program 0, channel 0); track 2: strings (program 48, channel 1); track 3: drums (channel 9).
Composition threeTracks() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    const struct { const char* name; int program, channel; } spec[] = {{"Keys", 0, 0}, {"Strings", 48, 1}, {"Kit", 0, 9}};
    for (const auto& s : spec) {
        Track t;
        t.id = c.allocateId();
        t.name = s.name;
        t.program = s.program;
        t.channel = s.channel;
        for (int n = 0; n < 4; ++n) t.notes.push_back({c.allocateId(), Tick(n) * 480, 400, 60 + n, 90});
        c.tracks.push_back(t);
    }
    return c;
}

struct Studio {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    Studio() {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        w = std::make_unique<MainWindow>(o);
        w->resize(1600, 1000);
        w->show();
        (void)QTest::qWaitForWindowActive(w.get());
        w->document()->loadSong(threeTracks(), QStringLiteral("fixture"));
        QCoreApplication::processEvents();
    }
    StudioShell* shell() const { return w->studioShell(); }
    StableId track(int i) const { return w->document()->comp().tracks[std::size_t(i)].id; }
    // The single-track roll on `single`, the layered roll on `layered`, each only through its own roll: the person goes to the layered
    // roll's track with Alt+Down there. No key leads to no track, so that is set.
    bool place(StableId single, StableId layered) {
        w->pianoRoll()->setTrack(single);
        const auto active = [this] { return shell()->rollEditor()->layers().active(); };
        if (layered == StableId{0}) (void)shell()->rollEditor()->setActiveTrack(layered);
        for (int i = 0; i < 3 && active() != layered; ++i) QTest::keyClick(shell()->layeredRoll(), Qt::Key_Down, Qt::AltModifier);
        return active() == layered && w->pianoRoll()->track() == single;
    }
    // The person presses this key of the strip beside the single-track roll, whose tab is in front.
    std::string pressStripKey(int pitch) {
        if (!shell()->setLevel(shell::Level::Professional) || !shell()->switchTo(shell::Workspace::Edit)) return "the Edit page does not open";
        for (int i = 0; i < shell()->editViews()->count(); ++i)
            if (shell()->editViews()->widget(i)->isAncestorOf(w->pianoRoll())) shell()->editViews()->setCurrentIndex(i);
        QCoreApplication::processEvents();
        KeyAuditionStrip* strip = w->pianoKeyboard();
        if (!strip->isVisible()) return "the strip is not shown";
        const QPoint at(10, strip->yOfPitch(pitch) + w->pianoRoll()->noteHeight() / 2);
        QTest::mousePress(strip, Qt::LeftButton, {}, at);
        const bool sounds = w->keyAuditioner()->active() && w->keyAuditioner()->pitch() == pitch;
        const std::string key = w->transport()->snapshot().contentKey;
        QTest::mouseRelease(strip, Qt::LeftButton, {}, at);
        return sounds ? key : "the key does not sound";
    }
    // The person presses the bar of this note in the velocity lane, and leaves it with Escape.
    std::string pressVelocityBar(StableId track, int note) {
        (void)showNote(track, note);
        VelocityLaneWidget* lane = shell()->velocityLane();
        lane->show();
        if (lane->roll() != shell()->layeredRoll()) return "the lane belongs to another roll";
        std::optional<roll::VelocityBar> bar;
        for (const auto& b : lane->bars())
            if (b.noteId == noteOf(track, note).id) bar = b;
        if (!bar) return "no bar among " + std::to_string(lane->bars().size()) + ", the roll is " + std::to_string(shell()->layeredRoll()->viewport().width) + " wide";
        if (!bar->editable) return "the bar is not editable, active track " + std::to_string(shell()->rollEditor()->layers().active());
        const QPoint at(int(bar->x), lane->height() / 2);
        QTest::mousePress(lane, Qt::LeftButton, {}, at);
        const std::string key = w->transport()->snapshot().contentKey;
        const bool sounds = w->keyAuditioner()->active();
        QTest::keyClick(lane, Qt::Key_Escape);  // the drag ends without an edit
        QTest::mouseRelease(lane, Qt::LeftButton, {}, at);
        return sounds ? key : "the bar does not sound";
    }
    // The person drags this note up by one key with the drag sound on (MG-1560), and leaves it with Escape.
    std::string dragNote(StableId track, int note) {
        LayeredRollWidget* roll = shell()->layeredRoll();
        roll->setHearMoves(true);
        const QPoint at = showNote(track, note), up = at - QPoint(0, 12);
        QTest::mousePress(roll, Qt::LeftButton, {}, at);
        QMouseEvent move(QEvent::MouseMove, QPointF(up), roll->mapToGlobal(QPointF(up)), Qt::NoButton, Qt::LeftButton, {});
        QCoreApplication::sendEvent(roll, &move);
        const std::string key = w->transport()->snapshot().contentKey;
        const bool sounds = w->keyAuditioner()->active();
        QTest::keyClick(roll, Qt::Key_Escape);
        QTest::mouseRelease(roll, Qt::LeftButton, {}, up);
        return sounds ? key : "the drag does not sound";
    }
    // The person presses this key of the layered roll's keyboard; what sounds while it is down.
    std::string pressLayeredKey(int pitch) {
        PianoKeyboardWidget* kb = shell()->rollKeyboard();
        kb->setFocusedPitch(pitch);  // scrolled into view
        const roll::Viewport vp = kb->viewport();
        const QPoint at(10, int(vp.yOfPitch(pitch) + vp.rowHeight / 2));
        QTest::mousePress(kb, Qt::LeftButton, {}, at);
        const bool sounds = kb->audition().sounding() == pitch && w->keyAuditioner()->active();
        const std::string key = w->transport()->snapshot().contentKey;
        QTest::mouseRelease(kb, Qt::LeftButton, {}, at);
        return sounds ? key : "the key does not sound";
    }
    // The layered roll shows its notes; `note` is the point on this note of `track`.
    QPoint showNote(StableId track, int note) const {
        const Note n = noteOf(track, note);
        LayeredRollWidget* roll = shell()->layeredRoll();
        roll::Viewport vp = roll->viewport();
        vp.zoom = {1, 4};
        vp.rowHeight = 12;
        vp.scrollX = vp.absX(n.start) - 20;
        vp.scrollY = std::int64_t(127 - n.pitch - 6) * vp.rowHeight;
        roll->setViewport(vp);
        return QPoint(int(roll->viewport().xOfTick(n.start + n.duration / 2)), int(roll->viewport().yOfPitch(n.pitch)) + 6);
    }
    Note noteOf(StableId track, int note) const {
        for (const Track& t : w->document()->comp().tracks)
            if (t.id == track) return t.notes[std::size_t(note)];
        return {};
    }
    bool edit(const std::function<void(Composition&)>& change) const {
        return w->document()->apply(QStringLiteral("test"), [&](Composition& c) {
            change(c);
            return okStatus();
        });
    }
};
bool has(const std::string& key, const std::string& part) { return key.find(part) != std::string::npos; }
}  // namespace

class TestMg4489LayeredKeySound : public QObject {
    Q_OBJECT
private slots:
    void layeredKeyUsesLayeredTrack() {
        Studio s;
        QVERIFY(s.shell());
        QVERIFY(s.place(s.track(0), s.track(1)));
        const std::string key = s.pressLayeredKey(64);
        QVERIFY2(has(key, "program:48/channel:1/"), key.c_str());  // the layered roll's track, not the single roll's piano
    }
    void velocityLaneUsesLayeredTrack() {
        Studio s;
        QVERIFY(s.place(s.track(0), s.track(1)));
        const std::string key = s.pressVelocityBar(s.track(1), 1);
        QVERIFY2(has(key, "program:48/channel:1/") && has(key, "pitch:61/"), key.c_str());
        QVERIFY(!s.w->keyAuditioner()->active());
    }
    void dragSoundUsesLayeredTrack() {
        Studio s;
        QVERIFY(s.place(s.track(0), s.track(1)));
        const std::string key = s.dragNote(s.track(1), 1);
        QVERIFY2(has(key, "program:48/channel:1/") && has(key, "pitch:62/"), key.c_str());
        QVERIFY(!s.w->keyAuditioner()->active());
    }
    void drumTrackGivesDrums() {
        Studio s;
        QVERIFY(s.place(s.track(0), s.track(2)));
        const std::string key = s.pressLayeredKey(38);
        QVERIFY2(has(key, "channel:9/pitch:38/"), key.c_str());
    }
    void singleStripKeepsItsTrack() {
        Studio s;
        QVERIFY(s.place(s.track(0), s.track(1)));
        const std::string key = s.pressStripKey(64);
        QVERIFY2(has(key, "program:0/channel:0/pitch:64/"), key.c_str());
        QVERIFY(s.shell()->rollEditor()->layers().active() == s.track(1));
    }
    void noActiveTrackIsPiano() {
        Studio s;
        QVERIFY(s.place(s.track(1), StableId{0}));  // the single roll has the strings; the layered roll has no active track
        QVERIFY(s.shell()->rollEditor()->layers().active() == StableId{0});
        const std::string key = s.pressLayeredKey(64);
        QVERIFY2(has(key, "program:0/channel:0/"), key.c_str());
    }
    void lockedOrMutedTrackStillSounds() {
        Studio s;
        QVERIFY(s.place(s.track(0), s.track(1)));
        QVERIFY(s.edit([](Composition& c) { c.tracks[1].locked = c.tracks[1].muted = true; }));
        const std::string key = s.pressLayeredKey(64);
        QVERIFY2(has(key, "program:48/channel:1/"), key.c_str());
    }
    // The roll makes another track active when its own is removed; the key follows it, never the removed one. That track isn't a piano
    // here, so its sound can't be taken for the one of no track.
    void removedTrackIsNotHeard() {
        Studio s;
        QVERIFY(s.place(s.track(0), s.track(1)));
        QVERIFY(s.edit([](Composition& c) {
            c.tracks[0].program = 24;
            c.tracks.erase(c.tracks.begin() + 1);
        }));
        const StableId now = s.shell()->rollEditor()->layers().active();
        const std::string key = s.pressLayeredKey(64);
        qInfo("active after the removal: %llu, first track %llu; %s", static_cast<unsigned long long>(now), static_cast<unsigned long long>(s.track(0)), key.c_str());
        QCOMPARE(now, s.track(0));
        QVERIFY2(has(key, "program:24/channel:0/"), key.c_str());
    }
    void otherTrackRetriggers() {
        Studio s;
        auto* a = s.w->keyAuditioner();
        QVERIFY(a->press(64, nullptr, 96, s.track(0)));
        QVERIFY(has(s.w->transport()->snapshot().contentKey, "program:0/channel:0/"));
        QVERIFY(a->press(64, nullptr, 96, s.track(1)));  // same pitch and velocity, another track
        const std::string key = s.w->transport()->snapshot().contentKey;
        a->release();
        QVERIFY2(has(key, "program:48/channel:1/"), key.c_str());
        QCOMPARE(a->lastStopReason(), QString("release"));
    }
    void keyChangesNothing() {
        Studio s;
        QVERIFY(s.place(s.track(0), s.track(1)));
        StudioDocument* doc = s.w->document();
        const std::string notes = toJson(doc->comp()).dump();
        const QString version = doc->revisionToken();
        const bool canUndo = doc->canUndo(), dirty = doc->dirty();
        const std::function<std::string()> sounds[] = {[&] { return s.pressLayeredKey(60); }, [&] { return s.pressVelocityBar(s.track(1), 1); },
                                                       [&] { return s.dragNote(s.track(1), 1); }, [&] { return s.pressStripKey(61); }};
        for (const auto& sound : sounds) {
            const std::string key = sound();
            QVERIFY2(has(key, "key:program:"), key.c_str());
            QCOMPARE(toJson(doc->comp()).dump(), notes);
            QCOMPARE(doc->revisionToken(), version);
            QCOMPARE(doc->canUndo(), canUndo);
            QCOMPARE(doc->dirty(), dirty);
        }
    }
};

MG_QTEST_MAIN(test_mg4489_layered_key_sound, TestMg4489LayeredKeySound)
#include "test_mg4489_layered_key_sound.moc"
