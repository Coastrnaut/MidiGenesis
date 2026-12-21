// MG-2554 Check MIDI loopback. MOCK evidence only: a MockMidiOutputPort whose sends the test forwards (or not) to a
// MockMidiInputPort, on a MOCK clock. No real device is enumerated or opened; nothing here claims real-device latency.
#include "mg_test_main.h"
#include <QLabel>
#include <QPushButton>
#include <QtTest>
#include <memory>
#include <set>

#include "midi_devices_dialog.h"
#include "midigenesis/midi/loopback_check.h"
#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/qt/midi_loopback_check.h"

using namespace mg;
using namespace mg::qt;
namespace lb = mg::midi::loopback;

namespace {
// One output and one input on mock ports. `wired` forwards every successful send to the input (a loopback); the
// test may drop, hold or delay single test notes through `onProbe`.
struct Rig {
    std::int64_t now = 0;
    MockMidiInputPort* in = nullptr;
    MockMidiOutputPort* out = nullptr;
    std::shared_ptr<MockMidiOutputPort::Log> log;
    std::unique_ptr<MidiInputService> input;
    std::unique_ptr<MidiOutputService> output;
    bool wired = true;
    std::function<bool(int index, std::uint32_t packed)> onProbe;  // false = the test handles the note itself
    Rig() {
        auto i = std::make_unique<MockMidiInputPort>();
        i->setDevices({"Loop In", "Other In"});
        in = i.get();
        auto o = std::make_unique<MockMidiOutputPort>();
        o->setDevices({"Loop Out"});
        o->setClock([this] { return now; });
        out = o.get();
        log = o->log();
        o->setOnSend([this](std::uint32_t packed) {
            if (!wired) return;
            const int idx = lb::probeIndexOf(packed, lb::kMaxNotes);
            if (idx >= 0 && onProbe && !onProbe(idx, packed)) return;
            in->inject(packed, now);
        });
        input = std::make_unique<MidiInputService>(std::move(i));
        output = std::make_unique<MidiOutputService>(std::move(o));
    }
    bool connectBoth() { return input->choose("Loop In").ok() && output->choose("Loop Out").ok(); }
};
std::unique_ptr<MidiLoopbackCheck> makeCheck(Rig& r) {
    auto c = std::make_unique<MidiLoopbackCheck>(r.input.get(), r.output.get());
    c->setClock([&r] { return r.now; });
    c->setTiming(1, 60);
    return c;
}
lb::Report runCheck(MidiLoopbackCheck& c, int count) {
    bool done = false;
    lb::Report got;
    auto conn = QObject::connect(&c, &MidiLoopbackCheck::finished, [&](const lb::Report& r) { got = r; done = true; });
    if (!c.start(count).ok()) qFatal("start refused");
    for (int waited = 0; !done && waited < 10000; waited += 5) QTest::qWait(5);
    QObject::disconnect(conn);
    if (!done) qFatal("the loopback check did not finish");
    return got;
}
int noteOnsSent(const MockMidiOutputPort::Log& log) {
    int n = 0;
    for (const auto& s : log.sent)
        if (lb::probeIndexOf(s.packed, lb::kMaxNotes) >= 0) ++n;
    return n;
}
Composition piece() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    for (int i = 0; i < 8; ++i) t.notes.push_back({c.allocateId(), Tick(i) * 480, 400, 60 + i, 90});
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestMidiLoopbackCheck : public QObject {
    Q_OBJECT
private slots:
    void reportCore();
    void loopbackAllReceived();
    void unwiredInputAllLost();
    void partialLoopbackCounts();
    void lossStopsCheck();
    void refusesUnsafeStarts();
    void dialogButton();
};

// The Qt-free matching and report text (FR-003, FR-004, FR-008).
void TestMidiLoopbackCheck::reportCore() {
    std::vector<lb::Probe> probes;
    for (int i = 0; i < 4; ++i) probes.push_back({i, lb::probeNoteOn(i), i * 10});
    for (int i = 0; i < 300; ++i) QCOMPARE(lb::probeIndexOf(lb::probeNoteOn(i), 300), i);
    QCOMPARE(lb::probeIndexOf(lb::probeNoteOff(3), 300), -1);
    std::vector<lb::Arrival> a = {{lb::probeNoteOn(0), 2},  {lb::probeNoteOff(0), 3},  {lb::probeNoteOn(2), 25},
                                  {lb::probeNoteOn(1), 15}, {lb::probeNoteOn(1), 16},  {0x903C90u, 17}};
    auto r = lb::matchLoopback(probes, a, "Out", "In");
    QCOMPARE(r.sent, 4);
    QCOMPARE(r.received, 3);
    QCOMPARE(r.lost, 1);
    QCOMPARE(r.reordered, 1);  // 1 came after 2
    QCOMPARE(r.late, 0);
    QCOMPARE(r.duplicates, 1);
    QCOMPARE(r.other, 1);
    QCOMPARE(*r.p95DelayMs, 5);
    QCOMPARE(r.verdict, lb::Verdict::Failed);
    a = {{lb::probeNoteOn(0), 0}, {lb::probeNoteOn(1), 31}, {lb::probeNoteOn(2), 20}, {lb::probeNoteOn(3), 30}};
    r = lb::matchLoopback(probes, a, "Out", "In");
    QCOMPARE(r.late, 1);
    QCOMPARE(*r.p95DelayMs, 21);
    QCOMPARE(r.verdict, lb::Verdict::Slow);
    QCOMPARE(QString::fromStdString(lb::reportText(r)),
             QString("MIDI loopback check: output \"Out\" -> input \"In\"\n"
                     "sent 4, received 4, lost 0, reordered 0, late (over 20 ms) 1, 95th-percentile delay 21 ms\n"
                     "loopback SLOW\n"));
    r = lb::matchLoopback(probes, {}, "Out", "In");
    QVERIFY(!r.p95DelayMs);
    QVERIFY(QString::fromStdString(lb::reportText(r)).contains("95th-percentile delay none"));
}

// AC #1: a working loopback reports every note back, in order, and names both devices.
void TestMidiLoopbackCheck::loopbackAllReceived() {
    Rig r;
    QVERIFY(r.connectBoth());
    r.onProbe = [&r](int, std::uint32_t packed) { r.in->inject(packed, r.now); r.now += 2; return false; };  // 2 ms each way
    auto c = makeCheck(r);
    const auto rep = runCheck(*c, lb::kDefaultNotes);
    QCOMPARE(rep.sent, 64);
    QCOMPARE(rep.received, 64);
    QCOMPARE(rep.lost, 0);
    QCOMPARE(rep.reordered, 0);
    QCOMPARE(rep.late, 0);
    QVERIFY(rep.p95DelayMs && *rep.p95DelayMs <= 20);
    QCOMPARE(rep.verdict, lb::Verdict::Ok);
    const QString text = QString::fromStdString(lb::reportText(rep));
    QVERIFY(text.contains("output \"Loop Out\" -> input \"Loop In\""));
    QVERIFY(text.contains("sent 64, received 64, lost 0, reordered 0, late (over 20 ms) 0"));
    QVERIFY(text.endsWith("loopback OK\n"));
    QCOMPARE(noteOnsSent(*r.log), 64);
    QCOMPARE(r.output->soundingNotes(), std::size_t(0));  // every test note ended; the safe reset ran
    QVERIFY(r.log->resets >= 1);
}

// AC #2: nothing comes back: all lost, the input is named, never "OK".
void TestMidiLoopbackCheck::unwiredInputAllLost() {
    Rig r;
    r.wired = false;
    QVERIFY(r.connectBoth());
    auto c = makeCheck(r);
    const auto rep = runCheck(*c, lb::kDefaultNotes);
    QCOMPARE(rep.received, 0);
    QCOMPARE(rep.lost, 64);
    QCOMPARE(rep.verdict, lb::Verdict::Failed);
    const QString text = QString::fromStdString(lb::reportText(rep));
    QVERIFY(text.contains("input \"Loop In\" received none of the test notes"));
    QVERIFY(text.endsWith("loopback FAILED\n"));
    QVERIFY(!text.contains("OK"));
}

// Drops, a swapped pair and a late note are each counted exactly.
void TestMidiLoopbackCheck::partialLoopbackCounts() {
    Rig r;
    QVERIFY(r.connectBoth());
    std::uint32_t held = 0;
    r.onProbe = [&](int i, std::uint32_t packed) {
        if (i == 3 || i == 4) return false;  // dropped
        if (i == 5) { held = packed; return false; }
        if (i == 6) { r.in->inject(packed, r.now); r.in->inject(held, r.now); return false; }
        if (i == 10) {  // handled 30 ms after it was sent
            QCoreApplication::sendPostedEvents();  // on a busy machine note 9 may still wait here; it must not become late too
            r.in->inject(packed, r.now);
            r.now += 30;
            return false;
        }
        return true;
    };
    auto c = makeCheck(r);
    const auto rep = runCheck(*c, 16);
    QCOMPARE(rep.sent, 16);
    QCOMPARE(rep.received, 14);
    QCOMPARE(rep.lost, 2);
    QCOMPARE(rep.reordered, 1);
    QCOMPARE(rep.late, 1);
    QCOMPARE(rep.verdict, lb::Verdict::Failed);
}

// A device loss stops the check at once; unsent notes count as lost and the verdict is FAILED.
void TestMidiLoopbackCheck::lossStopsCheck() {
    Rig r;
    QVERIFY(r.connectBoth());
    r.onProbe = [&](int i, std::uint32_t) {
        if (i == 4) r.out->unplug();  // the next send fails
        return true;
    };
    auto c = makeCheck(r);
    const auto rep = runCheck(*c, 32);
    QVERIFY(rep.stopped);
    QCOMPARE(rep.sent, 32);
    QVERIFY(rep.lost >= 32 - 5);
    QCOMPARE(rep.verdict, lb::Verdict::Failed);
    QVERIFY(QString::fromStdString(lb::reportText(rep)).contains("stopped: "));
}

// AC #3: refusals send nothing; the check never touches the song or a running playback.
void TestMidiLoopbackCheck::refusesUnsafeStarts() {
    Rig r;
    auto c = makeCheck(r);
    QCOMPARE(QString::fromStdString(c->start().error().code), QString("midi.no_output"));
    QVERIFY(r.output->choose("Loop Out").ok());
    QCOMPARE(QString::fromStdString(c->start().error().code), QString("midi.no_input"));
    QVERIFY(r.input->choose("Loop In").ok());
    QCOMPARE(QString::fromStdString(c->start(0).error().code), QString("midi.bad_count"));
    QCOMPARE(QString::fromStdString(c->start(257).error().code), QString("midi.bad_count"));
    bool recording = true;
    c->setRecordingActive([&] { return recording; });
    QCOMPARE(QString::fromStdString(c->start().error().code), QString("midi.recording"));
    recording = false;
    const Composition song = piece();
    const Composition before = song;
    QVERIFY(r.output->play(song).ok());
    const auto sentWhilePlaying = r.log->sent.size();
    QCOMPARE(QString::fromStdString(c->start().error().code), QString("midi.output_busy"));
    QVERIFY(r.output->playing());  // the playback continues untouched
    QCOMPARE(r.log->sent.size(), sentWhilePlaying);
    QCOMPARE(noteOnsSent(*r.log), 0);  // no refusal sent a test note
    QCOMPARE(QString::fromStdString(r.output->sendNow(lb::probeNoteOn(0)).error().code), QString("midi.output_busy"));
    r.output->stop();
    QVERIFY(c->start(4).ok());
    QCOMPARE(QString::fromStdString(c->start().error().code), QString("midi.check_running"));
    QTRY_VERIFY_WITH_TIMEOUT(!c->running(), 10000);
    QCOMPARE(song.tracks.size(), before.tracks.size());
    QCOMPARE(song.tracks[0].notes.size(), before.tracks[0].notes.size());
    for (std::size_t i = 0; i < song.tracks[0].notes.size(); ++i) QCOMPARE(song.tracks[0].notes[i].pitch, before.tracks[0].notes[i].pitch);
    QCOMPARE(r.input->deviceName(), QString("Loop In"));  // no device changed
    QCOMPARE(r.output->deviceName(), QString("Loop Out"));
}

// FR-007: the dialog's button is enabled only with both devices and shows the report.
void TestMidiLoopbackCheck::dialogButton() {
    Rig r;
    gui::MidiDevicesDialog d(r.input.get(), {});
    d.attachOutput(r.output.get(), {});
    auto* button = d.findChild<QPushButton*>("midiCheckLoopback");
    auto* report = d.findChild<QLabel*>("midiLoopbackReport");
    QVERIFY(button && report);
    QVERIFY(!button->isEnabled());
    QVERIFY(r.connectBoth());
    QVERIFY(button->isEnabled());
    d.loopbackCheck()->setClock([&r] { return r.now; });
    d.loopbackCheck()->setTiming(1, 60);
    button->click();
    QVERIFY(!button->isEnabled());
    QTRY_VERIFY_WITH_TIMEOUT(report->text().endsWith("loopback OK"), 10000);
    QVERIFY(report->text().contains("received 64"));
    QVERIFY(button->isEnabled());
}

MG_QTEST_MAIN(test_midi_loopback_check, TestMidiLoopbackCheck)
#include "test_midi_loopback_check.moc"
