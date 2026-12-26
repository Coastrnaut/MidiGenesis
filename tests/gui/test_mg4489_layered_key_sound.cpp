// MG-4489: in the Studio 2.0 shell, a key of the layered roll's keyboard sounds with the layered roll's active track, not
// with the track of the single-track roll. The roll's drag sound and the velocity lane share that output. The
// single-track roll's own key strip keeps its own track. No active track gives piano. A key never edits the song.
#include "mg_test_main.h"
#include <QAction>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>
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
    // The single-track roll on `single`, the layered roll on `layered`, each set only through its own roll.
    bool place(StableId single, StableId layered) {
        w->pianoRoll()->setTrack(single);
        return shell()->rollEditor()->setActiveTrack(layered).ok() && w->pianoRoll()->track() == single;
    }
    std::string pressLayeredKey(int pitch) {
        auto* kb = shell()->rollKeyboard();
        if (!kb || !kb->audition().output()) return "no output";
        kb->audition().output()->noteOn(pitch, 96);
        const std::string key = w->transport()->snapshot().contentKey;
        kb->audition().output()->noteOff(pitch);
        return key;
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
    void velocityLaneAndDragShareTheOutput() {
        Studio s;
        auto* kb = s.shell()->rollKeyboard();
        QVERIFY(kb && kb->audition().output());
        QCOMPARE(s.shell()->velocityLane()->audition().output(), kb->audition().output());
        QCOMPARE(s.shell()->layeredRoll()->auditionOutput(), kb->audition().output());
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
        QVERIFY(s.w->keyAuditioner()->press(64));  // the single-track strip's path: no track named
        const std::string key = s.w->transport()->snapshot().contentKey;
        s.w->keyAuditioner()->release();
        QVERIFY2(has(key, "program:0/channel:0/"), key.c_str());
    }
    void noActiveTrackIsPiano() {
        Studio s;
        s.w->pianoRoll()->setTrack(s.track(1));
        auto* out = dynamic_cast<TransportAuditionOutput*>(s.shell()->rollKeyboard()->audition().output());
        QVERIFY(out);
        // A layered roll with no active track: the output asks for track 0, which gives piano.
        QVERIFY(s.w->keyAuditioner()->press(64, nullptr, 96, StableId{0}));
        const std::string key = s.w->transport()->snapshot().contentKey;
        s.w->keyAuditioner()->release();
        QVERIFY2(has(key, "program:0/channel:0/"), key.c_str());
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
        const std::string before = toJson(s.w->document()->comp()).dump();
        const bool canUndo = s.w->document()->canUndo(), dirty = s.w->document()->dirty();
        (void)s.pressLayeredKey(60);
        (void)s.pressLayeredKey(61);
        QCOMPARE(toJson(s.w->document()->comp()).dump(), before);
        QCOMPARE(s.w->document()->canUndo(), canUndo);
        QCOMPARE(s.w->document()->dirty(), dirty);
    }
};

MG_QTEST_MAIN(test_mg4489_layered_key_sound, TestMg4489LayeredKeySound)
#include "test_mg4489_layered_key_sound.moc"
