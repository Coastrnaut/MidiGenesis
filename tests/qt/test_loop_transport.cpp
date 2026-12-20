// MG-1425 loop playback that takes changes at the next pass. Evidence classes:
//   LOGICAL  swapAtNextLoopStart reads the preview transport's PCM source directly (no audio device) and compares the
//            samples on both sides of the loop wrap with the product renderer's output for the old and new versions;
//   MOCK     externalMidiLoop drives MidiOutputService with MockMidiOutputPort on a MOCK clock (timing measured there).
// Listening on real speakers or hardware is never claimed here.
#include "mg_test_main.h"
#include <QtTest>

#include <memory>
#include <set>
#include <utility>

#include "midigenesis/core/project.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/midi/output_schedule.h"
#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/qt/playback.h"
#include "midigenesis/qt/transport.h"

using namespace mg;
using mg::qt::MidiOutputService;
using mg::qt::MockMidiOutputPort;
using mg::qt::PreviewPlayer;
using mg::qt::TransportService;
using mg::transport::TransportOwner;

namespace {
constexpr Tick kSecond = 960;  // 120 bpm, 480 ticks per quarter

// One track on channel 0, program 5: a note held over from before the loop (0.5 s, 0.8 s long), notes at 1.0 s and
// 1.5 s (the second crosses the 2.0 s loop end), a note at the loop end and one after it; a CC inside and one after.
Composition piece(int changedPitch = 60) {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track a;
    a.id = c.allocateId();
    a.name = "Lead";
    a.program = 5;
    a.notes.push_back({c.allocateId(), kSecond / 2, kSecond * 8 / 10, 50, 100});
    a.notes.push_back({c.allocateId(), kSecond, kSecond / 4, changedPitch, 100});
    a.notes.push_back({c.allocateId(), kSecond * 3 / 2, kSecond, 62, 100});
    a.notes.push_back({c.allocateId(), kSecond * 2, kSecond / 4, 64, 100});
    a.notes.push_back({c.allocateId(), kSecond * 5 / 2, kSecond / 4, 65, 100});
    a.controls.push_back({kSecond * 5 / 4, ControlType::ControlChange, 7, 90});
    a.controls.push_back({kSecond * 11 / 5, ControlType::ControlChange, 7, 33});
    c.tracks.push_back(a);
    return c;
}

QByteArray pcmOf(const Composition& c) { return PreviewPlayer::toPcm16(audio::render(c, {}).value()); }
constexpr qint64 kBytesPerSecond = 44100 * 2 * 2;

int status(std::uint32_t m) { return int(m & 0xF0u); }
int data1(std::uint32_t m) { return int((m >> 8) & 0x7Fu); }
int data2(std::uint32_t m) { return int((m >> 16) & 0x7Fu); }
bool isOn(std::uint32_t m) { return status(m) == 0x90 && data2(m) > 0; }
bool isOff(std::uint32_t m) { return status(m) == 0x80 || (status(m) == 0x90 && data2(m) == 0); }
}  // namespace

class TestLoopTransport : public QObject {
    Q_OBJECT
private slots:
    // gui.transport.swap_at_next_loop_start (AC-2, SC-001)
    void swapAtNextLoopStart() {
        TransportService t(false);
        const Composition oldC = piece(60), newC = piece(67), otherC = piece(72);
        QVERIFY(t.claimAndLoad(TransportOwner::Song, "", "v1", oldC).ok());
        // Refusals: no loop yet; a part that does not hold the transport.
        QCOMPARE(t.queueAtNextLoopStart(TransportOwner::Song, "v2", newC).error().code, std::string("transport.no_loop"));
        t.setLoop(1.0, 2.0);
        QCOMPARE(t.queueAtNextLoopStart(TransportOwner::CandidateAudition, "v2", newC).error().code, std::string("transport.not_owner"));
        QVERIFY(t.play().ok());
        auto* src = t.player()->source();
        const QByteArray oldPcm = pcmOf(oldC), newPcm = pcmOf(newC);

        // 1.5 s of the old version, then queue (an older queue is replaced: latest wins), then read across the wrap.
        QByteArray before = src->read(kBytesPerSecond * 3 / 2);
        QVERIFY(t.queueAtNextLoopStart(TransportOwner::Song, "v3", otherC).ok());
        QVERIFY(t.queueAtNextLoopStart(TransportOwner::Song, "v2", newC).ok());
        const int renders = t.renderCount();
        before += src->read(kBytesPerSecond / 2);  // exactly to the loop end
        QCOMPARE(src->swapsApplied(), 0);
        QVERIFY(before == oldPcm.left(kBytesPerSecond * 2));  // every sample up to the loop end is the old version
        const QByteArray after = src->read(kBytesPerSecond / 2);
        QCOMPARE(src->swapsApplied(), 1);
        QVERIFY(after == newPcm.mid(kBytesPerSecond, kBytesPerSecond / 2));  // the next pass is the new version from its first sample
        QVERIFY(after != oldPcm.mid(kBytesPerSecond, kBytesPerSecond / 2));
        QVERIFY(t.isPlaying());                                           // playback never stopped
        // FR-002: claiming the swapped-in content changes nothing (no re-render, still playing at the same place).
        const double pos = t.snapshot().position;
        QVERIFY(t.claimAndLoad(TransportOwner::Song, "", "v2", newC).ok());
        QCOMPARE(t.renderCount(), renders);
        QVERIFY(t.isPlaying());
        QCOMPARE(t.snapshot().position, pos);

        // Stop drops a queued change; restart plays from the start with nothing of before the stop.
        QVERIFY(t.queueAtNextLoopStart(TransportOwner::Song, "v1", oldC).ok());
        QVERIFY(src->hasQueuedPcm());
        t.stop();
        QVERIFY(!src->hasQueuedPcm());
        QCOMPARE(src->frame(), qint64(0));
        QVERIFY(t.play().ok());
        QVERIFY(src->read(kBytesPerSecond / 4) == newPcm.left(kBytesPerSecond / 4));
    }

    // gui.transport.external_midi_loop (AC-3, SC-002, SC-003)
    void externalMidiLoop() {
        // Qt-free pass schedule: balanced, nothing at or after the loop end struck, offs clipped to the loop end.
        const auto pass = midi::output::scheduleLoopPass(piece(), 1.0, 2.0);
        QVERIFY(!pass.empty());
        QCOMPARE(status(pass.front().packed), 0xC0);
        std::multiset<int> open;
        for (const auto& m : pass) {
            QVERIFY(m.seconds >= 0.0 && m.seconds <= 1.0);
            if (isOn(m.packed)) {
                QVERIFY(m.seconds < 1.0);
                open.insert(data1(m.packed));
            }
            if (isOff(m.packed)) open.erase(open.find(data1(m.packed)));
        }
        QVERIFY(open.empty());
        QVERIFY(midi::output::scheduleLoopPass(piece(), 1.0, 1.0005).empty());
        // FR-009: a muted track sends neither its program change nor its notes.
        {
            Composition m = piece();
            Track muted;
            muted.id = m.allocateId();
            muted.name = "Muted pad";
            muted.channel = 3;
            muted.program = 88;
            muted.muted = true;
            muted.notes.push_back({m.allocateId(), kSecond * 3 / 2, kSecond / 4, 72, 100});
            m.tracks.push_back(muted);
            for (const auto& e : midi::output::scheduleLoopPass(m, 1.0, 2.0)) QVERIFY((e.packed & 0x0Fu) != 3u);
        }

        std::int64_t now = 0;
        auto port = std::make_unique<MockMidiOutputPort>();
        port->setDevices({"Synth A"});
        port->setClock([&now] { return now; });
        auto log = port->log();
        MidiOutputService out(std::move(port));
        out.setClock([&now] { return now; });
        QCOMPARE(out.playLoop(piece(), 1.0, 2.0).error().code, std::string("midi.no_output"));
        QVERIFY(out.choose("Synth A").ok());
        QCOMPARE(out.queueLoopChange(piece()).error().code, std::string("midi.not_looping"));
        QCOMPARE(out.playLoop(piece(), 1.0, 1.0005).error().code, std::string("midi.bad_loop"));
        QCOMPARE(out.playLoop(piece(), 3.0, 4.0).error().code, std::string("midi.empty"));

        QVERIFY(out.playLoop(piece(), 1.0, 2.0).ok());
        QVERIFY(out.looping());
        for (now = 0; now < 3000; now += 5) {
            if (now == 1500) QVERIFY(out.queueLoopChange(piece(61)).ok());  // heard from pass 3 (starts at 2000 ms)
            out.pump();
        }
        QCOMPARE(out.loopPasses(), 3);
        const std::size_t loopEndIndex = log->sent.size();
        out.stop();
        QCOMPARE(out.soundingNotes(), std::size_t(0));
        QVERIFY(!out.looping());

        // Walk the sent messages: each pass starts with the program change at exactly k * 1000 ms, followed by its first
        // note at the same time; nothing past the loop end is ever struck; no note sounds at a wrap.
        std::multiset<int> sounding;
        int passStarts = 0;
        std::vector<int> firstNote;
        for (std::size_t i = 0; i < loopEndIndex; ++i) {
            const auto& s = log->sent[i];
            if (status(s.packed) == 0xC0) {
                QVERIFY2(sounding.empty(), "a note was still sounding at a wrap");
                QCOMPARE(s.atMs, std::int64_t(passStarts) * 1000);  // no drift
                ++passStarts;
                firstNote.push_back(-1);
            }
            if (isOn(s.packed)) {
                QVERIFY2(data1(s.packed) != 50 && data1(s.packed) != 64 && data1(s.packed) != 65, "a note outside the loop was struck");
                if (firstNote.back() < 0) {
                    firstNote.back() = data1(s.packed);
                    QCOMPARE(s.atMs, std::int64_t(passStarts - 1) * 1000);
                }
                sounding.insert(data1(s.packed));
            }
            if (isOff(s.packed)) {
                auto it = sounding.find(data1(s.packed));
                if (it != sounding.end()) sounding.erase(it);
                if (data1(s.packed) == 62) QCOMPARE(s.atMs % 1000, std::int64_t(0));  // the crossing note ends at the loop end
            }
            if (status(s.packed) == 0xB0) QVERIFY2(data2(s.packed) != 33, "a controller change after the loop end was sent");
        }
        QCOMPARE(passStarts, 3);
        QCOMPARE(firstNote, (std::vector<int>{60, 60, 61}));  // the queued change from the next pass on, without a stop
        // After stop: the safe reset ends the log (All Notes Off on every channel).
        int allNotesOff = 0;
        for (std::size_t i = loopEndIndex; i < log->sent.size(); ++i)
            allNotesOff += (status(log->sent[i].packed) == 0xB0 && data1(log->sent[i].packed) == 123) ? 1 : 0;
        QCOMPARE(allNotesOff, 16);
    }
};

MG_QTEST_GUILESS_MAIN(test_loop_transport, TestLoopTransport)
#include "test_loop_transport.moc"
