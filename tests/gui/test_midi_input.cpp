// MG-521 MIDI input. Evidence classes are kept apart:
//   MOCK             every behaviour slot below drives MockMidiInputPort (no device, no driver);
//   API-ENUMERATION  winmmEnumerationSmoke reads the real WinMM device list, opens nothing, asserts no count;
//   ACTUAL           playing a real device is owner-pending and never performed or claimed here.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
#include <thread>

#include "accessible_naming.h"
#include "midi_devices_dialog.h"
#include "mainwindow.h"
#include "midigenesis/qt/midi_devices.h"

using namespace mg;
using namespace mg::gui;
using mg::qt::MidiInputService;
using mg::qt::MockMidiInputPort;

namespace {
MainWindow::Options opts(QTemporaryDir& d, MockMidiInputPort** mock, QStringList devices = {"Keys A", "Keys B"}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [mock, devices] {
        auto p = std::make_unique<MockMidiInputPort>();
        p->setDevices(devices);
        *mock = p.get();
        return std::unique_ptr<qt::MidiInputPort>(std::move(p));
    };
    return o;
}
Composition piece() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track a;
    a.id = c.allocateId();
    a.name = "Piano";
    a.channel = 0;
    for (int n = 0; n < 4; ++n) a.notes.push_back({c.allocateId(), Tick(n) * 480, 400, 60 + n, 90});
    c.tracks.push_back(a);
    return c;
}
std::uint32_t noteOn(int pitch, int vel, int ch = 0) { return midi::live::packShort(0x90 | ch, pitch, vel); }
int undoDepth(StudioDocument* doc) {
    int n = 0;
    while (doc->canUndo()) { doc->undo(); ++n; }
    for (int i = 0; i < n; ++i) doc->redo();
    return n;
}
}  // namespace

class TestMidiInput : public QObject {
    Q_OBJECT
private slots:
    void nothingIsOpenedAtStartup() {  // FR-001, SC-001 (MOCK)
        QTemporaryDir d;
        {
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            s.setValue("midi/inputDevice", "Keys B");  // remembered, but never auto-opened (FR-008)
        }
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        QCoreApplication::processEvents();
        QVERIFY(mock);
        QCOMPARE(mock->openCount(), 0);
        QCOMPARE(mock->enumerations(), 0);
        QCOMPARE(w.midiInput()->state(), MidiInputService::State::Off);
        QCOMPARE(w.midiInput()->statusText(), QString("MIDI input: off"));
        // Opening the dialog lists devices and preselects the remembered name, still without opening it.
        auto* dlg = w.midiDevicesDialog();
        QVERIFY(dlg);
        auto* combo = dlg->findChild<QComboBox*>("midiInputDevice");
        QVERIFY(combo);
        QCOMPARE(combo->currentText(), QString("Keys B"));
        QCOMPARE(mock->openCount(), 0);
        QCOMPARE(w.midiInput()->state(), MidiInputService::State::Off);
    }

    void chooseAndChooseNone() {  // US1, FR-002, FR-003 (MOCK)
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        auto* svc = w.midiInput();
        QCOMPARE(svc->devices(), (QStringList{"Keys A", "Keys B"}));
        QSignalSpy changed(svc, &MidiInputService::stateChanged);
        QVERIFY(svc->choose("Keys B").ok());
        QCOMPARE(mock->openedIndex(), 1);
        QCOMPARE(svc->state(), MidiInputService::State::Connected);
        QCOMPARE(svc->statusText(), QString("MIDI input: Keys B (connected)"));
        QVERIFY(changed.count() >= 1);
        QVERIFY(w.statusText().contains("Keys B"));
        {
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            QCOMPARE(s.value("midi/inputDevice").toString(), QString("Keys B"));
        }
        QVERIFY(svc->choose(QString()).ok());
        QCOMPARE(svc->state(), MidiInputService::State::Off);
        QVERIFY(!mock->isOpen());
        QCOMPARE(svc->statusText(), QString("MIDI input: off"));
        // Through the dialog: choosing a combo entry opens it; None closes it.
        auto* combo = w.midiDevicesDialog()->findChild<QComboBox*>("midiInputDevice");
        combo->setCurrentIndex(combo->findText("Keys A"));
        QCOMPARE(svc->deviceName(), QString("Keys A"));
        QCOMPARE(mock->openedIndex(), 0);
        combo->setCurrentIndex(0);  // None
        QCOMPARE(svc->state(), MidiInputService::State::Off);
        QCOMPARE(mock->openCount(), 2);  // Keys B, Keys A; None opens nothing
    }

    void deliversInOrderWithTimestamps() {  // FR-005, SC-002 (MOCK, including a foreign thread)
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        auto* svc = w.midiInput();
        QVERIFY(svc->choose("Keys A").ok());
        QList<midi::live::ShortMessage> got;
        connect(svc, &MidiInputService::messageReceived, this, [&](const midi::live::ShortMessage& m) { got.push_back(m); });
        std::thread driver([mock] {  // the WinMM callback runs on a driver thread; the mock imitates it
            for (int i = 0; i < 10; ++i) mock->inject(noteOn(60 + i, 100), 10 * i);
            mock->inject(0xF8u, 101);                                 // clock: dropped
            mock->inject(midi::live::packShort(0x80, 60, 0), 120);   // note off
        });
        driver.join();
        QTRY_COMPARE(got.size(), 11);
        for (int i = 0; i < 10; ++i) {
            QCOMPARE(got[i].data1, 60 + i);
            QCOMPARE(got[i].timeMs, qint64(10 * i));
        }
        QCOMPARE(got.back().kind, midi::live::MessageKind::NoteOff);
        QCOMPARE(svc->messageCount(), qint64(11));
        // The dialog shows activity without taking focus.
        auto* activity = w.midiDevicesDialog()->findChild<QLabel*>("midiInputActivity");
        mock->inject(noteOn(60, 100), 500);
        QTRY_VERIFY(activity->text().contains("C4 (60) velocity 100"));
        QCOMPARE(activity->focusPolicy(), Qt::NoFocus);
        // Nothing after None: posts in flight are dropped by the generation check.
        mock->inject(noteOn(70, 100), 600);
        QVERIFY(svc->choose(QString()).ok());
        QCoreApplication::processEvents();
        QCOMPARE(svc->messageCount(), qint64(0));
        QCOMPARE(got.size(), 12);
    }

    void receivingNeverChangesTheSong() {  // US2, FR-006, SC-003 (MOCK)
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        w.document()->setComposition(piece(), "test");
        const std::string before = toJson(w.document()->comp()).dump();
        const int undo = undoDepth(w.document());  // walks undo/redo, so the token is read afterwards
        const QString token = w.document()->revisionToken();
        QVERIFY(w.midiInput()->choose("Keys A").ok());
        for (int i = 0; i < 1000; ++i) mock->inject(i % 2 ? midi::live::packShort(0x80, 60 + i % 12, 0) : noteOn(60 + i % 12, 90), i);
        QTRY_COMPARE(w.midiInput()->messageCount(), qint64(1000));
        QCOMPARE(toJson(w.document()->comp()).dump(), before);
        QCOMPARE(w.document()->revisionToken(), token);
        QCOMPARE(undoDepth(w.document()), undo);
    }

    void unplugIsReportedAndNothingElseOpens() {  // US3, FR-004, SC-004 (MOCK)
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        auto* svc = w.midiInput();
        QVERIFY(svc->choose("Keys B").ok());
        const int opens = mock->openCount();
        mock->unplug();  // the driver reports a close the service did not request
        QTRY_COMPARE(svc->state(), MidiInputService::State::Lost);
        QCOMPARE(svc->reason(), QString("disconnected"));
        QCOMPARE(svc->statusText(), QString("MIDI input: Keys B disconnected"));
        QVERIFY(w.statusText().contains("disconnected"));
        QCOMPARE(mock->openCount(), opens);  // Keys A is still present but never opened
        QVERIFY(!mock->isOpen());
        mock->inject(noteOn(60, 100), 1);  // late message after the loss
        QCoreApplication::processEvents();
        QCOMPARE(svc->messageCount(), qint64(0));
        // Coming back: only an explicit new choice reopens it.
        mock->setDevices({"Keys A", "Keys B"});
        svc->checkPresence();
        QCOMPARE(svc->state(), MidiInputService::State::Lost);
        QVERIFY(svc->choose("Keys B").ok());
        QCOMPARE(svc->state(), MidiInputService::State::Connected);
    }

    void presencePollDetectsRemoval() {  // FR-011 (MOCK; the driver gave no close notice)
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        auto* svc = w.midiInput();
        QVERIFY(svc->choose("Keys A").ok());
        QCOMPARE(svc->presenceIntervalMs(), 2000);
        QVERIFY(svc->presenceCheckActive());
        mock->setDevices({"Keys B"});
        svc->checkPresence();
        QCOMPARE(svc->state(), MidiInputService::State::Lost);
        QVERIFY(!svc->presenceCheckActive());
        QVERIFY(!mock->isOpen());
    }

    void busyAndMissingDevices() {  // US3 (MOCK)
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        auto* svc = w.midiInput();
        mock->setBusy("Keys B");
        auto busy = svc->choose("Keys B");
        QVERIFY(!busy.ok());
        QCOMPARE(busy.error().code, std::string("midi.device_busy"));
        QCOMPARE(svc->state(), MidiInputService::State::Failed);
        QVERIFY(svc->statusText().contains("in use by another program"));
        QVERIFY(!mock->isOpen());
        auto missing = svc->choose("Keys Z");
        QVERIFY(!missing.ok());
        QCOMPARE(missing.error().code, std::string("midi.device_missing"));
        QVERIFY(!mock->isOpen());
        QVERIFY(svc->choose(QString()).ok());
        QCOMPARE(svc->state(), MidiInputService::State::Off);
    }

    void duplicateNamesAndRemembered() {  // edge cases (MOCK)
        QCOMPARE(qt::disambiguateDeviceNames({"USB MIDI", "USB MIDI", "Other", "USB MIDI"}),
                 (QStringList{"USB MIDI", "USB MIDI (2)", "Other", "USB MIDI (3)"}));
        QTemporaryDir d;
        {
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            s.setValue("midi/inputDevice", "Gone keys");
        }
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock, {"USB MIDI", "USB MIDI"}));
        auto* svc = w.midiInput();
        // The remembered device is absent: shown as not connected, preselected, never opened.
        auto* combo = w.midiDevicesDialog()->findChild<QComboBox*>("midiInputDevice");
        const int gone = combo->findText("Gone keys (not connected)");
        QVERIFY(gone > 0);
        QCOMPARE(combo->currentIndex(), gone);
        QCOMPARE(mock->openCount(), 0);
        QVERIFY(svc->choose("USB MIDI (2)").ok());
        QCOMPARE(mock->openedIndex(), 1);
        QCOMPARE(combo->currentText(), QString("USB MIDI (2)"));
        QVERIFY(svc->choose(QString()).ok());
        QCOMPARE(mock->openCount(), 1);
        // No devices at all.
        mock->setDevices({});
        w.midiDevicesDialog()->refresh();
        auto* status = w.midiDevicesDialog()->findChild<QLabel*>("midiInputStatus");
        QVERIFY(status->text().contains("No MIDI input device was found"));
    }

    void dialogIsNamedAndMenuListed() {  // US4, FR-009 (MOCK)
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        auto* a = w.findChild<QAction*>("actionMidiDevices");
        QVERIFY(a);
        QVERIFY(a->text().contains("&d"));  // access key D
        a->trigger();
        auto* dlg = w.midiDevicesDialog();
        QVERIFY(dlg->isVisible());
        for (const char* name : {"midiInputDevice", "midiRefresh"}) {
            auto* wd = dlg->findChild<QWidget*>(name);
            QVERIFY2(wd, name);
            QVERIFY2(!wd->accessibleName().isEmpty(), name);
        }
        for (const char* name : {"midiInputStatus", "midiInputActivity"}) {  // MG-529 label policy: text is the name
            auto* l = dlg->findChild<QLabel*>(name);
            QVERIFY2(l && !l->text().isEmpty() && !l->accessibleDescription().isEmpty(), name);
        }
        const auto defects = namingDefects(dlg);
        for (const auto& df : defects) qWarning("%s %s", qPrintable(df.rule), qPrintable(df.path));
        QVERIFY(defects.isEmpty());
        QCOMPARE(dlg->findChild<QLabel*>("midiInputStatus")->focusPolicy(), Qt::NoFocus);
        dlg->close();
    }

    void repeatedCloseIsHarmless() {  // edge case: closing twice (MOCK)
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        auto* svc = w.midiInput();
        QVERIFY(svc->choose("Keys A").ok());
        svc->turnOff();
        svc->turnOff();
        mock->close();
        QCOMPARE(svc->state(), MidiInputService::State::Off);
        QVERIFY(!mock->isOpen());
        mock->inject(noteOn(60, 100), 1);
        QCoreApplication::processEvents();
        QCOMPARE(svc->messageCount(), qint64(0));
        auto port = qt::makeWinMmInputPort();  // the native port closes harmlessly when it was never opened
        port->close();
        port->close();
        QVERIFY(!port->isOpen());
    }

    void winmmEnumerationSmoke() {  // API-ENUMERATION: real WinMM list only; nothing is opened, no count is asserted
#ifndef _WIN32
        QSKIP("WinMM is the Windows MIDI API; off Windows the native port is the 'none' stand-in (fix round F1)");
#endif
        auto port = qt::makeWinMmInputPort();
        QCOMPARE(port->apiName(), QString("WinMM"));
        const QStringList names = port->deviceNames();
        for (const auto& n : names) QVERIFY(!n.isEmpty());
        QVERIFY(!port->isOpen());
        qInfo("API-ENUMERATION: WinMM reports %lld MIDI input device(s); none opened (not device evidence)", static_cast<long long>(names.size()));
    }
};

MG_QTEST_MAIN(test_midi_input, TestMidiInput)
#include "test_midi_input.moc"
