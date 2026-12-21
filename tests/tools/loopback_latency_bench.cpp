// MG-3804 round-trip loopback latency and jitter (evidence tool; CTest runs it with a stand-in only).
// One test note at a time goes out through the studio's MIDI output service and the clock runs until the studio's MIDI
// input service hands the same note back. A device is opened only when both names are given, so without a loopback cable
// or driver the report says "not measured" and holds no latency figure.
//   round trip  send called -> the note is handled by the program; output driver, cable, input driver and event queue
//   jitter      how much the round trip changes from note to note: its spread, not a second latency
// A stand-in (--stand-in) replaces the device by known delays on a clock of its own, to prove the arithmetic. Its
// figures stand under "stand_in", never under "round_trip", and "measured" stays false.
// Usage: loopback_latency_bench --out FILE [--output NAME --input NAME | --stand-in MS,MS,... (0 = lost)] [--notes N]
//   exit 0 report written (also when nothing could be measured), 2 usage, 3 FILE exists, 1 the report was not written
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QSaveFile>
#include <QStringList>
#include <QThread>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/midi/loopback_check.h"
#include "midigenesis/qt/midi_devices.h"

using namespace mg;
using namespace mg::qt;
namespace lb = mg::midi::loopback;
using Clock = std::chrono::steady_clock;

namespace {

constexpr double kLostMs = 500.0;  // a note not back by then is lost
constexpr int kGapMs = 5;          // pause between two notes

double r3(double v) { return std::round(v * 1000.0) / 1000.0; }

struct Trip {
    int sent = 0;
    std::vector<double> ms;  // one per note that came back, in sending order
    std::string stopped;     // a device was lost
};

double nearestRank(std::vector<double> v, double q) {
    std::sort(v.begin(), v.end());
    return v[std::max<std::size_t>(static_cast<std::size_t>(std::ceil(q * double(v.size()))), 1) - 1];
}

Json figures(const Trip& t) {
    double mean = 0, sq = 0;
    for (double v : t.ms) mean += v / double(t.ms.size());
    for (double v : t.ms) sq += (v - mean) * (v - mean) / double(t.ms.size());
    Json j = Json::object();
    j["notes_sent"] = Json(static_cast<std::int64_t>(t.sent));
    j["notes_back"] = Json(static_cast<std::int64_t>(t.ms.size()));
    j["notes_lost"] = Json(static_cast<std::int64_t>(t.sent) - static_cast<std::int64_t>(t.ms.size()));
    Json l = Json::object();
    l["p50_ms"] = r3(nearestRank(t.ms, 0.50));
    l["p95_ms"] = r3(nearestRank(t.ms, 0.95));
    l["max_ms"] = r3(nearestRank(t.ms, 1.0));
    j["latency"] = std::move(l);
    Json s = Json::object();
    s["standard_deviation_ms"] = r3(std::sqrt(sq));
    s["p95_minus_p50_ms"] = r3(nearestRank(t.ms, 0.95) - nearestRank(t.ms, 0.50));
    s["max_minus_min_ms"] = r3(nearestRank(t.ms, 1.0) - nearestRank(t.ms, 0.0));
    j["jitter"] = std::move(s);
    return j;
}

// Sends the notes one after the other. `now` is the clock in ms; `idle` lets it move on while nothing has come back.
Trip run(MidiInputService& in, MidiOutputService& out, int notes, const std::function<double()>& now, const std::function<void()>& idle) {
    Trip t;
    int waitingFor = -1;
    double backAt = 0;
    auto conn = QObject::connect(&in, &MidiInputService::messageReceived, [&](const midi::live::ShortMessage& m) {
        const std::uint32_t status = (0x80u + 0x10u * static_cast<std::uint32_t>(m.kind)) | static_cast<std::uint32_t>(m.channel & 0x0F);
        const std::uint32_t packed = status | (static_cast<std::uint32_t>(m.data1) << 8) | (static_cast<std::uint32_t>(m.data2) << 16);
        if (waitingFor >= 0 && lb::probeIndexOf(packed, lb::kMaxNotes) == waitingFor) {
            backAt = now();
            waitingFor = -1;
        }
    });
    for (int i = 0; i < notes && t.stopped.empty(); ++i) {
        waitingFor = i;
        const double t0 = now();
        if (!out.sendNow(lb::probeNoteOn(i))) {
            t.stopped = "the output was lost";
            break;
        }
        ++t.sent;
        while (waitingFor >= 0 && now() - t0 < kLostMs) {
            QCoreApplication::processEvents(QEventLoop::AllEvents);
            if (waitingFor >= 0) idle();
        }
        if (waitingFor < 0) t.ms.push_back(backAt - t0);
        waitingFor = -1;  // a late copy is not counted for the next note
        if (in.state() != MidiInputService::State::Connected) t.stopped = "the input was lost";
        (void)out.sendNow(lb::probeNoteOff(i));
        QThread::msleep(kGapMs);
        QCoreApplication::processEvents(QEventLoop::AllEvents);
    }
    QObject::disconnect(conn);
    if (out.state() == MidiOutputService::State::Connected) out.stop();  // safe reset: no note is left sounding
    return t;
}

int usage() {
    std::fprintf(stderr, "usage: loopback_latency_bench --out FILE [--output NAME --input NAME | --stand-in MS,MS,...] [--notes N]\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(loopback_latency_bench, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QString file, outName, inName, standIn;
    int notes = lb::kDefaultNotes;
    const QStringList args = QCoreApplication::arguments().mid(1);
    for (int i = 0; i + 1 < args.size(); i += 2) {
        if (args[i] == "--out") file = args[i + 1];
        else if (args[i] == "--output") outName = args[i + 1];
        else if (args[i] == "--input") inName = args[i + 1];
        else if (args[i] == "--stand-in") standIn = args[i + 1];
        else if (args[i] == "--notes") notes = std::clamp(args[i + 1].toInt(), 2, lb::kMaxNotes);
        else return usage();
    }
    if (args.size() % 2 != 0 || file.isEmpty() || (!standIn.isEmpty() && !(outName + inName).isEmpty())) return usage();
    if (QFile::exists(file)) {
        std::fprintf(stderr, "loopback_latency_bench: %s exists; refusing to overwrite\n", qPrintable(file));
        return 3;
    }

    Json report = Json::object();
    report["schema"] = "mg.bench.loopback/1";
    report["measured"] = false;
    std::string reason;
    if (!standIn.isEmpty()) {
        std::vector<double> delays;
        for (const QString& d : standIn.split(',')) {
            bool ok = false;
            delays.push_back(d.toDouble(&ok));
            if (!ok || delays.back() < 0) return usage();
        }
        double clock = 0;
        auto i = std::make_unique<MockMidiInputPort>();
        i->setDevices({"stand-in"});
        MockMidiInputPort* back = i.get();
        auto o = std::make_unique<MockMidiOutputPort>();
        o->setDevices({"stand-in"});
        o->setOnSend([&](std::uint32_t packed) {
            const int n = lb::probeIndexOf(packed, lb::kMaxNotes);
            if (n < 0) return;
            const double d = delays[static_cast<std::size_t>(n) % delays.size()];
            if (d == 0) return;  // lost
            clock += d;
            back->inject(packed, static_cast<std::int64_t>(clock));
        });
        MidiInputService in(std::move(i));
        MidiOutputService out(std::move(o));
        if (!in.choose("stand-in").ok() || !out.choose("stand-in").ok()) return usage();
        const Trip t = run(in, out, notes, [&] { return clock; }, [&] { clock += 1.0; });
        Json s = t.ms.empty() ? Json::object() : figures(t);
        s["what"] = "known delays on a clock of their own; no device, no cable, no measurement";
        report["stand_in"] = std::move(s);
        reason = "a stand-in was used instead of a device";
    } else if (outName.isEmpty() || inName.isEmpty()) {
        reason = "no loopback device was named (--output and --input)";
    } else {
        MidiInputService in(makeWinMmInputPort());
        MidiOutputService out(makeWinMmOutputPort());
        Json path = Json::object();
        path["output"] = outName.toStdString();
        path["output_api"] = out.port()->apiName().toStdString();
        path["input"] = inName.toStdString();
        path["input_api"] = in.port()->apiName().toStdString();
        report["device_path"] = std::move(path);
        const Status si = in.choose(inName);
        const Status so = si.ok() ? out.choose(outName) : okStatus();
        if (!si.ok() || !so.ok()) {
            reason = "the " + std::string(si.ok() ? "output" : "input") + " was not opened: " + (si.ok() ? so : si).error().code;
        } else {
            const auto zero = Clock::now();
            const Trip t = run(in, out, notes, [&] { return std::chrono::duration<double, std::milli>(Clock::now() - zero).count(); }, [] {});
            if (!t.stopped.empty()) reason = t.stopped + " after " + std::to_string(t.sent) + " notes";
            else if (t.ms.size() < 2) reason = std::to_string(t.ms.size()) + " of " + std::to_string(t.sent) + " notes came back: no loopback between the two";
            else {
                report["measured"] = true;
                report["round_trip"] = figures(t);
            }
        }
    }
    if (!reason.empty()) report["not_measured_because"] = reason;
    report["what"] = "one test note at a time, from the send until the program handles it on the way back";
    report["audio_device"] = "not measured: the program records no audio, so a cable from sound output to input has no reader";
    report["rule"] = "latency and jitter are separate numbers; without a loopback device there is no number";

    const std::string text = report.dump(2) + "\n";
    QSaveFile f(file);
    if (!f.open(QIODevice::WriteOnly) || f.write(text.data(), qint64(text.size())) != qint64(text.size()) || !f.commit()) {
        std::fprintf(stderr, "loopback_latency_bench: the report was not written\n");
        return 1;
    }
    if (report["measured"].asBool()) {
        const Json &l = report["round_trip"]["latency"], &s = report["round_trip"]["jitter"];
        std::printf("round trip p50 %.3f p95 %.3f max %.3f ms; jitter (standard deviation) %.3f ms\n", l["p50_ms"].asDouble(),
                    l["p95_ms"].asDouble(), l["max_ms"].asDouble(), s["standard_deviation_ms"].asDouble());
    } else {
        std::printf("round trip: not measured (%s)\n", reason.c_str());
    }
    std::printf("loopback_latency_bench: report written\n");
    return 0;
}
