// MG-523 external MIDI output. Evidence classes are kept apart:
//   MOCK             every behaviour slot drives MockMidiOutputPort with a MOCK clock (timing measured on that clock);
//   API-ENUMERATION  winmmOutputEnumerationSmoke reads the real WinMM output list, opens nothing, asserts no count;
//   ACTUAL           playing to a real device and listening for stuck notes is owner-pending, never claimed here.
#include "mg_test_main.h"
#include <QAction>
#include <QComboBox>
#include <QLabel>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "accessible_naming.h"
#include "mainwindow.h"
#include "midi_devices_dialog.h"
#include "midigenesis/midi/live.h"
#include "midigenesis/midi/output_schedule.h"
#include "midigenesis/qt/midi_devices.h"

using namespace mg;
using namespace mg::gui;
using mg::qt::MidiOutputService;
using mg::qt::MockMidiOutputPort;

namespace {
struct Rig {
    std::int64_t now = 0;
    MockMidiOutputPort* port = nullptr;
    std::shared_ptr<MockMidiOutputPort::Log> log;
};
MainWindow::Options opts(QTemporaryDir& d, Rig* rig) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [rig] {
        auto p = std::make_unique<MockMidiOutputPort>();
        p->setDevices({"Synth A", "Synth B"});
        p->setClock([rig] { return rig->now; });
        rig->port = p.get();
        rig->log = p->log();
        return std::unique_ptr<qt::MidiOutputPort>(std::move(p));
    };
    return o;
}
// Notes at 0, 0.5 and 1.0 s (0.4 s long) on channel 1, program 5; a muted track on channel 2.
Composition piece() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track a;
    a.id = c.allocateId();
    a.name = "Lead";
    a.program = 5;
    for (int i = 0; i < 3; ++i) a.notes.push_back({c.allocateId(), Tick(i) * 480, 384, 60 + 2 * i, 100});
    c.tracks.push_back(a);
    Track m = a;
    m.id = c.allocateId();
    m.name = "Muted";
    m.channel = 1;
    m.muted = true;
    for (auto& n : m.notes) n.id = c.allocateId();
    c.tracks.push_back(m);
    return c;
}
void connectOutput(MainWindow& w, Rig& rig) {
    w.midiOutput()->setClock([&rig] { return rig.now; });
    QVERIFY(w.midiOutput()->choose("Synth A").ok());
}
int countStatus(const std::vector<MockMidiOutputPort::Sent>& s, std::uint32_t mask, std::uint32_t value) {
    int n = 0;
    for (const auto& m : s) n += (m.packed & mask) == value ? 1 : 0;
    return n;
}
// The safe reset at the end of `sent`: 64 controller messages (64, 120, 121, 123 on 16 channels).
bool endsWithSafeReset(const std::vector<MockMidiOutputPort::Sent>& sent) {
    const auto reset = midi::output::safeResetMessages({});
    if (sent.size() < reset.size()) return false;
    for (std::size_t i = 0; i < reset.size(); ++i)
        if (sent[sent.size() - reset.size() + i].packed != reset[i]) return false;
    return true;
}
// Every note-on that went out has a later note-off for the same channel and pitch.
bool nothingLeftSounding(const std::vector<MockMidiOutputPort::Sent>& sent) {
    std::vector<std::pair<int, int>> on;
    for (const auto& m : sent) {
        const int st = int(m.packed & 0xF0u), ch = int(m.packed & 0x0Fu), p = int((m.packed >> 8) & 0x7Fu), v = int((m.packed >> 16) & 0x7Fu);
        if (st == 0x90 && v > 0) on.emplace_back(ch, p);
        if (st == 0x80 || (st == 0x90 && v == 0)) {
            auto it = std::find(on.begin(), on.end(), std::make_pair(ch, p));
            if (it != on.end()) on.erase(it);
        }
    }
    return on.empty();
}
std::string json(MainWindow& w) { return toJson(w.document()->comp()).dump(); }
}  // namespace

class TestMidiOutput : public QObject {
    Q_OBJECT
private slots:
    void nothingOpenedAndExplicitChoice() {  // US1, FR-001
        QTemporaryDir d;
        Rig rig;
        {
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            s.setValue("midi/outputDevice", "Synth B");
        }
        MainWindow w(opts(d, &rig));
        QCOMPARE(rig.log->opens, 0);
        QCOMPARE(w.midiOutput()->state(), MidiOutputService::State::Off);
        auto* combo = w.midiDevicesDialog()->findChild<QComboBox*>("midiOutputDevice");
        QVERIFY(combo);
        QCOMPARE(combo->currentText(), QString("Synth B"));  // preselected only
        QCOMPARE(rig.log->opens, 0);
        combo->setCurrentIndex(combo->findText("Synth A"));
        QCOMPARE(w.midiOutput()->state(), MidiOutputService::State::Connected);
        QCOMPARE(w.midiOutput()->deviceName(), QString("Synth A"));
        QCOMPARE(rig.log->opens, 1);
        combo->setCurrentIndex(0);  // None
        QCOMPARE(w.midiOutput()->state(), MidiOutputService::State::Off);
        QVERIFY(!rig.port->isOpen());
        QVERIFY(w.midiDevicesDialog()->findChild<QLabel*>("midiOutputStatus")->text().contains("off"));
        // T013: a missing device is refused with a reason; nothing is opened.
        auto missing = w.midiOutput()->choose("Synth Z");
        QVERIFY(!missing.ok());
        QCOMPARE(missing.error().code, std::string("midi.device_missing"));
        QCOMPARE(w.midiOutput()->state(), MidiOutputService::State::Failed);
        QVERIFY(w.midiOutput()->statusText().contains("not connected"));
        QCOMPARE(rig.log->opens, 1);
    }

    void sharedChannelIsSaidInTheStatusLine() {  // MG-3546 A1-FR-004: the device has 16 channels
        QTemporaryDir d;
        Rig rig;
        MainWindow w(opts(d, &rig));
        w.document()->setComposition(piece(), "test");
        connectOutput(w, rig);
        QVERIFY(w.playExternal().ok());
        QVERIFY(!w.statusBar()->currentMessage().contains("share a MIDI channel"));
        w.midiOutput()->stop();
        Composition mixed = piece();
        mixed.tracks[1].muted = false;
        mixed.tracks[1].channel = mixed.tracks[0].channel;
        mixed.tracks[1].program = mixed.tracks[0].program + 1;
        w.document()->setComposition(mixed, "test");
        QVERIFY(w.playExternal().ok());
        QVERIFY2(w.statusBar()->currentMessage().contains("2 tracks share a MIDI channel"), qPrintable(w.statusBar()->currentMessage()));
        w.midiOutput()->stop();
    }

    void timingFollowsTheMockClock() {  // US2, FR-002, FR-003, SC-001 (MOCK timing)
        QTemporaryDir d;
        Rig rig;
        MainWindow w(opts(d, &rig));
        w.document()->setComposition(piece(), "test");
        connectOutput(w, rig);
        const auto schedule = midi::output::scheduleComposition(w.document()->comp());
        QVERIFY(w.playExternal().ok());
        QVERIFY(w.midiOutput()->playing());
        // At t = 0: program change, then the first note-on.
        QCOMPARE(int(rig.log->sent.size()), 2);
        QCOMPARE(rig.log->sent[0].packed, midi::live::packShort(0xC0, 5, 0));
        QCOMPARE(rig.log->sent[1].packed, midi::live::packShort(0x90, 60, 100));
        // Pump every 2 ms of mock time (the service's timer interval) until the song ends.
        while (w.midiOutput()->playing() && rig.now < 3000) {
            rig.now += MidiOutputService::kTimerIntervalMs;
            w.midiOutput()->pump();
            if (rig.now == 398) QCOMPARE(int(rig.log->sent.size()), 2);  // the first note-off is due at 400 ms: nothing early
        }
        QVERIFY(!w.midiOutput()->playing());
        // Everything scheduled went out in order, never early and at most one timer interval late; nothing from the
        // muted track (channel 2); then the end-of-song safe reset and the device reset.
        QCOMPARE(rig.log->sent.size(), schedule.size() + 64);
        for (std::size_t i = 0; i < schedule.size(); ++i) {
            QCOMPARE(rig.log->sent[i].packed, schedule[i].packed);
            const double due = schedule[i].seconds * 1000.0;
            QVERIFY2(double(rig.log->sent[i].atMs) >= due - 1e-6, "sent early");
            QVERIFY2(double(rig.log->sent[i].atMs) <= due + MidiOutputService::kTimerIntervalMs, "sent late");
            QVERIFY((rig.log->sent[i].packed & 0x0Fu) != 1u);
        }
        QVERIFY(endsWithSafeReset(rig.log->sent));
        QCOMPARE(rig.log->resets, 1);
        QVERIFY(nothingLeftSounding(rig.log->sent));
    }

    void everyStopPathSendsTheSafeReset() {  // US3, FR-004, FR-005, SC-002
        QTemporaryDir d;
        Rig rig;
        std::shared_ptr<MockMidiOutputPort::Log> log;
        {
            MainWindow w(opts(d, &rig));
            log = rig.log;
            w.document()->setComposition(piece(), "test");
            connectOutput(w, rig);
            auto stopMidNote = [&](const std::function<void()>& stopper, const char* path) {
                rig.now = 0;
                const int resets = log->resets;
                QVERIFY2(w.playExternal().ok(), path);
                QVERIFY2(w.midiOutput()->soundingNotes() == 1, path);  // the first note is sounding
                stopper();
                QVERIFY2(!w.midiOutput()->playing(), path);
                QVERIFY2(w.midiOutput()->soundingNotes() == 0, path);
                QVERIFY2(endsWithSafeReset(log->sent), path);
                QVERIFY2(log->resets >= resets + 1, path);
                QVERIFY2(nothingLeftSounding(log->sent), path);
                // The note-off for the struck note precedes the 64 controller messages.
                QVERIFY2(log->sent[log->sent.size() - 65].packed == midi::live::packShort(0x80, 60, 0), path);
            };
            stopMidNote([&] { w.findChild<QAction*>("actionStop")->trigger(); }, "Transport > Stop");
            stopMidNote([&] { w.findChild<QAction*>("actionMidiPanic")->trigger(); }, "MIDI panic");
            stopMidNote([&] { QVERIFY(w.midiOutput()->choose("Synth B").ok()); }, "device change");
            stopMidNote([&] { QVERIFY(w.playExternal().ok()); w.midiOutput()->stop(); }, "restart");
            // Panic while idle still sends the 64 controller messages and the device reset.
            const auto before = log->sent.size();
            w.midiOutput()->panic();
            QCOMPARE(log->sent.size(), before + 64);
            // Studio close while playing: the last thing the device receives is the safe reset.
            rig.now = 0;
            QVERIFY(w.playExternal().ok());
        }
        QVERIFY(endsWithSafeReset(log->sent));
        QVERIFY(nothingLeftSounding(log->sent));
        QVERIFY(log->closes >= 1);
    }

    void lostDeviceStopsPlayback() {  // US4, FR-006, SC-004
        QTemporaryDir d;
        Rig rig;
        MainWindow w(opts(d, &rig));
        w.document()->setComposition(piece(), "test");
        connectOutput(w, rig);
        QVERIFY(w.playExternal().ok());
        rig.port->unplug();
        rig.now = 500;
        w.midiOutput()->pump();
        QVERIFY(!w.midiOutput()->playing());
        QCOMPARE(w.midiOutput()->state(), MidiOutputService::State::Lost);
        QVERIFY(w.midiOutput()->statusText().contains("disconnected"));
        const int attempts = rig.log->attempts;
        rig.now = 2000;
        w.midiOutput()->pump();
        w.midiOutput()->panic();  // nothing is attempted on a device that is gone
        QCOMPARE(rig.log->attempts, attempts);
        QCOMPARE(rig.log->opens, 1);  // nothing else opened
    }

    void refusalsAndOneSoundSource() {  // edge cases, FR-007, FR-008, SC-003
        QTemporaryDir d;
        Rig rig;
        MainWindow w(opts(d, &rig));
        auto noOutput = w.playExternal();
        QVERIFY(!noOutput.ok());
        QCOMPARE(noOutput.error().code, std::string("midi.no_output"));
        connectOutput(w, rig);
        auto empty = w.playExternal();  // empty song
        QVERIFY(!empty.ok());
        QCOMPARE(empty.error().code, std::string("midi.empty"));
        w.document()->setComposition(piece(), "test");
        const std::string before = json(w);
        // In-app Play stops external playback (with the safe reset).
        QVERIFY(w.playExternal().ok());
        w.togglePlayback();
        QVERIFY(!w.midiOutput()->playing());
        QVERIFY(endsWithSafeReset(rig.log->sent));
        QVERIFY(w.transport()->isPlaying());
        // Play external stops the in-app transport.
        QVERIFY(w.playExternal().ok());
        QVERIFY(!w.transport()->isPlaying());
        // Song edits during playback: the running playback keeps its material; the song itself is never changed by output.
        QVERIFY(w.document()->apply("edit", [](Composition& c) { c.tracks[0].notes[2].pitch = 72; return okStatus(); }));
        rig.now = 1100;
        w.midiOutput()->pump();
        QVERIFY(countStatus(rig.log->sent, 0xFFFF, midi::live::packShort(0x90, 64, 0) & 0xFFFF) >= 1);  // the started material
        w.midiOutput()->stop();
        w.document()->undo();
        QCOMPARE(json(w), before);
    }

    void menuAndDialogAreNamed() {  // FR-010
        QTemporaryDir d;
        Rig rig;
        MainWindow w(opts(d, &rig));
        QVERIFY(w.findChild<QAction*>("actionPlayExternal"));
        QVERIFY(w.findChild<QAction*>("actionMidiPanic"));
        auto* dlg = w.midiDevicesDialog();
        dlg->show();
        QVERIFY(!dlg->findChild<QComboBox*>("midiOutputDevice")->accessibleName().isEmpty());
        QCOMPARE(dlg->findChild<QLabel*>("midiOutputStatus")->focusPolicy(), Qt::NoFocus);
        const auto defects = namingDefects(dlg);
        for (const auto& df : defects) qWarning("%s %s", qPrintable(df.rule), qPrintable(df.path));
        QVERIFY(defects.isEmpty());
        dlg->close();
    }

    void winmmOutputEnumerationSmoke() {  // API-ENUMERATION: real WinMM list only; nothing opened, no count asserted
#ifndef _WIN32
        QSKIP("WinMM is the Windows MIDI API; off Windows the native port is the 'none' stand-in (fix round F1)");
#endif
        auto port = qt::makeWinMmOutputPort();
        QCOMPARE(port->apiName(), QString("WinMM"));
        const QStringList names = port->deviceNames();
        for (const auto& n : names) QVERIFY(!n.isEmpty());
        QVERIFY(!port->isOpen());
        qInfo("API-ENUMERATION: WinMM reports %lld MIDI output device(s); none opened (not device evidence)", static_cast<long long>(names.size()));
    }
};

MG_QTEST_MAIN(test_midi_output, TestMidiOutput)
#include "test_midi_output.moc"
