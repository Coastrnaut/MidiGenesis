// MG-500 A/B playback through the single transport (offscreen). Evidence classes:
//   [LOGICAL] the TransportService runs without an output device (useDevice = false): positions, owners, events;
//   [ACTUAL]  rendered PCM fingerprints from the product renderer on this host;
//   [MOCK]    the MG-523 MockMidiOutputPort with a MOCK clock for the external MIDI path;
//   [OWNER-PENDING] listening on speakers or a hardware synthesizer is never claimed here.
// Switching keeps the musical position and the play state, happens at a transport boundary (stop -> load -> seek ->
// play), reuses rendered audio of exactly the same material, never leaves the old side sounding (external: safe reset
// before the other side's first note), refuses stale material after invalidate, and the panel drives it by keyboard.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QPushButton>
#include <QSignalSpy>
#include <QtTest>
#include <algorithm>
#include <memory>

#include "ab_audition_controller.h"
#include "ab_audition_panel.h"
#include "accessible_naming.h"
#include "midigenesis/midi/output_schedule.h"
#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/qt/transport.h"

using namespace mg;
using namespace mg::gui;
using exporter::AbSide;
using transport::TransportEvent;
using transport::TransportOwner;

namespace {

Composition song() {
    Composition c;
    c.title = "AB";
    Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.channel = 1;
    bass.program = 33;
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.program = 80;
    for (int i = 0; i < 16; ++i) {
        bass.notes.push_back({c.allocateId(), Tick(i) * 480, 400, 40 + i % 5, 90});
        lead.notes.push_back({c.allocateId(), Tick(i) * 480, 400, 72 + i % 3, 90});
    }
    c.tracks = {bass, lead};
    return c;
}

Composition candidateOf(const Composition& a) {
    Composition b = a;
    for (auto& n : b.tracks[1].notes) n.pitch += 5;  // the musical change
    b.tracks[0].program = 34;                         // replaced by A's for the audition
    return b;
}

std::string pcmHash(const QByteArray& pcm) { return QCryptographicHash::hash(pcm, QCryptographicHash::Sha256).toHex().toStdString(); }

std::size_t lastIndex(const std::vector<TransportEvent>& ev, TransportEvent::Kind k, std::size_t from = 0) {
    std::size_t idx = SIZE_MAX;
    for (std::size_t i = from; i < ev.size(); ++i)
        if (ev[i].kind == k) idx = i;
    return idx;
}

}  // namespace

class TestAbAudition : public QObject {
    Q_OBJECT
private slots:
    void switchKeepsPositionAtTransportBoundary() {
        qt::TransportService t(false);
        AbAuditionController ab(&t);
        const Composition a = song(), b = candidateOf(a);
        // Another owner first: the audition preempts it once (one sound source).
        QVERIFY(t.claimAndLoad(TransportOwner::Song, "song", "song@1", a).ok());
        QVERIFY(t.play().ok());
        QSignalSpy preempted(&t, &qt::TransportService::preempted);
        QCOMPARE(ab.play().error().code, std::string("ab.not_loaded"));
        QCOMPARE(ab.setOutput(AbAuditionController::Output::ExternalMidi).error().code, std::string("midi.no_output"));
        QVERIFY(ab.load(a, b, {}, "tokA", "candB").ok());
        QVERIFY(t.isOwner(TransportOwner::CandidateAudition) && !t.isPlaying());
        QCOMPARE(ab.pair()->b.tracks[0].program, 33);  // A's instrument
        QCOMPARE(preempted.count(), 1);                // the song owner, once
        QCOMPARE(preempted.at(0).at(0).toInt(), int(TransportOwner::Song));
        {
            const std::size_t evBefore = t.events().size();
            const int loadsBefore = t.loadCount();
            QVERIFY(ab.switchTo(AbSide::A).ok());  // already active: nothing happens
            QCOMPARE(t.events().size(), evBefore);
            QCOMPARE(t.loadCount(), loadsBefore);
        }
        QVERIFY(ab.play().ok());
        t.seek(2.0);  // bar 2 beat 1 at 120 BPM
        const std::string hashA = pcmHash(t.player()->source()->pcm());
        const int renders0 = t.renderCount();
        const std::size_t ev0 = t.events().size();
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QCOMPARE(ab.active(), AbSide::B);
        QVERIFY(ab.playing());
        QVERIFY(std::abs(ab.position() - 2.0) < 1e-6);
        QCOMPARE(QString::fromStdString(t.snapshot().label), QString("B"));
        const std::string hashB = pcmHash(t.player()->source()->pcm());
        QVERIFY(hashA != hashB);
        // Transport boundary: the old side stopped before the other side played.
        const auto& ev = t.events();
        const std::size_t stopped = lastIndex(ev, TransportEvent::Kind::Stopped, ev0);
        const std::size_t played = lastIndex(ev, TransportEvent::Kind::Played, ev0);
        QVERIFY(stopped != SIZE_MAX && played != SIZE_MAX && stopped < played);
        QCOMPARE(lastIndex(ev, TransportEvent::Kind::Preempted, ev0), SIZE_MAX);  // same owner: no preemption
        QCOMPARE(t.renderCount(), renders0 + 1);
        // Back to A: same material, from the cache (no render), same fingerprint; paused switches stay paused.
        ab.pause();
        t.seek(3.0);
        QVERIFY(ab.switchTo(AbSide::A).ok());
        QVERIFY(!ab.playing());
        QVERIFY(std::abs(ab.position() - 3.0) < 1e-6);
        QCOMPARE(t.renderCount(), renders0 + 1);
        QCOMPARE(pcmHash(t.player()->source()->pcm()), hashA);
        QVERIFY(ab.lastSwitch().contains("Switched to A at bar 2 beat 3 (paused)"));
        qInfo().noquote() << QString("[ACTUAL] A=%1 B=%2; [LOGICAL] %3")
                                 .arg(QString::fromStdString(hashA).left(16), QString::fromStdString(hashB).left(16), ab.describe());
        // The song or candidate changed: stale, play refused, nothing of the old material resumes.
        ab.invalidate();
        QVERIFY(ab.stale() && t.snapshot().stale && !t.isPlaying());
        auto refused = ab.play();
        QVERIFY(!refused.ok());
        QCOMPARE(refused.error().code, std::string("ab.stale"));
        QCOMPARE(ab.switchTo(AbSide::B).error().code, std::string("ab.stale"));
        QVERIFY(ab.load(a, b, {}, "tokA2", "candB").ok());
        QVERIFY(!ab.stale() && ab.play().ok());
        ab.stop();
        QVERIFY(!t.isPlaying());
    }

    void externalMidiSwitchSendsSafeResetFirst() {
        std::int64_t now = 0;
        auto port = std::make_unique<qt::MockMidiOutputPort>();
        port->setDevices({"Synth A"});
        port->setClock([&now] { return now; });
        auto log = port->log();
        qt::MidiOutputService midi(std::move(port));
        midi.setClock([&now] { return now; });
        QVERIFY(midi.choose("Synth A").ok());
        qt::TransportService t(false);
        AbAuditionController ab(&t, &midi);
        ab.setClock([&now] { return now; });
        const Composition a = song(), b = candidateOf(a);
        QVERIFY(ab.load(a, b, {}, "tokA", "candB").ok());
        QVERIFY(ab.setOutput(AbAuditionController::Output::ExternalMidi).ok());
        QVERIFY(ab.play().ok());
        QVERIFY(!t.isPlaying());  // one sound source
        now = 1000;
        midi.pump();
        const std::size_t beforeSwitch = log->sent.size();
        QVERIFY(beforeSwitch > 0);
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QVERIFY(std::abs(ab.position() - 1.0) < 1e-6);
        now = 2000;
        midi.pump();
        // After the switch: the safe reset comes first, then only B's notes (lead pitches shifted by 5).
        const auto reset = midi::output::safeResetMessages({});
        std::size_t resetEnd = SIZE_MAX;
        for (std::size_t i = beforeSwitch; i + reset.size() <= log->sent.size(); ++i) {
            bool match = true;
            for (std::size_t k = 0; k < reset.size() && match; ++k) match = log->sent[i + k].packed == reset[k];
            if (match) {
                resetEnd = i + reset.size();
                break;
            }
        }
        QVERIFY(resetEnd != SIZE_MAX);
        int bNotes = 0;
        for (std::size_t i = resetEnd; i < log->sent.size(); ++i) {
            const auto m = log->sent[i].packed;
            const int st = int(m & 0xF0u), ch = int(m & 0x0Fu), pitch = int((m >> 8) & 0x7Fu), vel = int((m >> 16) & 0x7Fu);
            if (st == 0x90 && vel > 0 && ch == 0) {
                QVERIFY2(pitch >= 77, "an A note sounded after the switch");
                ++bNotes;
            }
        }
        QVERIFY(bNotes > 0);
        ab.stop();
        QCOMPARE(midi.soundingNotes(), std::size_t(0));
        qInfo().noquote() << QString("[MOCK] external A/B: %1 messages, %2 B note-ons after the safe reset").arg(log->sent.size()).arg(bNotes);
    }

    void panelByKeyboard() {
        qt::TransportService t(false);
        AbAuditionController ab(&t);
        AbAuditionPanel panel(&ab);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(!panel.findChild<QPushButton*>("abAuditionToggle")->isEnabled());
        const Composition a = song(), b = candidateOf(a);
        QVERIFY(ab.load(a, b, {}, "tokA", "candB").ok());
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QVERIFY(panel.alignedText().contains("Bass: program 34 -> 33 (A's)"));
        QVERIFY(panel.stateText().contains("A paused"));
        auto* toggle = panel.findChild<QPushButton*>("abAuditionToggle");
        toggle->setFocus();
        QTest::keyClick(&panel, Qt::Key_T, Qt::ControlModifier);
        QCOMPARE(ab.active(), AbSide::B);
        QVERIFY(panel.stateText().contains("B paused"));
        QVERIFY(panel.findChild<QPushButton*>("abAuditionHearB")->isChecked());
        QTest::keyClick(toggle, Qt::Key_Space);
        QCOMPARE(ab.active(), AbSide::A);
    }
};

MG_QTEST_MAIN(test_ab_audition, TestAbAudition)
#include "test_ab_audition.moc"
