// MG-521 / MG-523 real MIDI port probe (evidence tool; opens a device only when named on the command line).
// It drives the studio's own services - MidiOutputService over the WinMM output port and MidiInputService over the
// WinMM input port (src/qt/midi_devices.cpp) - so a run exercises the same code path as Transport > MIDI devices.
//   --list                      print the WinMM input and output device names (API enumeration only; opens nothing)
//   --out NAME --in NAME        round trip: play a fixed 8-note phrase out of NAME and require every scheduled message
//                               (program change, note-ons, note-offs) to come back in order on the input, followed by
//                               the 64 safe-reset controllers; prints arrival latency (receive time minus due time)
//   --out NAME                  output only: play the phrase (the owner listens / watches the device), report losses
//   --in NAME --listen SECONDS  input only: print every channel message received for SECONDS (the owner plays keys)
//   --self-check                the round trip over a loopback test double (MOCK; checks this tool's comparison)
//   --self-check-drop           the same with the third note-on dropped: must be reported incomplete (negative control)
// Lines: "IN <ms> <kind> <channel> <data1> <data2>", "RESULT ...", and "midi_roundtrip_probe: done" on success.
// Exit codes: 0 ok, 1 round trip incomplete / device lost, 2 usage, 3 device could not be opened.
// This tool never records into a song and sends nothing unless an output is named. It does not decide whether a
// device is physical or virtual: the caller labels the run.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QTimer>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/midi/live.h"
#include "midigenesis/midi/output_schedule.h"
#include "midigenesis/qt/midi_devices.h"

using namespace mg;
using mg::midi::live::MessageKind;
using mg::midi::live::ShortMessage;

namespace {

const char* kindName(MessageKind k) {
    switch (k) {
        case MessageKind::NoteOff: return "note_off";
        case MessageKind::NoteOn: return "note_on";
        case MessageKind::PolyPressure: return "poly_pressure";
        case MessageKind::ControlChange: return "control_change";
        case MessageKind::ProgramChange: return "program_change";
        case MessageKind::ChannelPressure: return "channel_pressure";
        case MessageKind::PitchBend: return "pitch_bend";
    }
    return "?";
}

// Eight notes, 0.25 s apart, 0.2 s long, channel 1, program 1 (index 0), pitches 60..74, velocities 80..101.
Composition phrase() {
    Composition c;
    c.title = "MIDI round trip";
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    t.name = "Probe";
    t.program = 0;
    for (int i = 0; i < 8; ++i) t.notes.push_back({c.allocateId(), Tick(i) * 240, 192, 60 + 2 * i, 80 + 3 * i});
    c.tracks.push_back(t);
    return c;
}

struct Arrival {
    ShortMessage m;
    qint64 atMs = 0;  // since play() was called
};

bool sameMessage(const ShortMessage& a, const ShortMessage& b) {
    return a.kind == b.kind && a.channel == b.channel && a.data1 == b.data1 && (a.kind == MessageKind::NoteOff || a.data2 == b.data2);
}

struct Comparison {
    std::size_t expected = 0, matched = 0, resetExpected = 0, resetSeen = 0, extras = 0;
    std::vector<double> latencyMs;  // note-ons only
};

// Expected scheduled messages must appear as an in-order subsequence of the received ones; the safe reset (64 CCs)
// must follow. Anything else received (for example a driver's own reset) is counted as extra, not as a failure.
Comparison compare(const std::vector<midi::output::TimedMessage>& schedule, const std::vector<Arrival>& got) {
    Comparison r;
    std::vector<std::pair<ShortMessage, double>> want;
    for (const auto& t : schedule)
        if (auto m = midi::live::decodeShort(t.packed, 0)) want.emplace_back(*m, t.seconds * 1000.0);
    std::vector<ShortMessage> reset;
    for (std::uint32_t p : midi::output::safeResetMessages({}))
        if (auto m = midi::live::decodeShort(p, 0)) reset.push_back(*m);
    r.expected = want.size();
    r.resetExpected = reset.size();
    std::size_t gi = 0;
    for (const auto& [w, dueMs] : want) {
        while (gi < got.size() && !sameMessage(got[gi].m, w)) ++gi;
        if (gi == got.size()) break;
        ++r.matched;
        if (w.kind == MessageKind::NoteOn) r.latencyMs.push_back(double(got[gi].atMs) - dueMs);
        ++gi;
    }
    std::size_t ri = 0;
    for (; gi < got.size() && ri < reset.size(); ++gi)
        if (sameMessage(got[gi].m, reset[ri])) ++ri;
    r.resetSeen = ri;
    r.extras = got.size() - std::min(got.size(), r.matched + r.resetSeen);
    return r;
}

void printDevices(const char* label, const QStringList& names) {
    std::printf("%s devices: %d\n", label, int(names.size()));
    for (int i = 0; i < names.size(); ++i) std::printf("  %s[%d] %s\n", label, i, names.at(i).toUtf8().constData());
}

// Loopback test double for --self-check: every sent message is injected into the paired mock input port.
class LoopbackOut final : public qt::MidiOutputPort {
public:
    LoopbackOut(qt::MockMidiInputPort* in, bool dropThirdNoteOn) : in_(in), drop_(dropThirdNoteOn) {}
    QString apiName() const override { return QStringLiteral("mock-loopback"); }
    QStringList deviceNames() override { return {QStringLiteral("Loop Out")}; }
    Status open(int) override {
        open_ = true;
        return okStatus();
    }
    Status send(std::uint32_t packed) override {
        if ((packed & 0xF0u) == 0x90u && ((packed >> 16) & 0x7Fu) > 0 && ++noteOns_ == 3 && drop_) return okStatus();
        in_->inject(packed, clock_.isValid() ? clock_.elapsed() : 0);
        return okStatus();
    }
    void reset() override {}
    void close() override { open_ = false; }
    bool isOpen() const override { return open_; }
    void start() { clock_.start(); }

private:
    qt::MockMidiInputPort* in_;
    bool drop_ = false;
    int noteOns_ = 0;
    QElapsedTimer clock_;
    bool open_ = false;
};

struct Args {
    bool list = false, selfCheck = false, dropOne = false;
    QString out, in;
    int listenSeconds = -1;
};

int usage() {
    std::fprintf(stderr,
                 "usage: midi_roundtrip_probe --list | --self-check | --self-check-drop | --out NAME [--in NAME] | --in NAME --listen SECONDS\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(midi_roundtrip_probe, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    Args a;
    for (int i = 1; i < argc; ++i) {
        const std::string s = argv[i];
        if (s == "--list") a.list = true;
        else if (s == "--self-check") a.selfCheck = true;
        else if (s == "--self-check-drop") a.selfCheck = a.dropOne = true;
        else if (s == "--out" && i + 1 < argc) a.out = QString::fromLocal8Bit(argv[++i]);
        else if (s == "--in" && i + 1 < argc) a.in = QString::fromLocal8Bit(argv[++i]);
        else if (s == "--listen" && i + 1 < argc) a.listenSeconds = std::atoi(argv[++i]);
        else return usage();
    }
    if (!a.list && !a.selfCheck && a.out.isEmpty() && a.in.isEmpty()) return usage();
    if (a.listenSeconds >= 0 && (a.in.isEmpty() || !a.out.isEmpty() || a.listenSeconds < 1 || a.listenSeconds > 600)) return usage();
    if (!a.in.isEmpty() && a.out.isEmpty() && a.listenSeconds < 0) return usage();

    std::unique_ptr<qt::MidiInputPort> inPort;
    std::unique_ptr<qt::MidiOutputPort> outPort;
    LoopbackOut* loop = nullptr;
    if (a.selfCheck) {
        auto mockIn = std::make_unique<qt::MockMidiInputPort>();
        mockIn->setDevices({QStringLiteral("Loop In")});
        auto lo = std::make_unique<LoopbackOut>(mockIn.get(), a.dropOne);
        loop = lo.get();
        inPort = std::move(mockIn);
        outPort = std::move(lo);
        a.in = QStringLiteral("Loop In");
        a.out = QStringLiteral("Loop Out");
        std::printf("mode: self-check (MOCK loopback; not device evidence)\n");
    } else {
        inPort = qt::makeWinMmInputPort();
        outPort = qt::makeWinMmOutputPort();
        std::printf("api: %s in, %s out\n", inPort->apiName().toUtf8().constData(), outPort->apiName().toUtf8().constData());
    }
    qt::MidiInputService input(std::move(inPort));
    qt::MidiOutputService output(std::move(outPort));

    if (a.list) {
        printDevices("in", input.devices());
        printDevices("out", output.devices());
        std::printf("midi_roundtrip_probe: done\n");
        return 0;
    }

    std::vector<Arrival> got;
    QElapsedTimer sinceStart;
    sinceStart.start();
    QObject::connect(&input, &qt::MidiInputService::messageReceived, [&](const ShortMessage& m) {
        got.push_back({m, sinceStart.elapsed()});
        std::printf("IN %lld %s %d %d %d\n", static_cast<long long>(got.back().atMs), kindName(m.kind), m.channel + 1, m.data1, m.data2);
    });

    if (!a.in.isEmpty()) {
        if (auto st = input.choose(a.in); !st.ok()) {
            std::printf("RESULT input_open_failed %s: %s\n", st.error().code.c_str(), st.error().message.c_str());
            return 3;
        }
        std::printf("input: %s\n", input.statusText().toUtf8().constData());
    }
    if (a.listenSeconds > 0) {
        std::printf("listening for %d s: play notes on the device now\n", a.listenSeconds);
        std::fflush(stdout);
        QTimer::singleShot(a.listenSeconds * 1000, &app, &QCoreApplication::quit);
        app.exec();
        const bool lost = input.state() != qt::MidiInputService::State::Connected;
        std::printf("RESULT listen received=%zu state=%s\n", got.size(), input.statusText().toUtf8().constData());
        input.turnOff();
        if (lost) return 1;
        std::printf("midi_roundtrip_probe: done\n");
        return 0;
    }

    if (auto st = output.choose(a.out); !st.ok()) {
        std::printf("RESULT output_open_failed %s: %s\n", st.error().code.c_str(), st.error().message.c_str());
        return 3;
    }
    std::printf("output: %s\n", output.statusText().toUtf8().constData());
    const Composition c = phrase();
    const auto schedule = midi::output::scheduleComposition(c);
    bool finished = false;
    QObject::connect(&output, &qt::MidiOutputService::playingChanged, [&](bool playing) {
        if (!playing && !finished) {
            finished = true;
            QTimer::singleShot(750, &app, &QCoreApplication::quit);  // late arrivals
        }
    });
    QTimer::singleShot(30000, &app, &QCoreApplication::quit);  // safety limit
    if (loop) loop->start();
    sinceStart.restart();
    if (auto st = output.play(c); !st.ok()) {
        std::printf("RESULT play_failed %s\n", st.error().code.c_str());
        return 1;
    }
    app.exec();
    const bool outputLost = output.state() != qt::MidiOutputService::State::Connected;
    std::printf("output state after playback: %s\n", output.statusText().toUtf8().constData());
    output.turnOff();
    input.turnOff();
    if (outputLost || !finished) {
        std::printf("RESULT output_incomplete finished=%d lost=%d\n", finished ? 1 : 0, outputLost ? 1 : 0);
        return 1;
    }
    if (a.in.isEmpty()) {
        std::printf("RESULT output_only scheduled=%zu sent_without_loss=1\n", schedule.size());
        std::printf("midi_roundtrip_probe: done\n");
        return 0;
    }
    const Comparison r = compare(schedule, got);
    std::vector<double> lat = r.latencyMs;
    std::sort(lat.begin(), lat.end());
    const double med = lat.empty() ? 0.0 : lat[lat.size() / 2];
    const double mx = lat.empty() ? 0.0 : lat.back();
    std::printf("RESULT roundtrip expected=%zu matched=%zu reset_expected=%zu reset_seen=%zu extras=%zu received=%zu "
                "noteon_latency_ms median=%.1f max=%.1f\n",
                r.expected, r.matched, r.resetExpected, r.resetSeen, r.extras, got.size(), med, mx);
    const bool complete = r.matched == r.expected && r.resetSeen == r.resetExpected;
    if (a.dropOne) {
        if (complete) return 1;  // the dropped message went unnoticed
        std::printf("negative control: incomplete round trip detected\nmidi_roundtrip_probe: done\n");
        return 0;
    }
    if (!complete) return 1;
    std::printf("midi_roundtrip_probe: done\n");
    return 0;
}
