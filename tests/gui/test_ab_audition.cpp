// MG-500 A/B playback through the single transport (offscreen). Evidence classes:
//   [LOGICAL] the TransportService runs without an output device (useDevice = false): positions, owners, events;
//   [ACTUAL]  rendered PCM fingerprints from the product renderer on this host;
//   [MOCK]    the MG-523 MockMidiOutputPort with a MOCK clock for the external MIDI path;
//   [OWNER-PENDING] listening on speakers or a hardware synthesizer is never claimed here.
// Switching keeps the musical position and the play state, happens at a transport boundary (stop -> load -> seek ->
// play), reuses rendered audio of exactly the same material, never leaves the old side sounding (external: safe reset
// before the other side's first note), refuses stale material after invalidate, and the panel drives it by keyboard.
// MG-1073 (R8F20-AC03, UI part; the core part is MG-1072's core.audition_align): a start bar puts both sides (different
// tempo maps) at that bar's first beat; a switch releases the outgoing side's sounding notes before the other side
// starts (MOCK port log); Stop releases every note, sends all-notes-off on every channel of the pair and returns to the
// start bar; Cancel unloads the pair (play refused with ab.not_loaded, "cleared"); a start bar beyond the end is
// refused and the previous bar kept; the panel's Start at bar, Stop and Cancel preview controls (Escape) and the
// compare dock's side A choice. [LOGICAL]/[MOCK] only; no listening is claimed.
// MG-1381: "Keep when switching" with the same elapsed time lands at the same second, stays chosen over switches, stop,
// cancel and a new pair, and names the limit that moved a landing; the bar and beat rule stays the first choice.
// MG-1382: play, switch, stop and accept from the keyboard while the focus is in the panel; No and every refusal leave
// the number of versions as it was, Yes adds exactly one.
// MG-1384: the fair pair controls make and load two candidates, and the panel names seed and track for both sides.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QShortcut>
#include <QSignalSpy>
#include <QtTest>
#include <algorithm>
#include <memory>

#include <QCheckBox>
#include <QComboBox>
#include <QSpinBox>
#include <QTabWidget>

#include "ab_audition_controller.h"
#include "ab_audition_panel.h"
#include "accessible_naming.h"
#include "compare_dock.h"
#include "fair_pair_panel.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/document_bridge.h"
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

// MG-1073: 8 bars of quarter notes (bass channel 1, lead channel 0) at 120 BPM.
Composition longSong() {
    Composition c;
    c.title = "Aligned";
    Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.channel = 1;
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    for (int i = 0; i < 32; ++i) {
        bass.notes.push_back({c.allocateId(), Tick(i) * 480, 400, 40 + i % 5, 90});
        lead.notes.push_back({c.allocateId(), Tick(i) * 480, 400, 72 + i % 3, 90});
    }
    c.tracks = {bass, lead};
    return c;
}

// The same with chords, and the lead's last note in bar 2 held into bar 3, so "joins the bars around it" has something to do
// in bars 3-6 (MG-1384).
Composition joinableSong() {
    Composition c = longSong();
    c.tracks[0].role = TrackRole::Bass;
    c.tracks[1].role = TrackRole::Lead;
    c.tracks[1].notes[7].duration = 960;
    for (int b = 0; b < 8; ++b) {
        ChordEvent ch;
        ch.start = b * 1920;
        ch.duration = 1920;
        ch.symbol = b % 2 ? "F" : "C";
        ch.root = b % 2 ? 5 : 0;
        ch.pitchClasses = b % 2 ? std::vector<int>{5, 9, 0} : std::vector<int>{0, 4, 7};
        c.chords.push_back(ch);
    }
    return c;
}

// The candidate: other notes and another tempo map (90 BPM from the start).
Composition slowerCandidate(const Composition& a) {
    Composition b = a;
    b.timeMap.setTempo(0, 90.0);
    for (auto& n : b.tracks[1].notes) n.pitch += 5;
    return b;
}

// Within the first beat of the bar (0.1 ms of slack: the player's position is sample-quantized, far below a tick).
bool atBarStart(const Composition& c, double seconds, int bar1) {
    const auto pos = c.timeMap.positionAtSeconds(seconds + 1e-4);
    return pos.bar + 1 == bar1 && pos.beat == 0;
}

int statusOf(std::uint32_t m) { return int(m & 0xF0u); }
int channelOf(std::uint32_t m) { return int(m & 0x0Fu); }
int data1(std::uint32_t m) { return int((m >> 8) & 0x7Fu); }
int data2(std::uint32_t m) { return int((m >> 16) & 0x7Fu); }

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

    // MG-1073 in-app: start bar, aligned switch, stop to the start bar, refusal, cancel.
    void alignedStartSwitchStopCancel() {
        qt::TransportService t(false);
        AbAuditionController ab(&t);
        const Composition a = longSong(), b = slowerCandidate(a);
        QCOMPARE(ab.stateWord(), QString("not loaded"));
        QCOMPARE(ab.setStartBar(5).error().code, std::string("ab.not_loaded"));
        QVERIFY(ab.load(a, b, {}, "tokA", "candB").ok());
        QCOMPARE(ab.stateWord(), QString("stopped"));
        QCOMPARE(ab.startBar(), 1);
        QVERIFY(ab.setStartBar(5).ok());
        QCOMPARE(ab.startBar(), 5);
        QVERIFY(ab.play().ok());
        QCOMPARE(ab.stateWord(), QString("playing"));
        QVERIFY2(atBarStart(ab.pair()->a, ab.position(), 5), qPrintable(QString::number(ab.position())));
        // Switch: B continues at the same bar and beat through its own (slower) tempo map; the plan's releases are
        // the outgoing side's sounding notes (bass and lead at bar 5 beat 1).
        const std::vector<const Composition*> sides{&ab.pair()->a, &ab.pair()->b};
        const auto plan = exporter::planAlignedAudition(sides, 5).take();
        const auto sw = exporter::planAlignedSwitch(plan, sides, 0, 1, ab.position(), true).take();
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QCOMPARE(ab.lastReleaseCount(), int(sw.release.size()));
        QCOMPARE(ab.lastReleaseCount(), 2);
        QVERIFY2(atBarStart(ab.pair()->b, ab.position(), 5), qPrintable(QString::number(ab.position())));
        QVERIFY(std::abs(ab.position() - plan.originSeconds[1]) < 1e-3);  // sample-quantized player position
        QVERIFY(std::abs(plan.originSeconds[1] - plan.originSeconds[0]) > 1.0);  // different tempo maps
        // Switching to the side already playing releases nothing and restarts nothing.
        const std::size_t ev = t.events().size();
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QCOMPARE(t.events().size(), ev);
        // Stop: every note released, all-notes-off on every channel of the pair, back to the start bar.
        const auto st = exporter::planAlignedStop(plan, sides, 1, ab.position()).take();
        ab.stop();
        QCOMPARE(ab.stateWord(), QString("stopped"));
        QVERIFY(!t.isPlaying());
        QCOMPARE(ab.lastReleaseCount(), int(st.release.size()));
        QCOMPARE(ab.lastAllNotesOff(), std::vector<int>({0, 1}));
        QVERIFY(atBarStart(ab.pair()->b, ab.position(), 5));
        // A start bar beyond the end is refused; the previous bar is kept.
        QCOMPARE(ab.setStartBar(99).error().code, std::string("ab.align.bar"));
        QCOMPARE(ab.startBar(), 5);
        QVERIFY(ab.play().ok());
        QVERIFY(atBarStart(ab.pair()->b, ab.position(), 5));
        // Cancel: stopped, unloaded, the transport released; play and switch refused until a new load.
        ab.cancel();
        QVERIFY(!ab.loaded());
        QCOMPARE(ab.stateWord(), QString("cleared"));
        QVERIFY(!t.isOwner(TransportOwner::CandidateAudition));
        const auto refused = ab.play();
        QCOMPARE(refused.error().code, std::string("ab.not_loaded"));
        QVERIFY(QString::fromStdString(refused.error().message).contains("nothing loaded"));
        QCOMPARE(ab.switchTo(AbSide::A).error().code, std::string("ab.not_loaded"));
        QVERIFY(ab.describe().contains("cleared"));
        // Stale while playing: stop and cancel still release and clear.
        QVERIFY(ab.load(a, b, {}, "tokA", "candB").ok());
        QVERIFY(ab.play().ok());
        ab.invalidate();
        ab.stop();
        QCOMPARE(ab.stateWord(), QString("stopped"));
        ab.cancel();
        QCOMPARE(ab.stateWord(), QString("cleared"));
        qInfo().noquote() << QString("R8F20-AC03 [LOGICAL] in-app: start bar 5 at %1 s (A) and %2 s (B), switch released %3, stop released %4")
                                 .arg(plan.originSeconds[0])
                                 .arg(plan.originSeconds[1])
                                 .arg(sw.release.size())
                                 .arg(st.release.size());
    }

    // MG-1073 external MIDI output (MOCK port log): note-offs before the other side, all-notes-off on stop, unplug.
    void alignedExternalReleasesAndAllNotesOff() {
        std::int64_t now = 0;
        auto port = std::make_unique<qt::MockMidiOutputPort>();
        port->setDevices({"Synth A"});
        port->setClock([&now] { return now; });
        auto* raw = port.get();
        auto log = port->log();
        qt::MidiOutputService midi(std::move(port));
        midi.setClock([&now] { return now; });
        QVERIFY(midi.choose("Synth A").ok());
        qt::TransportService t(false);
        AbAuditionController ab(&t, &midi);
        ab.setClock([&now] { return now; });
        const Composition a = longSong(), b = slowerCandidate(a);
        QVERIFY(ab.load(a, b, {}, "tokA", "candB").ok());
        QVERIFY(ab.setOutput(AbAuditionController::Output::ExternalMidi).ok());
        QVERIFY(ab.setStartBar(5).ok());
        QVERIFY(ab.play().ok());
        QVERIFY(atBarStart(ab.pair()->a, ab.position(), 5));
        now = 100;
        midi.pump();
        QCOMPARE(midi.soundingNotes(), std::size_t(2));  // bass and lead of bar 5 beat 1
        const std::size_t beforeSwitch = log->sent.size();
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QCOMPARE(ab.lastReleaseCount(), 2);
        QVERIFY(atBarStart(ab.pair()->b, ab.position(), 5));
        now = 900;  // B continues mid-note at the same position; its next notes start one quarter later
        midi.pump();
        // Note-offs for both sounding notes (bass 41 on channel 1, lead 73 on channel 0 at index 16) come before the
        // first note-on of the other side.
        std::size_t firstOn = SIZE_MAX;
        bool offBass = false, offLead = false;
        for (std::size_t i = beforeSwitch; i < log->sent.size(); ++i) {
            const auto m = log->sent[i].packed;
            const bool off = statusOf(m) == 0x80 || (statusOf(m) == 0x90 && data2(m) == 0);
            if (statusOf(m) == 0x90 && data2(m) > 0) {
                firstOn = i;
                break;
            }
            if (off && channelOf(m) == 1 && data1(m) == 40 + 16 % 5) offBass = true;
            if (off && channelOf(m) == 0 && data1(m) == 72 + 16 % 3) offLead = true;
        }
        QVERIFY(offBass && offLead);
        QVERIFY(firstOn != SIZE_MAX);
        {
            const auto m = log->sent[firstOn].packed;
            QVERIFY2(channelOf(m) == 1 || data1(m) >= 77, "the first note after the switch is B's");
        }
        // Switching to the active side sends nothing.
        const std::size_t beforeSame = log->sent.size();
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QCOMPARE(log->sent.size(), beforeSame);
        // Stop: all-notes-off (CC 123) on every channel of the pair, nothing left sounding, back to bar 5.
        const std::size_t beforeStop = log->sent.size();
        ab.stop();
        QCOMPARE(ab.stateWord(), QString("stopped"));
        QCOMPARE(midi.soundingNotes(), std::size_t(0));
        QCOMPARE(ab.lastAllNotesOff(), std::vector<int>({0, 1}));
        for (int ch : ab.lastAllNotesOff()) {
            bool found = false;
            for (std::size_t i = beforeStop; i < log->sent.size(); ++i) {
                const auto m = log->sent[i].packed;
                if (statusOf(m) == 0xB0 && channelOf(m) == ch && data1(m) == 123) found = true;
            }
            QVERIFY2(found, qPrintable(QString("all-notes-off on channel %1").arg(ch)));
        }
        QVERIFY(atBarStart(ab.pair()->b, ab.position(), 5));
        // The output is unplugged while playing: the stop still completes and names the output error; cancel clears.
        QVERIFY(ab.play().ok());
        now = 300;
        midi.pump();
        raw->unplug();
        ab.stop();
        QCOMPARE(ab.stateWord(), QString("stopped"));
        QVERIFY2(!ab.lastOutputError().isEmpty(), "the output error is named");
        ab.cancel();
        QCOMPARE(ab.stateWord(), QString("cleared"));
        QVERIFY(!ab.loaded());
        qInfo().noquote() << QString("R8F20-AC03 [MOCK] external: %1 messages; stop sent all-notes-off on channels 0 and 1; unplugged stop: %2")
                                 .arg(log->sent.size())
                                 .arg(ab.lastOutputError());
    }

    // MG-1073 panel: Start at bar, Stop, Cancel preview (Escape), state words.
    void alignedPanelControls() {
        qt::TransportService t(false);
        AbAuditionController ab(&t);
        AbAuditionPanel panel(&ab);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        auto* start = panel.findChild<QSpinBox*>("abAuditionStartBar");
        auto* stop = panel.findChild<QPushButton*>("abAuditionStop");
        auto* cancel = panel.findChild<QPushButton*>("abAuditionCancel");
        QVERIFY(start && stop && cancel);
        QCOMPARE(stop->text(), QString("&Stop"));
        QCOMPARE(cancel->text(), QString("&Quit preview"));
        QCOMPARE(cancel->accessibleName(), QString("Cancel preview"));
        QVERIFY(!stop->isEnabled() && !cancel->isEnabled() && !start->isEnabled());
        const Composition a = longSong(), b = slowerCandidate(a);
        QVERIFY(ab.load(a, b, {}, "tokA", "candB").ok());
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        bool labelled = false;
        for (auto* l : panel.findChildren<QLabel*>())
            if (l->text() == QLatin1String("Start at bar n&umber") && l->buddy() == start) labelled = true;
        QVERIFY2(labelled, "Start at bar has a labelled buddy with Alt+U");
        start->setValue(5);
        QCOMPARE(ab.startBar(), 5);
        QVERIFY2(panel.stateText().contains("From bar 5"), qPrintable(panel.stateText()));
        QVERIFY(panel.stateText().contains("stopped"));
        start->setValue(99);  // refused: the previous bar is kept and the reason is stated
        QCOMPARE(ab.startBar(), 5);
        QCOMPARE(start->value(), 5);
        QVERIFY2(panel.stateText().contains("Start bar not changed"), qPrintable(panel.stateText()));
        QVERIFY(ab.play().ok());
        QVERIFY(panel.stateText().contains("playing"));
        stop->setFocus();
        QTest::keyClick(stop, Qt::Key_Space);
        QVERIFY(panel.stateText().contains("stopped"));
        QVERIFY2(panel.stateText().contains("Released"), qPrintable(panel.stateText()));
        // Escape while the panel has focus cancels the preview.
        QTest::keyClick(stop, Qt::Key_Escape);
        QVERIFY(!ab.loaded());
        QVERIFY2(panel.stateText().contains("cleared"), qPrintable(panel.stateText()));
        QVERIFY(panel.stateText().contains("nothing loaded"));
        QVERIFY(!panel.findChild<QPushButton*>("abAuditionPlay")->isEnabled());
    }

    // MG-1381: the chosen rule stays as set and both directions land at the same second.
    void alignmentModeKeptOnReturn() {
        qt::TransportService t(false);
        AbAuditionController ab(&t);
        AbAuditionPanel panel(&ab);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        auto* choice = panel.findChild<QComboBox*>("abAuditionAlignment");
        QVERIFY(choice);
        QCOMPARE(choice->count(), 2);
        QCOMPARE(choice->currentText(), QString("Same bar and beat"));
        QCOMPARE(choice->accessibleName(), QString("Keep when switching"));
        bool labelled = false;
        for (auto* l : panel.findChildren<QLabel*>())
            if (l->text() == QLatin1String("Keep when switching (&Z)") && l->buddy() == choice) labelled = true;
        QVERIFY2(labelled, "the list has a label with Alt+Z");
        const Composition a = longSong(), b = slowerCandidate(a);
        QVERIFY(ab.load(a, b, {}, "tokA", "candB").ok());
        // First the rule of today: the same bar and beat, which is another second in the slower song.
        QVERIFY(ab.play().ok());
        t.seek(10.0);  // bar 6 beat 1 of A at 120 BPM
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QVERIFY(atBarStart(ab.pair()->b, ab.position(), 6));
        QVERIFY(std::abs(ab.position() - 10.0) > 1.0);
        QVERIFY(ab.switchTo(AbSide::A).ok());
        // Chosen with the keyboard; the playback stays where it is.
        const double before = ab.position();
        const std::size_t events = t.events().size();
        choice->setFocus();
        QTest::keyClick(choice, Qt::Key_Down);
        QCOMPARE(choice->currentText(), QString("Same elapsed time"));
        QCOMPARE(ab.alignment(), exporter::AbAlignment::ElapsedTime);
        QCOMPARE(t.events().size(), events);
        QVERIFY(std::abs(ab.position() - before) < 1e-9);
        // 10.0 seconds of A is 10.0 seconds of B (90 BPM: bar 4 beat 4), and back, four switches in a row.
        t.seek(10.0);
        for (const AbSide side : {AbSide::B, AbSide::A, AbSide::B, AbSide::A}) {
            QVERIFY(ab.switchTo(side).ok());
            QVERIFY(ab.playing());
            QVERIFY2(std::abs(ab.position() - 10.0) <= 0.01, qPrintable(QString::number(ab.position())));
            QCOMPARE(ab.alignment(), exporter::AbAlignment::ElapsedTime);
            QCOMPARE(choice->currentText(), QString("Same elapsed time"));
            QVERIFY2(panel.stateText().contains("at 10.0 s, bar "), qPrintable(panel.stateText()));
        }
        // Stop, a new start bar, cancel and a new pair leave the choice alone.
        ab.stop();
        QVERIFY(ab.setStartBar(3).ok());
        QCOMPARE(ab.alignment(), exporter::AbAlignment::ElapsedTime);
        // Stopped at bar 3 of the slower side (5.3 s): the other side plays from the same second, not from its own bar 3 (4 s).
        if (ab.active() == AbSide::A) QVERIFY(ab.switchTo(AbSide::B).ok());
        ab.stop();
        const double landed = ab.position();
        QVERIFY(landed > 5.0);
        QVERIFY(ab.switchTo(AbSide::A).ok());
        QVERIFY(ab.play().ok());
        QVERIFY2(std::abs(ab.position() - landed) <= 0.05, qPrintable(QString::number(ab.position())));
        ab.stop();
        QVERIFY(ab.setStartBar(1).ok());
        ab.cancel();
        QCOMPARE(choice->currentText(), QString("Same elapsed time"));
        QVERIFY(ab.load(a, b, {}, "tokA2", "candB2").ok());
        QCOMPARE(ab.alignment(), exporter::AbAlignment::ElapsedTime);
        QCOMPARE(choice->currentText(), QString("Same elapsed time"));
    }

    // MG-1381: the three limits of the same elapsed time, each named in the sentence.
    void elapsedTimeLimits() {
        const Composition a = longSong(), b = slowerCandidate(a);
        const double endA = a.timeMap.tickToSeconds(31 * 480 + 400);
        const auto plain = exporter::planElapsedSwitch(b, 10.0, true, AbSide::B);
        // 90 BPM is 666667 us per quarter, so 10.0 s is tick 7199.995: still in beat 3 (positionAtSeconds floors to the tick).
        QCOMPARE(QString::fromStdString(plain.text), QString("Switched to B at 10.0 s, bar 4 beat 3 (playing)"));
        QVERIFY(plain.resume);
        // Away from a beat boundary: 10.2 s is 15.3 quarters (tick 7344), well inside beat 4 of bar 4.
        const auto inBeat = exporter::planElapsedSwitch(b, 10.2, true, AbSide::B);
        QCOMPARE(QString::fromStdString(inBeat.text), QString("Switched to B at 10.2 s, bar 4 beat 4 (playing)"));
        const auto late = exporter::planElapsedSwitch(a, 20.0, false, AbSide::A);  // A is the shorter song
        QVERIFY(std::abs(late.toSeconds - endA) < 1e-9);
        QVERIFY2(QString::fromStdString(late.text).endsWith("; moved to the end of A"), late.text.c_str());
        const auto early = exporter::planElapsedSwitch(b, 1.0, true, AbSide::B, 5.0);
        QCOMPARE(early.toSeconds, 5.0);
        QVERIFY2(QString::fromStdString(early.text).endsWith("; moved to the start bar"), early.text.c_str());
        const auto loop = exporter::planElapsedSwitch(b, 10.0, true, AbSide::B, 0.0, 2.0, 6.0);
        QCOMPARE(loop.toSeconds, 2.0);
        QVERIFY2(QString::fromStdString(loop.text).endsWith("; moved to the start of the loop"), loop.text.c_str());
        const auto inside = exporter::planElapsedSwitch(b, 3.0, true, AbSide::B, 0.0, 2.0, 6.0);
        QCOMPARE(inside.toSeconds, 3.0);
        QVERIFY(!QString::fromStdString(inside.text).contains("moved to"));
    }

    // MG-1381: the choice before anything is loaded, the paused switch and the limits as the player itself applies them.
    void elapsedTimeInThePlayer() {
        qt::TransportService t(false);
        AbAuditionController ab(&t);
        AbAuditionPanel panel(&ab);
        auto* choice = panel.findChild<QComboBox*>("abAuditionAlignment");
        QVERIFY(choice && choice->isEnabled());
        choice->setCurrentIndex(1);  // nothing loaded: the choice can be changed and nothing plays
        QCOMPARE(ab.alignment(), exporter::AbAlignment::ElapsedTime);
        QVERIFY(!ab.playing() && !ab.loaded());
        const Composition a = longSong(), b = slowerCandidate(a);
        QVERIFY(ab.load(a, b, {}, "tokA", "candB").ok());
        QCOMPARE(choice->currentText(), QString("Same elapsed time"));
        // A paused pair stays paused when the choice changes, and a switch keeps it paused at the same second.
        QVERIFY(ab.play().ok());
        ab.pause();
        t.seek(10.0);
        choice->setCurrentIndex(0);
        choice->setCurrentIndex(1);
        QVERIFY(!ab.playing());
        QVERIFY(std::abs(ab.position() - 10.0) <= 0.01);
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QVERIFY(!ab.playing());
        QVERIFY(std::abs(ab.position() - 10.0) <= 0.01);
        QVERIFY2(panel.stateText().contains("at 10.0 s, bar 4 beat 3 (paused)"), qPrintable(panel.stateText()));  // tick 7199, as above
        // Past the end of the shorter side A.
        t.seek(20.0);
        QVERIFY(ab.switchTo(AbSide::A).ok());
        QVERIFY(ab.position() < 16.0);
        QVERIFY2(panel.stateText().contains("moved to the end of A"), qPrintable(panel.stateText()));
        // Bar 5 is 8 s of A but 10.7 s of B: the switch lands at B's start bar and says so.
        QVERIFY(ab.setStartBar(5).ok());
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QVERIFY(atBarStart(ab.pair()->b, ab.position(), 5));
        QVERIFY2(panel.stateText().contains("moved to the start bar"), qPrintable(panel.stateText()));
        // A loop over bars 5 and 6: 9 s of A lies before the same bars of B.
        QVERIFY(ab.switchTo(AbSide::A).ok());
        QVERIFY(ab.setStartBar(1).ok());
        QVERIFY(ab.setLoopRegion(5, 6, 0, 0).ok());
        t.seek(9.0);
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QVERIFY(atBarStart(ab.pair()->b, ab.position(), 5));
        QVERIFY2(panel.stateText().contains("moved to the start of the loop"), qPrintable(panel.stateText()));
        // With one tempo both choices land on the same spot.
        Composition same = a;
        for (auto& n : same.tracks[1].notes) n.pitch += 5;
        double landed[2] = {0.0, 0.0};
        for (int rule = 0; rule < 2; ++rule) {
            choice->setCurrentIndex(rule);
            QVERIFY(ab.load(a, same, {}, "tokA", "candC").ok());
            QVERIFY(ab.play().ok());
            ab.pause();
            t.seek(10.0);
            QVERIFY(ab.switchTo(AbSide::B).ok());
            landed[rule] = ab.position();
        }
        QVERIFY(std::abs(landed[0] - 10.0) <= 0.01);
        QVERIFY(std::abs(landed[0] - landed[1]) <= 0.01);
    }

    // MG-1382: the whole path by keyboard, with both answers and the refusals.
    void keyboardAccept() {
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "accept").take();
        auto person = ws::DocumentBridge::attach(s).take();
        Composition base = longSong();
        base.tracks.pop_back();  // bass only
        QVERIFY(person.edit(base, "seed").ok());
        const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        const auto snap = s.snapshot("main").value();
        orch::NotePatch patch;
        patch.add = {orch::NoteAdd{"Bass", 43, 2 * 1920 + 960, 240, 90}};
        const auto checked = orch::checkNotePatch(snap.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), patch);
        const auto stored = orch::storeIngestedCandidate(s, ws::processIdGenerator(), task,
                                                         orch::CandidateProvenance{"bass_specialist", "offline", "native", false}, snap, checked,
                                                         ws::UtcTime{1700000000000})
                                .take();
        const QString hash = QString::fromStdString(stored.recordHash);
        auto versions = [&s] { return s.history("main", 100).value().size(); };
        auto noteCount = [&s] { return s.snapshot("main").value().envelope.score.tracks[0].notes.size(); };

        qt::TransportService t(false);
        CompareDock dock([&s] { return &s; }, &t, nullptr);
        QStringList questions;
        bool answer = false;
        dock.setConfirmer([&](const QString& question) {
            questions << question;
            return answer;
        });
        int changes = 0;
        QObject::connect(&dock, &CompareDock::workspaceChanged, &dock, [&changes] { ++changes; });
        auto* panel = dock.abPanel();
        dock.tabs()->setCurrentWidget(panel);
        dock.show();
        dock.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&dock));
        auto* accept = panel->findChild<QPushButton*>("abAuditionAccept");
        auto* start = panel->findChild<QSpinBox*>("abAuditionStartBar");
        QVERIFY(accept && start);
        auto press = [&](int key, Qt::KeyboardModifiers mods) { QTest::keyClick(start, static_cast<Qt::Key>(key), mods); };

        // Each of the four actions has its own id, name and key, and the panel names the keys in words.
        QStringList ids;
        for (auto* sc : panel->findChildren<QShortcut*>()) {
            ids << sc->property("mgKeyId").toString();
            QVERIFY(!sc->property("mgKeyLabel").toString().isEmpty());
            QCOMPARE(sc->property("mgKeyScope").toString(), QString("panel:dockCompare"));
        }
        ids.sort();
        QCOMPARE(ids, (QStringList{"compare.abAccept", "compare.abPlay", "compare.abStop", "compare.abToggle"}));
        for (auto* sc : panel->findChildren<QShortcut*>())
            QVERIFY2(panel->keysText().contains(sc->key().toString(QKeySequence::NativeText)), qPrintable(panel->keysText()));

        // Nothing opened: accept says what to do first.
        const std::size_t before = versions(), notesBefore = noteCount();
        QVERIFY(!accept->isEnabled());
        panel->requestAccept();
        QVERIFY2(panel->outcomeText().contains("Open a candidate"), qPrintable(panel->outcomeText()));
        // Opened, but no branch to write to.
        QVERIFY2(dock.openCandidate(hash), qPrintable(dock.statusText()));
        QVERIFY(!accept->isEnabled());
        QVERIFY(accept->accessibleDescription().contains("Not available"));
        dock.setPersonBridge([&person] { return &person; });
        QVERIFY(accept->isEnabled());
        // Unsaved edits that can't be stored: refused before any question.
        dock.setBeforeWrite([] { return QString("Your latest edits could not be saved yet."); });
        panel->requestAccept();
        QCOMPARE(panel->outcomeText(), QString("Your latest edits could not be saved yet. Nothing was changed."));
        QCOMPARE(versions(), before);
        dock.setBeforeWrite({});
        QVERIFY(questions.isEmpty());

        // Play, switch, stop, accept: five key presses with the answer.
        start->setFocus();
        press(Qt::Key_P, Qt::ControlModifier);
        QVERIFY(dock.abController()->playing());
        press(Qt::Key_T, Qt::ControlModifier);
        QCOMPARE(dock.abController()->active(), AbSide::B);
        press(Qt::Key_Period, Qt::ControlModifier);
        QVERIFY(!dock.abController()->playing());
        press(Qt::Key_A, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(questions.size(), 1);
        QVERIFY2(questions.first().contains(hash.left(16)) && questions.first().contains("into main") && questions.first().contains("is kept"),
                 qPrintable(questions.first()));
        QCOMPARE(panel->outcomeText(), QString("Nothing was changed."));
        QCOMPARE(versions(), before);
        QCOMPARE(noteCount(), notesBefore);
        QCOMPARE(changes, 0);
        QVERIFY(start->hasFocus());
        QVERIFY(dock.abController()->loaded());

        // Yes: exactly one new version with the candidate's note; the candidate is kept.
        answer = true;
        press(Qt::Key_A, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(questions.size(), 2);
        QVERIFY2(panel->outcomeText().contains("accepted as version"), qPrintable(panel->outcomeText()));
        QCOMPARE(versions(), before + 1);
        QCOMPARE(noteCount(), notesBefore + 1);
        QCOMPARE(changes, 1);
        QVERIFY(orch::loadCandidate(s, stored.recordHash).ok());

        // Again: nothing of it is new, so no question is asked and nothing is written.
        press(Qt::Key_A, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(questions.size(), 2);
        QVERIFY2(panel->outcomeText().contains("Not accepted") && panel->outcomeText().contains("Nothing was changed"),
                 qPrintable(panel->outcomeText()));
        QCOMPARE(versions(), before + 1);
        // A newly loaded pair clears the last outcome.
        QVERIFY(dock.openCandidate(hash));
        QVERIFY(panel->outcomeText().isEmpty());
        {
            QString naming;
            for (const auto& d : namingDefects(panel)) naming += d.rule + " " + d.path + " " + d.detail + "\n";
            QVERIFY2(naming.isEmpty(), qPrintable(naming));
        }
    }

    // MG-1382: "No" is what Enter and Escape answer.
    void acceptQuestionDefaultsToNo() {
        const std::unique_ptr<QMessageBox> box(CompareDock::acceptQuestion("Accept?", nullptr));
        QVERIFY(box->button(QMessageBox::Yes) && box->button(QMessageBox::No));
        QCOMPARE(box->defaultButton(), qobject_cast<QPushButton*>(box->button(QMessageBox::No)));
        QCOMPARE(box->escapeButton(), box->button(QMessageBox::No));
    }

    // MG-1382: each key works only with the focus in the panel, the same key pauses, stop goes back to the start bar, the
    // four buttons name their keys, and a key the musician changed is the one named.
    void panelKeysAndTheirNames() {
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "keys").take();
        qt::TransportService t(false);
        CompareDock dock([&s] { return &s; }, &t, nullptr);
        auto* panel = dock.abPanel();
        auto* ab = dock.abController();
        dock.tabs()->setCurrentWidget(panel);
        dock.show();
        dock.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&dock));
        const Composition a = longSong();
        QVERIFY(ab->load(a, slowerCandidate(a), {}, "tokA", "candB").ok());
        auto* start = panel->findChild<QSpinBox*>("abAuditionStartBar");
        start->setValue(3);
        start->setFocus();
        QTest::keyClick(start, Qt::Key_P, Qt::ControlModifier);
        QVERIFY(ab->playing());
        QTest::keyClick(start, Qt::Key_P, Qt::ControlModifier);
        QVERIFY(!ab->playing());
        t.seek(10.0);
        QTest::keyClick(start, Qt::Key_Period, Qt::ControlModifier);
        QVERIFY(!ab->playing());
        QVERIFY(atBarStart(ab->activeSong(), ab->position(), 3));
        // The focus on the tabs of the dock, outside the panel: the keys do nothing there.
        dock.tabs()->tabBar()->setFocus();
        QVERIFY(!panel->isAncestorOf(QApplication::focusWidget()));
        const QString outcome = panel->outcomeText();
        QTest::keyClick(dock.tabs()->tabBar(), Qt::Key_P, Qt::ControlModifier);
        QTest::keyClick(dock.tabs()->tabBar(), Qt::Key_T, Qt::ControlModifier);
        QTest::keyClick(dock.tabs()->tabBar(), Qt::Key_A, Qt::ControlModifier | Qt::ShiftModifier);
        QVERIFY(!ab->playing());
        QCOMPARE(ab->active(), AbSide::A);
        QCOMPARE(panel->outcomeText(), outcome);
        // Every action has a button with a spoken name whose description names the key, also after the key was changed.
        for (auto* sc : panel->findChildren<QShortcut*>())
            if (sc->property("mgKeyId").toString() == QLatin1String("compare.abToggle")) sc->setKey(QKeySequence("Ctrl+Alt+Y"));
        dock.hide();
        dock.show();
        const QList<QPair<QString, QString>> buttons{{"compare.abPlay", "abAuditionPlay"},
                                                     {"compare.abToggle", "abAuditionToggle"},
                                                     {"compare.abStop", "abAuditionStop"},
                                                     {"compare.abAccept", "abAuditionAccept"}};
        int seen = 0;
        for (auto* sc : panel->findChildren<QShortcut*>())
            for (const auto& [id, name] : buttons) {
                if (sc->property("mgKeyId").toString() != id) continue;
                ++seen;
                auto* button = panel->findChild<QPushButton*>(name);
                const QString key = sc->key().toString(QKeySequence::NativeText);
                QVERIFY2(button && !key.isEmpty() && button->accessibleDescription().contains(key), qPrintable(name));
                QVERIFY2(panel->keysText().contains(key), qPrintable(panel->keysText()));
            }
        QCOMPARE(seen, 4);
        QVERIFY(!panel->keysText().contains("Ctrl+T,"));
        {
            QString naming;
            for (const auto& d : namingDefects(panel)) naming += d.rule + " " + d.path + " " + d.detail + "\n";
            QVERIFY2(naming.isEmpty(), qPrintable(naming));
        }
    }

    // MG-1382: a lock, a newer edit of the same note, and a version made while the question is open each refuse the
    // candidate; the song, the candidate and the loaded pair stay as they were. MG-5370: the newer version is asked about in
    // its turn (here: No), so a yes given before it never stores anything.
    void acceptKeepsLocksAndNewerEdits() {
        for (const QString& kind : {QString("locked"), QString("conflict"), QString("stale")}) {
            ws::MemoryWorkspaceStore store;
            auto s = ws::WorkspaceService::create(store, "refuse").take();
            auto person = ws::DocumentBridge::attach(s).take();
            Composition base = longSong();
            base.tracks.pop_back();  // bass only
            QVERIFY(person.edit(base, "seed").ok());
            const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
            const auto snap = s.snapshot("main").value();
            orch::NotePatch patch;
            orch::NoteModify change;
            change.id = snap.envelope.score.tracks[0].notes[8].id;  // bar 3 beat 1
            change.pitch = 47;                                     // it is 43 before
            patch.modify = {change};
            const auto checked = orch::checkNotePatch(snap.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), patch);
            const auto stored = orch::storeIngestedCandidate(s, ws::processIdGenerator(), task,
                                                             orch::CandidateProvenance{"bass_specialist", "offline", "native", false}, snap,
                                                             checked, ws::UtcTime{1700000000000})
                                    .take();
            Composition edited = person.score();
            if (kind == QLatin1String("locked")) edited.tracks[0].locked = true;
            if (kind == QLatin1String("conflict")) edited.tracks[0].notes[8].pitch = 50;
            if (kind != QLatin1String("stale")) QVERIFY2(person.edit(edited, "later").ok(), qPrintable(kind));

            qt::TransportService t(false);
            CompareDock dock([&s] { return &s; }, &t, nullptr);
            dock.setPersonBridge([&person] { return &person; });
            QVERIFY2(dock.openCandidate(QString::fromStdString(stored.recordHash)), qPrintable(dock.statusText()));
            int questions = 0, changes = 0;
            QString asked;
            QObject::connect(&dock, &CompareDock::workspaceChanged, &dock, [&changes] { ++changes; });
            std::size_t expected = s.history("main", 100).value().size();
            dock.setConfirmer([&](const QString& question) {
                ++questions;
                asked = question;
                if (questions > 1) return false;
                auto other = ws::DocumentBridge::attach(s).take();  // a newer version while the question is open
                Composition next = other.score();
                next.tracks[0].notes[0].velocity = 70;
                if (other.edit(next, "meanwhile").ok()) ++expected;
                return true;
            });
            dock.abPanel()->requestAccept();
            QCOMPARE(questions, kind == QLatin1String("stale") ? 2 : 0);
            if (questions == 2)
                QVERIFY2(asked.contains("Branch main changed since") && asked.contains("0 added, 0 removed, 0 moved, 1 changed"), qPrintable(asked));
            QVERIFY2(dock.abPanel()->outcomeText().contains("Not accepted") && dock.abPanel()->outcomeText().contains("Nothing was changed"),
                     qPrintable(kind + ": " + dock.abPanel()->outcomeText()));
            // Each refusal has its own reason: the lock, or the two edits of one note.
            if (kind == QLatin1String("locked")) QVERIFY2(dock.abPanel()->outcomeText().contains("(locked)"), qPrintable(dock.abPanel()->outcomeText()));
            if (kind == QLatin1String("conflict"))
                QVERIFY2(dock.abPanel()->outcomeText().contains("disagree here") && !dock.abPanel()->outcomeText().contains("(locked)"),
                         qPrintable(dock.abPanel()->outcomeText()));
            QCOMPARE(s.history("main", 100).value().size(), expected);
            QVERIFY(s.snapshot("main").value().envelope.score.tracks[0].notes[8].pitch != 47);
            QCOMPARE(changes, kind == QLatin1String("stale") ? 1 : 0);  // the host shows the newer version
            QVERIFY(dock.abController()->loaded());
            QCOMPARE(dock.abController()->pair()->b.tracks[0].notes[8].pitch, 47);
            QVERIFY(orch::loadCandidate(s, stored.recordHash).ok());
        }
    }

    // MG-1382: the branch changes or the dock is closed while the question is open; nothing is written.
    void acceptAfterChange() {
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "gone").take();
        auto person = ws::DocumentBridge::attach(s).take();
        auto other = ws::DocumentBridge::attach(s).take();
        Composition base = longSong();
        base.tracks.pop_back();  // bass only
        QVERIFY(person.edit(base, "seed").ok());
        const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        const auto snap = s.snapshot("main").value();
        orch::NotePatch patch;
        patch.add = {orch::NoteAdd{"Bass", 43, 2 * 1920 + 960, 240, 90}};
        const auto checked = orch::checkNotePatch(snap.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), patch);
        const auto stored = orch::storeIngestedCandidate(s, ws::processIdGenerator(), task,
                                                         orch::CandidateProvenance{"bass_specialist", "offline", "native", false}, snap, checked,
                                                         ws::UtcTime{1700000000000})
                                .take();
        const std::size_t before = s.history("main", 100).value().size();
        qt::TransportService t(false);
        auto* dock = new CompareDock([&s] { return &s; }, &t, nullptr);
        const QPointer<CompareDock> alive(dock);
        dock->setPersonBridge([&person] { return &person; });
        QVERIFY(dock->openCandidate(QString::fromStdString(stored.recordHash)));
        int questions = 0;
        dock->setConfirmer([&](const QString&) {
            ++questions;
            dock->setPersonBridge([&other] { return &other; });
            return true;
        });
        dock->abPanel()->requestAccept();
        QCOMPARE(questions, 1);
        QCOMPARE(dock->abPanel()->outcomeText(), QString("Another song or branch was opened meanwhile. Nothing was changed."));
        QCOMPARE(s.history("main", 100).value().size(), before);
        dock->setConfirmer([&](const QString&) {
            ++questions;
            delete dock;
            return true;
        });
        dock->abPanel()->requestAccept();
        QCOMPARE(questions, 2);
        QVERIFY(alive.isNull());
        QCOMPARE(s.history("main", 100).value().size(), before);
    }

    // MG-1384: request, recorded seeds in words, the loaded pair, an unfair pair and a refusal.
    // MG-1389: the judge line (a disagreeing two-order reading reads tie with both picks; another pair clears it) and the
    // raw/aligned render labels first in the settings text. String content only: no sizes or elision (offscreen fonts).
    void judgeAndRenderLabels() {
        qt::TransportService t(false);
        AbAuditionController ab(&t);
        AbAuditionPanel panel(&ab);
        auto* judge = panel.findChild<QLabel*>("abAuditionJudge");
        QVERIFY(judge);
        QCOMPARE(judge->accessibleDescription(), QString("Judge reading of this pair"));
        QCOMPARE(panel.judgeText(), QString("Judge: no reading loaded for this pair."));
        const Composition a = song(), b = candidateOf(a);
        QVERIFY(ab.load(a, b, {}, "tokA", "candB").ok());
        panel.refresh();
        QVERIFY(panel.alignedText().startsWith("A (original): raw render, its own settings\nB (candidate): aligned render, "));
        QVERIFY(panel.alignedText().contains("changed to A's"));
        QVERIFY(panel.alignedText().contains("Bass: program 34 -> 33 (A's)"));
        orch::OrderVerdict first, second;
        first.order = orch::JudgeOrder::AFirst;
        first.pick = orch::JudgePick::A;
        second.order = orch::JudgeOrder::BFirst;
        second.pick = orch::JudgePick::B;
        panel.setJudgeDecision(orch::decidePair("pair-01", first, second, orch::JudgePolicy{}), "pair-01");
        QVERIFY(panel.judgeText().startsWith("Judge: tie. The two orders disagree"));
        QVERIFY(panel.judgeText().contains("A shown first: picked A; B shown first: picked B"));
        // Another pair loaded: the reading no longer applies.
        Composition c = candidateOf(a);
        c.tracks[0].program = 40;
        QVERIFY(ab.load(a, c, {}, "tokA", "candC").ok());
        panel.refresh();
        QCOMPARE(panel.judgeText(), QString("Judge: no reading loaded for this pair."));
    }

    void fairPairInPanel() {
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "fair").take();
        auto person = ws::DocumentBridge::attach(s).take();
        const Composition base = joinableSong();
        QVERIFY(person.edit(base, "seed").ok());
        qt::TransportService t(false);
        CompareDock dock([&s] { return &s; }, &t, nullptr);
        dock.setPersonBridge([&person] { return &person; });
        auto* panel = dock.fairPanel();
        dock.tabs()->setCurrentWidget(dock.abPanel());
        dock.show();
        dock.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&dock));
        auto* track = panel->findChild<QComboBox*>("fairPairTrack");
        auto* whole = panel->findChild<QCheckBox*>("fairPairWholeSong");
        auto* from = panel->findChild<QSpinBox*>("fairPairFrom");
        auto* to = panel->findChild<QSpinBox*>("fairPairTo");
        auto* seed = panel->findChild<QSpinBox*>("fairPairSeed");
        auto* make = panel->findChild<QPushButton*>("fairPairMake");
        QVERIFY(track && whole && from && to && seed && make);
        QCOMPARE(track->count(), 2);
        QCOMPARE(seed->value(), 1);
        // one QFAIL for the first defect: a QFAIL inside the loop made its increment unreachable (C4702 in Debug)
        if (const auto defects = namingDefects(dock.abPanel()); !defects.empty()) {
            const auto& d = defects.front();
            QFAIL(qPrintable(d.rule + " " + d.path + " " + d.detail));
        }

        const std::string head = s.snapshot("main").value().revision.id.str();
        track->setCurrentIndex(track->findText("Lead"));
        QVERIFY(!whole->isChecked() && whole->isEnabled());  // MG-3560: the listening settings work on the whole song
        from->setValue(3);
        to->setValue(6);
        seed->setValue(7);
        make->setFocus();
        QTest::keyClick(make, Qt::Key_Space);
        QVERIFY2(panel->statusText().contains("both with seed 7"), qPrintable(panel->statusText()));
        QVERIFY(make->isEnabled() && make->hasFocus());
        QCOMPARE(seed->value(), 7);  // the last used seed stays
        const QStringList lines = panel->originText().split(QLatin1Char('\n'));
        QCOMPARE(lines.size(), 3);
        QCOMPARE(lines[0], QString("A: seed 7, track Lead, bars 3-6, plain generation"));
        QCOMPARE(lines[1], QString("B: seed 7, track Lead, bars 3-6, joins the bars around it"));
        QCOMPARE(lines[2], QString("Fair pair: same seed, track, bars and starting version, and one setting differs."));
        QVERIFY(dock.abController()->loaded() && !dock.sideA().isEmpty() && dock.sideA() != dock.currentCandidate());
        QCOMPARE(s.snapshot("main").value().revision.id.str(), head);
        // Unsaved edits that can't be stored: no pair is made and the loaded one stays.
        const QString loadedB = dock.currentCandidate();
        dock.setBeforeWrite([] { return QString("Your latest edits could not be saved yet."); });
        make->click();
        QCOMPARE(panel->statusText(), QString("Your latest edits could not be saved yet. No pair was made."));
        QCOMPARE(dock.currentCandidate(), loadedB);
        dock.setBeforeWrite({});
        // Against the base version the claim is withdrawn.
        QVERIFY(dock.setSideA(QString()));
        QVERIFY2(panel->originText().contains("A: no seed recorded") && panel->originText().contains("Not a fair pair"),
                 qPrintable(panel->originText()));
        // A refused request says why and keeps the loaded pair.
        const QString opened = dock.currentCandidate();
        from->setValue(6);
        to->setValue(3);
        make->click();
        QVERIFY2(panel->statusText().contains("No pair was made") && panel->statusText().contains("not changed"), qPrintable(panel->statusText()));
        QCOMPARE(dock.currentCandidate(), opened);
        QCOMPARE(s.snapshot("main").value().revision.id.str(), head);
    }

    // MG-1384 amendment 001: what can't work is greyed out with the reason; the motif setting; a setting that changed
    // nothing; no track and only locked tracks; a side that was made in another way.
    void fairPairChoices() {
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "choices").take();
        auto person = ws::DocumentBridge::attach(s).take();
        const Composition base = joinableSong();
        QVERIFY(person.edit(base, "seed").ok());
        qt::TransportService t(false);
        CompareDock dock([&s] { return &s; }, &t, nullptr);
        dock.setPersonBridge([&person] { return &person; });
        auto* panel = dock.fairPanel();
        dock.tabs()->setCurrentWidget(dock.abPanel());
        dock.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dock));
        auto* track = panel->findChild<QComboBox*>("fairPairTrack");
        auto* whole = panel->findChild<QCheckBox*>("fairPairWholeSong");
        auto* from = panel->findChild<QSpinBox*>("fairPairFrom");
        auto* to = panel->findChild<QSpinBox*>("fairPairTo");
        auto* seed = panel->findChild<QSpinBox*>("fairPairSeed");
        auto* setting = panel->findChild<QComboBox*>("fairPairSetting");
        auto* make = panel->findChild<QPushButton*>("fairPairMake");
        auto* reason = panel->findChild<QLabel*>("fairPairReason");
        QVERIFY(track && whole && from && to && seed && setting && make && reason);
        QCOMPARE(setting->itemText(0), QString("Joins the bars around it"));
        QCOMPARE(setting->itemText(1), QString("Repeats the motif of the bar before (both sides join the bars around them)"));
        auto offered = [&](int row) { return setting->model()->flags(setting->model()->index(row, 0)).testFlag(Qt::ItemIsEnabled); };
        track->setCurrentIndex(track->findText("Lead"));
        QCOMPARE(setting->itemText(2), QString("Fits the other tracks (no new note clashes with them)"));
        QCOMPARE(setting->itemText(3), QString("Repeats the song's motif at every section (both sides fit the other tracks)"));
        // Bars 3-6: every setting works; the joining settings can't work on the whole song, and the text says why. The
        // whole song stays a choice for the listening settings (MG-3560).
        from->setValue(3);
        to->setValue(6);
        QVERIFY(offered(0) && offered(1) && offered(2) && offered(3) && make->isEnabled() && whole->isEnabled());
        QVERIFY2(reason->text().contains("The whole song has no bars around it to join; choose bars"), qPrintable(reason->text()));
        // From bar 1 there is no bar before: the motif is greyed out, the joining is not.
        from->setValue(1);
        QVERIFY(offered(0) && !offered(1) && make->isEnabled());
        QVERIFY2(reason->text().contains("There is no bar before bar 1 whose motif could be repeated"), qPrintable(reason->text()));
        // A setting that was chosen before stays chosen; the button is off until the bars fit again.
        from->setValue(3);
        setting->setCurrentIndex(1);
        from->setValue(1);
        QVERIFY(setting->currentIndex() == 1 && !make->isEnabled());
        from->setValue(3);
        QVERIFY(make->isEnabled());
        // Bar 1 to the last bar is the whole song: nothing works.
        from->setValue(1);
        to->setValue(to->maximum());
        QVERIFY(!offered(0) && !offered(1) && !make->isEnabled());
        const std::size_t versions = s.history("main", 100).value().size();
        make->click();
        QVERIFY(dock.currentCandidate().isEmpty());
        // The motif setting: A joins the bars, B repeats the motif as well, and the plain version is mentioned.
        from->setValue(3);
        to->setValue(6);
        seed->setValue(7);
        make->click();
        QVERIFY2(panel->statusText().contains("A plain version was needed on the way"), qPrintable(panel->statusText()));
        QVERIFY2(QRegularExpression("Motif of the bar before: [1-9][0-9]* notes? placed").match(panel->statusText()).hasMatch(), qPrintable(panel->statusText()));
        const QStringList lines = panel->originText().split(QLatin1Char('\n'));
        QCOMPARE(lines.size(), 3);
        QCOMPARE(lines[0], QString("A: seed 7, track Lead, bars 3-6, joins the bars around it"));
        QCOMPARE(lines[1], QString("B: seed 7, track Lead, bars 3-6, joins the bars around it and repeats the motif of the bar before"));
        QVERIFY(lines[2].startsWith("Fair pair:"));
        QCOMPARE(s.history("main", 100).value().size(), versions);
        // A side made in another way is named as such.
        orch::CandidateOrigin a, b;
        a.recorded = b.recorded = true;
        a.tracks = b.tracks = {"Lead"};
        a.made = orch::SideMethod::Plain;
        a.method = "plain generation";
        b.method = "model x";
        panel->setOrigins(a, b);
        QVERIFY2(panel->originText().contains("Not a fair pair: B was made in another way (model x)."), qPrintable(panel->originText()));
        // While a pair is made the button is off.
        panel->setBusy(true);
        QVERIFY(!make->isEnabled());
        panel->setBusy(false);
        QVERIFY(make->isEnabled());
        // No song, no track, only locked tracks: the button is off and the text says why.
        panel->setSong(nullptr, "Open a song workspace first.");
        QVERIFY(!make->isEnabled());
        QCOMPARE(panel->statusText(), QString("Open a song workspace first."));
        Composition none = base;
        none.tracks.clear();
        panel->setSong(&none, {});
        QVERIFY(!make->isEnabled());
        QCOMPARE(panel->statusText(), QString("The song has no track yet."));
        Composition locked = base;
        for (auto& x : locked.tracks) x.locked = true;
        panel->setSong(&locked, {});
        QVERIFY(!make->isEnabled());
        QCOMPARE(panel->statusText(), QString("Every track is locked; unlock one first."));
    }

    // No note is held into bar 3 and the song has no chords, so joining changes nothing: the panel says so and loads no pair.
    void fairPairSameNotes() {
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "same").take();
        auto person = ws::DocumentBridge::attach(s).take();
        Composition base = longSong();
        base.tracks[0].role = TrackRole::Bass;
        base.tracks[1].role = TrackRole::Lead;
        QVERIFY(person.edit(base, "seed").ok());
        qt::TransportService t(false);
        CompareDock dock([&s] { return &s; }, &t, nullptr);
        dock.setPersonBridge([&person] { return &person; });
        auto* panel = dock.fairPanel();
        dock.tabs()->setCurrentWidget(dock.abPanel());
        dock.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dock));
        auto* track = panel->findChild<QComboBox*>("fairPairTrack");
        track->setCurrentIndex(track->findText("Lead"));
        panel->findChild<QSpinBox*>("fairPairFrom")->setValue(3);
        panel->findChild<QSpinBox*>("fairPairTo")->setValue(6);
        panel->findChild<QPushButton*>("fairPairMake")->click();
        QVERIFY2(panel->statusText().startsWith("With seed 1 the setting changed nothing: both sides have the same notes"), qPrintable(panel->statusText()));
        QVERIFY(dock.sideA().isEmpty());
    }

    // MG-1073 compare dock: side A = the base version or another candidate of the same task; labels say which.
    void compareDockSideA() {
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "dock").take();
        auto person = ws::DocumentBridge::attach(s).take();
        Composition base = longSong();
        base.tracks.pop_back();  // bass only
        QVERIFY(person.edit(base, "seed").ok());
        const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        const auto snap = s.snapshot("main").value();
        auto store1 = [&](std::vector<orch::NoteAdd> adds) {
            orch::NotePatch p;
            p.add = std::move(adds);
            const auto r = orch::checkNotePatch(snap.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), p);
            return orch::storeIngestedCandidate(s, ws::processIdGenerator(), task,
                                                orch::CandidateProvenance{"bass_specialist", "pp_fake0123456789", "qwen-label", true}, snap, r,
                                                ws::UtcTime{1700000000000})
                .take();
        };
        const orch::NoteAdd x{"Bass", 43, 2 * 1920 + 960, 240, 90}, y{"Bass", 47, 2 * 1920 + 960, 240, 90}, z{"Bass", 50, 3 * 1920, 240, 90};
        const auto c1 = store1({x, y});
        const auto c2 = store1({y, x});  // same notes, another patch and record
        const auto c3 = store1({z});
        QVERIFY(c1.recordHash != c2.recordHash && c2.recordHash != c3.recordHash);
        qt::TransportService t(false);
        CompareDock dock([&s] { return &s; }, &t, nullptr);
        const QString h1 = QString::fromStdString(c1.recordHash), h2 = QString::fromStdString(c2.recordHash),
                      h3 = QString::fromStdString(c3.recordHash);
        QVERIFY(!dock.setSideA(h3));  // nothing opened yet
        QVERIFY2(dock.openCandidate(h2), qPrintable(dock.statusText()));
        QVERIFY2(dock.statusText().contains("same notes as candidate " + h1.left(16)), qPrintable(dock.statusText()));
        QCOMPARE(dock.sideLabelText(), "A = base version, B = candidate " + h2.left(16));
        QVERIFY(dock.abController()->describe().contains("A = base version"));
        auto* choice = dock.findChild<QComboBox*>("compareSideA");
        QVERIFY(choice && choice->isEnabled() && choice->count() == 3);  // base, c1, c3
        QVERIFY(!choice->accessibleName().isEmpty() && !choice->accessibleDescription().isEmpty());
        QVERIFY2(dock.setSideA(h3), qPrintable(dock.statusText()));
        QCOMPARE(dock.sideLabelText(), "A = candidate " + h3.left(16) + ", B = candidate " + h2.left(16));
        QVERIFY(dock.abController()->loaded());
        QVERIFY(!dock.setSideA(h2));  // side B itself
        QVERIFY(dock.setSideA(QString()));
        QCOMPARE(dock.sideLabelText(), "A = base version, B = candidate " + h2.left(16));
        QVERIFY(dock.openCandidate(h3));
        QVERIFY(!dock.statusText().contains("same notes"));
    }
};

MG_QTEST_MAIN(test_ab_audition, TestAbAudition)
#include "test_ab_audition.moc"
