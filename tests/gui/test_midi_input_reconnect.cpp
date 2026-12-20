// MG-1434 (MOCK input through MG-521's MockMidiInputPort; no device, no driver): while a track is record-armed, an
// unplugged MIDI input that comes back under exactly the same name is reopened and the armed track records from it
// again; the status names the device, the track and the measured input latency. A device of another name is never
// opened, and with no arm nothing reopens on its own (MG-521's explicit-choice rule, test_midi_input).
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include "mainwindow.h"
#include "midi_recorder.h"
#include "midigenesis/qt/midi_devices.h"

using namespace mg;
using namespace mg::gui;
using mg::qt::MidiInputService;
using mg::qt::MockMidiInputPort;

namespace {
MainWindow::Options opts(QTemporaryDir& d, MockMidiInputPort** mock) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [mock] {
        auto p = std::make_unique<MockMidiInputPort>();
        p->setDevices({"Keys A"});
        *mock = p.get();
        return std::unique_ptr<qt::MidiInputPort>(std::move(p));
    };
    return o;
}
Composition piece() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    for (const char* name : {"Piano", "Bass"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.channel = static_cast<decltype(t.channel)>(c.tracks.size());
        c.tracks.push_back(t);
    }
    return c;
}
}  // namespace

class TestMidiInputReconnect : public QObject {
    Q_OBJECT
private slots:
    void reconnectSameName() {
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        w.document()->setComposition(piece(), "test");
        auto* in = w.midiInput();
        auto* rec = w.midiRecorder();
        const StableId piano = w.document()->comp().tracks[0].id;
        QVERIFY(in->choose("Keys A").ok());
        QVERIFY(rec->arm(piano));
        QVERIFY(in->reconnectSameName());

        // Known delays on a test clock: 3, 5, 4, 9, 2 ms -> median 4 ms.
        const std::int64_t now = 10000;
        in->setClock([t = now] { return t; });  // init-capture: Clang warns that a constant needs no capture
        for (int delay : {3, 5, 4, 9, 2}) {
            mock->inject(midi::live::packShort(0x90, 60, 90), now - delay);
            mock->inject(midi::live::packShort(0x80, 60, 0), now - delay);
        }
        QTRY_COMPARE(in->latencySamples(), 10);
        QCOMPARE(in->inputLatencyMs().value_or(-1), 4);
        const int opensBefore = mock->openCount();

        mock->unplug();
        QTRY_COMPARE(in->state(), MidiInputService::State::Lost);
        QVERIFY(in->presenceCheckActive());  // still looking for "Keys A" while armed
        QCOMPARE(rec->armedTrack(), piano);

        // Another name, or a disambiguated duplicate, is never opened.
        mock->setDevices({"Keys B"});
        in->checkPresence();
        QCOMPARE(in->state(), MidiInputService::State::Lost);
        mock->setDevices({"Keys B", "Keys A (2)"});
        in->checkPresence();
        QCOMPARE(in->state(), MidiInputService::State::Lost);
        QCOMPARE(mock->openCount(), opensBefore);

        // The same name comes back (at another index): it alone is reopened.
        mock->setDevices({"Keys B", "Keys A"});
        in->checkPresence();
        QCOMPARE(in->state(), MidiInputService::State::Connected);
        QCOMPARE(in->reason(), QString("reconnected"));
        QCOMPARE(in->deviceName(), QString("Keys A"));
        QCOMPARE(mock->openCount(), opensBefore + 1);
        QCOMPARE(mock->openedIndex(), 1);
        QCOMPARE(in->reconnects(), 1);
        QCOMPARE(rec->armedTrack(), piano);
        QVERIFY(!rec->recording());  // a reconnect never starts a take
        QCOMPARE(in->inputLatencyMs().value_or(-1), 4);  // kept for the same name
        QCOMPARE(rec->statusText(), QString("MIDI input Keys A is back: Piano is armed on it again (input latency 4 ms, measured)"));

        // The armed track records from the reconnected device.
        in->setClock({});
        QVERIFY(rec->start());
        const auto base = in->messageCount();
        const auto o = rec->originMs();
        mock->inject(midi::live::packShort(0x90, 67, 100), o + 0);
        mock->inject(midi::live::packShort(0x80, 67, 0), o + 250);
        QTRY_COMPARE(in->messageCount(), base + 2);
        QVERIFY(rec->stop());
        QCOMPARE(int(rec->pendingTake().size()), 1);
        QCOMPARE(int(rec->pendingTake()[0].pitch), 67);
        QCOMPARE(rec->armedTrack(), piano);
        qInfo().noquote() << QString("[MOCK] armed replug: 1 reopen of 'Keys A', 0 other opens; status '%1'").arg(in->statusText());
    }

    void notMeasuredYet() {
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        w.document()->setComposition(piece(), "test");
        auto* in = w.midiInput();
        auto* rec = w.midiRecorder();
        QVERIFY(in->choose("Keys A").ok());
        QVERIFY(rec->arm(w.document()->comp().tracks[1].id));
        mock->unplug();
        QTRY_COMPARE(in->state(), MidiInputService::State::Lost);
        // Busy in another program when it returns: stays Lost with the reason, the next check tries again.
        mock->setBusy("Keys A");
        mock->setDevices({"Keys A"});
        in->checkPresence();
        QCOMPARE(in->state(), MidiInputService::State::Lost);
        QCOMPARE(in->reason(), QString("midi.device_busy"));
        QVERIFY(in->presenceCheckActive());
        mock->setBusy(QString());
        in->checkPresence();
        QCOMPARE(in->state(), MidiInputService::State::Connected);
        QCOMPARE(rec->statusText(), QString("MIDI input Keys A is back: Bass is armed on it again (input latency not measured yet)"));
    }

    void noReconnectWhenDisarmedOrAnotherChoice() {  // FR-006, FR-007
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        w.document()->setComposition(piece(), "test");
        auto* in = w.midiInput();
        auto* rec = w.midiRecorder();
        QVERIFY(in->choose("Keys A").ok());
        QVERIFY(rec->arm(w.document()->comp().tracks[0].id));
        rec->disarm();
        QVERIFY(!in->reconnectSameName());
        const int opens = mock->openCount();
        mock->unplug();
        QTRY_COMPARE(in->state(), MidiInputService::State::Lost);
        QVERIFY(!in->presenceCheckActive());
        mock->setDevices({"Keys A"});
        in->checkPresence();
        QCOMPARE(in->state(), MidiInputService::State::Lost);
        QCOMPARE(mock->openCount(), opens);

        // Armed again, but the musician turns the input off while lost: no reconnect to the old name.
        QVERIFY(rec->arm(w.document()->comp().tracks[0].id));
        in->turnOff();
        in->checkPresence();
        QCOMPARE(in->state(), MidiInputService::State::Off);
        QCOMPARE(mock->openCount(), opens);
    }
};

MG_QTEST_MAIN(test_midi_input_reconnect, TestMidiInputReconnect)
#include "test_midi_input_reconnect.moc"
