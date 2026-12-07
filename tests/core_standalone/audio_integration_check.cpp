// MG-526 audio integration gate (Qt-free part): links only mg_core and runs in every preset, including core-only.
// It checks, on one deterministic song (4 tracks incl. drums and a muted lead, 16 bars of 4/4, 120 BPM then 90 BPM
// from bar 9), the pure rules the studio gate relies on:
//   - tempo-map bar boundaries against hand-computed seconds;
//   - the ACTUAL offline render (frames, peak, RMS, SHA-256 of the 16-bit samples): length = tempo-map end + the
//     renderer's own tail, non-silent, muted track silent, deterministic, candidate B differs from song A;
//   - the single-owner transport rules (preemption, stale refusal, end of song);
//   - streaming equals the whole render sample for sample;
//   - the guided export: song MIDI byte-identical to the SMF writer, re-import with every note and the end tick,
//     song WAV preview equal to the render, no export folder path in the stem metadata;
//   - the external MIDI schedule and the safe reset used on device loss.
// Labels: [ACTUAL] = produced by the product renderer/exporter on this host. Nothing here plays sound or opens a
// device; speaker, DAW and hardware checks are owner-pending (see the studio gate and the evidence README).
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/transport.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/export_assistant.h"
#include "midigenesis/export/streaming.h"
#include "midigenesis/midi/output_schedule.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x)                                                                              \
    do {                                                                                      \
        if (!(x)) {                                                                           \
            std::fprintf(stderr, "FAIL: %s (%s:%d)\n", #x, __FILE__, __LINE__);               \
            return 1;                                                                         \
        }                                                                                     \
    } while (0)

namespace {

using namespace mg;
namespace fs = std::filesystem;

constexpr int kBars = 16;
constexpr int kTempoChangeBar = 8;  // 0-based: bar 9
static_assert(kBars == 16 && kTempoChangeBar == 8, "the hand-computed seconds below assume this fixture");

Composition gateSong() {
    Composition c;
    c.title = "Gate Song";
    c.timeMap.setTempo(0, 120);
    c.timeMap.setTempo(c.timeMap.barToTick(kTempoChangeBar), 90);
    const char* labels[] = {"intro", "verse", "bridge", "outro"};
    for (int s = 0; s < 4; ++s) c.sections.push_back({labels[s], s == 2 ? "bridge" : "verse", s * 4, 4, 0.5, 0.5, false});
    const Tick beat = 480;
    auto track = [&](const char* name, TrackRole role, int ch, int prog) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        t.channel = ch;
        t.program = prog;
        return t;
    };
    Track piano = track("Piano", TrackRole::Piano, 0, 0), bass = track("Bass", TrackRole::Bass, 1, 33),
          drums = track("Drums", TrackRole::Drums, 9, 0), lead = track("Lead", TrackRole::Lead, 2, 80);
    lead.muted = true;
    const int roots[] = {60, 65, 67, 62};
    for (int bar = 0; bar < kBars; ++bar) {
        const Tick b0 = c.timeMap.barToTick(bar);
        const int root = roots[bar % 4];
        for (int iv : {0, 4, 7}) piano.notes.push_back({c.allocateId(), b0, 4 * beat - 60, root + iv, 70});
        for (int k = 0; k < 4; ++k) {
            bass.notes.push_back({c.allocateId(), b0 + k * beat, beat - 40, root - 24 + (k % 2) * 7, 90});
            drums.notes.push_back({c.allocateId(), b0 + k * beat, 120, k % 2 ? 38 : 36, 100});
            lead.notes.push_back({c.allocateId(), b0 + k * beat, beat / 2, root + 12 + k, 80});
        }
    }
    c.tracks = {piano, bass, drums, lead};
    return c;
}

struct Fingerprint {
    std::size_t frames = 0;
    int sampleRate = 0, channels = 0;
    double peak = 0, rms = 0;
    std::string sha256;
};

std::vector<std::uint8_t> pcm16(const audio::Buffer& b) {
    std::vector<std::uint8_t> out;
    out.reserve(b.samples.size() * 2);
    for (float s : b.samples) {
        const auto v = static_cast<std::int16_t>(std::lround(std::clamp(double(s), -1.0, 1.0) * 32767.0));
        out.push_back(static_cast<std::uint8_t>(static_cast<std::uint16_t>(v) & 0xff));
        out.push_back(static_cast<std::uint8_t>(static_cast<std::uint16_t>(v) >> 8));
    }
    return out;
}

Fingerprint fingerprint(const audio::Buffer& b) {
    Fingerprint f;
    f.frames = b.frames();
    f.sampleRate = b.sampleRate;
    f.channels = b.channels;
    double sum = 0;
    for (float s : b.samples) {
        f.peak = std::max(f.peak, double(std::fabs(s)));
        sum += double(s) * double(s);
    }
    f.rms = b.samples.empty() ? 0.0 : std::sqrt(sum / double(b.samples.size()));
    f.sha256 = sha256Hex(pcm16(b));
    return f;
}

void print(const char* what, const Fingerprint& f) {
    std::printf("[ACTUAL] render %s frames=%zu sr=%d ch=%d seconds=%.6f peak=%.6f rms=%.6f sha256=%s\n", what, f.frames,
                f.sampleRate, f.channels, f.sampleRate ? double(f.frames) / f.sampleRate : 0.0, f.peak, f.rms, f.sha256.c_str());
}

bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) <= eps; }

}  // namespace

MG_TEST_MAIN(audio_integration_check) {
    const auto t0 = std::chrono::steady_clock::now();
    const Composition song = gateSong();
    const audio::RenderOptions ro;

    // ---- tempo map (oracle: hand-computed) ----
    const TimeMap& tm = song.timeMap;
    CHECK(song.endTick() == tm.barToTick(kBars));
    CHECK(near(tm.tickToSeconds(tm.barToTick(8)), 16.0));                   // bar 9: 8 bars x 2 s
    CHECK(near(tm.tickToSeconds(tm.barToTick(12)), 16.0 + 16.0 * 60.0 / 90.0, 1e-4));  // bar 13 (90 BPM is stored as 666,667 us per quarter)
    const double nominalEnd = 16.0 + 32.0 * 60.0 / 90.0;                     // 37.333 s by hand
    const double endSeconds = tm.tickToSeconds(song.endTick());              // the tempo map's exact value
    CHECK(near(endSeconds, nominalEnd, 1e-4));
    std::printf("tempo map: bar9=%.6f bar13=%.6f end=%.6f s\n", tm.tickToSeconds(tm.barToTick(8)),
                tm.tickToSeconds(tm.barToTick(12)), tm.tickToSeconds(song.endTick()));

    // ---- actual render: song A ----
    auto a = audio::render(song, ro);
    CHECK(a.ok());
    const audio::Buffer bufA = a.value();
    const Fingerprint fa = fingerprint(bufA);
    print("song", fa);
    const auto expectFrames = static_cast<std::size_t>(std::ceil((endSeconds + ro.tailSeconds) * ro.sampleRate));
    CHECK(fa.frames == expectFrames || fa.frames + 1 == expectFrames || fa.frames == expectFrames + 1);
    auto framesApi = audio::renderFrames(song, ro);
    CHECK(framesApi.ok() && framesApi.value() == fa.frames);
    CHECK(std::fabs(bufA.seconds() - endSeconds - ro.tailSeconds) <= 1.0 / ro.sampleRate);
    std::printf("duration: rendered=%.6f s, tempo-map end=%.6f s, renderer tail=%.3f s, difference-tail=%.9f s\n",
                bufA.seconds(), endSeconds, ro.tailSeconds, bufA.seconds() - endSeconds - ro.tailSeconds);
    CHECK(fa.sampleRate == 44100 && fa.channels == 2);
    CHECK(fa.peak > 0.01 && fa.peak <= 1.0 && fa.rms > 0.001);
    // Deterministic: a second render is sample-identical.
    auto a2 = audio::render(song, ro);
    CHECK(a2.ok() && fingerprint(a2.value()).sha256 == fa.sha256);
    // The muted lead is silent: unmuting it changes the audio.
    Composition unmuted = song;
    unmuted.tracks[3].muted = false;
    auto u = audio::render(unmuted, ro);
    CHECK(u.ok() && fingerprint(u.value()).sha256 != fa.sha256);

    // ---- candidate B (bass an octave up) ----
    Composition cand = song;
    for (auto& n : cand.tracks[1].notes) n.pitch += 12;
    auto b = audio::render(cand, ro);
    CHECK(b.ok());
    const Fingerprint fb = fingerprint(b.value());
    print("candidate", fb);
    CHECK(fb.frames == fa.frames && fb.sha256 != fa.sha256);

    // ---- transport rules (MG-512) ----
    {
        using namespace mg::transport;
        TransportState ts;
        CHECK(ts.claim(TransportOwner::Song, "song", "song@1", bufA.seconds()).ok());
        CHECK(ts.play().ok());
        CHECK(ts.claim(TransportOwner::CandidateAudition, "cand", "cand@1", b.value().seconds()).ok());
        CHECK(ts.snapshot().owner == TransportOwner::CandidateAudition && ts.snapshot().state == PlayState::Stopped);
        bool preempted = false;
        for (const auto& e : ts.events()) preempted = preempted || (e.kind == TransportEvent::Kind::Preempted && e.owner == TransportOwner::Song);
        CHECK(preempted);
        ts.invalidate(TransportOwner::CandidateAudition);
        auto refused = ts.play();
        CHECK(!refused.ok() && refused.error().code == "transport.stale");
        CHECK(ts.claim(TransportOwner::Song, "song", "song@2", bufA.seconds()).ok());
        CHECK(ts.play().ok());
        ts.sync(bufA.seconds(), false);  // the player stopped by itself at the end
        bool ended = false;
        for (const auto& e : ts.events()) ended = ended || e.kind == TransportEvent::Kind::Ended;
        CHECK(ended && ts.snapshot().state != PlayState::Playing);
        CHECK(!ts.claim(TransportOwner::None, "x", "x", 1.0).ok());
        std::printf("transport: %zu events, preempt/stale/ended checked\n", ts.events().size());
    }

    // ---- streaming equals the whole render ----
    {
        exporter::StreamOptions so;
        so.chunkSeconds = 2.0;
        auto s = exporter::makeSongStream(song, ro, so);
        CHECK(s.ok());
        auto stream = s.value();
        stream->start(0);
        std::vector<float> got, buf(4096 * 2);
        for (int i = 0; i < 1000000; ++i) {
            auto r = stream->read(buf.data(), 4096);
            got.insert(got.end(), buf.begin(), buf.begin() + std::ptrdiff_t(r.audioFrames * 2));
            if (r.ended) break;
            if (r.audioFrames == 0) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        stream->cancel();
        CHECK(got == bufA.samples);
        std::printf("[ACTUAL] stream frames=%zu equal to the whole render\n", got.size() / 2);
    }

    // ---- guided export (MG-524) ----
    {
        std::error_code ec;
        const fs::path parent = fs::temp_directory_path() / ("mg526-core-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        const mgtest::TempGuard tempGuard(parent);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
        fs::create_directories(parent, ec);
        CHECK(!ec);
        exporter::AssistantChoice choice;
        choice.audioPreviews = true;
        auto plan = exporter::planAssistantExport(song, parent.string(), choice);
        CHECK(plan.ok());
        CHECK(plan.value().existing().empty());
        auto run = exporter::runAssistantExport(song, parent.string(), choice, nullptr);
        CHECK(run.ok() && !run.value().cancelled && run.value().audioError.empty());
        std::set<std::string> planned, written(run.value().written.begin(), run.value().written.end());
        for (const auto& f : plan.value().files) planned.insert(f.relative);
        CHECK(planned == written);
        const fs::path dir = pathFromUtf8(plan.value().directory);
        const std::string name = plan.value().name;
        auto mid = midi::readFileBytes((dir / pathFromUtf8(name + ".mid")).string());
        CHECK(mid.ok());
        CHECK(mid.value() == midi::writeSmf(midi::compositionToSmf(song)));
        auto smf = midi::readSmf(mid.value());
        CHECK(smf.ok());
        midi::ImportReport rep;
        auto back = midi::smfToComposition(smf.value(), rep);
        CHECK(back.ok());
        std::size_t notesIn = 0, notesBack = 0;
        for (const auto& t : song.tracks) notesIn += t.notes.size();
        for (const auto& t : back.value().tracks) notesBack += t.notes.size();
        CHECK(notesIn == notesBack);
        // The conductor track's End Of Track is the song's end (16 bars), so the file's duration is the tempo map's.
        Tick eot = 0;
        for (const auto& ev : smf.value().tracks.front().events) eot = std::max(eot, ev.tick);
        CHECK(eot * song.timeMap.ppq() == song.endTick() * smf.value().division);
        const double backEnd = song.timeMap.tickToSeconds(eot * song.timeMap.ppq() / smf.value().division);
        CHECK(near(backEnd, endSeconds, 1e-9));
        auto wav = midi::readFileBytes((dir / pathFromUtf8("audio/" + name + ".wav")).string());
        CHECK(wav.ok());
        CHECK(wav.value() == audio::encodeWav16(bufA));
        auto info = audio::parseWav(wav.value());
        CHECK(info.ok() && info.value().frames == fa.frames);
        auto meta = midi::readFileBytes((dir / "stems.json").string());
        CHECK(meta.ok());
        const std::string metaText(meta.value().begin(), meta.value().end());
        CHECK(metaText.find(parent.string()) == std::string::npos);
        CHECK(metaText.find(parent.generic_string()) == std::string::npos);
        std::printf("[ACTUAL] export %zu files, song MIDI %zu bytes (notes %zu, end %.6f s), song WAV sha256=%s equals the render\n",
                    written.size(), mid.value().size(), notesBack, backEnd, sha256Hex(wav.value()).c_str());
        fs::remove_all(parent, ec);
    }

    // ---- external MIDI schedule and safe reset (MG-523) ----
    {
        const auto sched = midi::output::scheduleComposition(song);
        CHECK(!sched.empty());
        int on = 0, off = 0;
        double last = 0;
        for (std::size_t i = 0; i < sched.size(); ++i) {
            const auto& m = sched[i];
            CHECK(m.seconds + 1e-12 >= last);
            last = m.seconds;
            const int status = int(m.packed & 0xf0), ch = int(m.packed & 0x0f), vel = int((m.packed >> 16) & 0x7f);
            CHECK(ch != 2);  // the muted lead's channel is never scheduled
            if (status == 0x90 && vel > 0) ++on;
            if (status == 0x80 || (status == 0x90 && vel == 0)) ++off;
        }
        std::size_t audible = 0;
        for (const auto& t : song.tracks)
            if (!t.muted) audible += t.notes.size();
        CHECK(std::size_t(on) == audible && on == off);
        CHECK(last <= endSeconds + 1e-6);
        const auto reset = midi::output::safeResetMessages({{0, 60}, {1, 36}});
        CHECK(reset.size() == 2 + 16 * std::size_t(midi::output::kResetControllersPerChannel));
        for (int i = 0; i < 2; ++i) {
            const int status = int(reset[std::size_t(i)] & 0xf0);
            CHECK(status == 0x80 || (status == 0x90 && ((reset[std::size_t(i)] >> 16) & 0x7f) == 0));
        }
        std::printf("schedule: %zu messages (%d note-ons, %d note-offs), safe reset %zu messages\n", sched.size(), on, off, reset.size());
    }

    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("measurement: total %.1f ms (not a target)\n", ms);
    std::printf("audio_integration_check: OK\n");
    return 0;
}
