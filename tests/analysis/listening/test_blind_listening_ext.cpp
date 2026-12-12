// MG-1140 S3: listening excerpt audio (mg::blind::cutExcerpt), b5 tests 4-7 on oscillator renders of planted songs,
// plus the G7 fade-in measurement (research answer 2) on a planted 1 kHz sine at 44.1 and 48 kHz. The G7 numbers
// are logged per check for research review; this is a measurement of the signal, no listening claim. Test 14 (MG-284
// and MG-632 outputs unchanged) is the unchanged existing suites: cutExcerpt is a separate function.
//   blind_listening_ext_check
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#include "midigenesis/analysis/blind_listening.h"
#include "midigenesis/analysis/listening_excerpt.h"
#include "midigenesis/export/audio.h"
#include "mg_test_main.h"

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kLsb = 1.0 / 32768.0;
int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}
void logv(const std::string& what, double v) {
    char b[200];
    std::snprintf(b, sizeof b, "%s = %.9g", what.c_str(), v);
    std::cout << b << "\n";
}

mg::Composition song(int bars, int firstBar = 0, int lastBar = -1) {
    mg::Composition c;
    c.timeMap.setTempo(0, 120.0);
    mg::Track t;
    t.id = c.allocateId();
    t.name = "lead";
    t.program = 0;
    if (lastBar < 0) lastBar = bars;
    for (int b = firstBar; b < lastBar; ++b) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = c.timeMap.barToTick(b);
        n.duration = c.timeMap.ticksPerBar(b) * 3 / 2;  // sounds across the next bar line
        n.pitch = 60 + (b % 12);
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    if (lastBar < bars) {  // a quiet marker note keeps the song length at `bars`
        mg::Track m;
        m.id = c.allocateId();
        m.name = "end";
        mg::Note n;
        n.id = c.allocateId();
        n.start = c.timeMap.barToTick(bars - 1);
        n.duration = c.timeMap.ticksPerBar(bars - 1);
        n.velocity = 1;
        m.notes.push_back(n);
        m.muted = true;
        c.tracks.push_back(m);
    }
    return c;
}

struct Excerpt {
    mg::audio::Buffer whole;
    mg::blind::ExcerptAudio cut;
    mg::analysis::listen::ExcerptStart start;
};

Excerpt make(const mg::Composition& c) {
    Excerpt e;
    e.start = mg::analysis::listen::excerptStart(c);
    mg::audio::RenderOptions ro;
    ro.maxSeconds = 600;
    e.whole = mg::audio::render(c, ro).value();
    mg::blind::ExcerptOptions o;
    o.startSeconds = e.start.startSeconds;
    auto r = mg::blind::cutExcerpt(e.whole, o);
    expect(r.ok(), "cutExcerpt ok");
    if (r.ok()) e.cut = r.value();
    return e;
}

void lengthAndFades() {
    // Test 4: exactly 1,984,500 frames and 7,938,044 WAV bytes; a song whose rest after S is 20 s pads 25 s.
    auto full = make(song(100));
    expect(full.cut.audio.frames() == 1984500, "1,984,500 frames");
    expect(mg::audio::encodeWav16(full.cut.audio).size() == 7938044, "7,938,044 WAV bytes");
    expect(full.cut.startFrame == static_cast<std::size_t>(std::llround(full.start.startSeconds * 44100)) &&
               full.start.startBar > 1, "cut at round(S * rate)");
    {
        mg::audio::Buffer shortBuf;
        shortBuf.samples.assign(2 * 44100 * 30, 0.25f);  // 30 s; S = 10 s leaves 20 s
        mg::blind::ExcerptOptions o;
        o.startSeconds = 10.0;
        auto r = mg::blind::cutExcerpt(shortBuf, o);
        expect(r.ok() && r->audio.frames() == 1984500 && std::fabs(r->padSeconds - 25.0) < 1e-12, "pad 25 s recorded");
    }
    // Test 5: frame 0 is 0; frames 1..661 equal the gained source times i/662 within 1 LSB; from 662 on the gained
    // source within 1 LSB; last 44,100 frames fall to 0, last frame 0. Note across S (song() notes overlap bar lines).
    for (const auto* ex : {&full}) {
        const auto& a = ex->cut.audio.samples;
        const auto& w = ex->whole.samples;
        const double g = std::pow(10.0, ex->cut.gainDb / 20.0);
        const std::size_t s0 = ex->cut.startFrame;
        expect(ex->cut.fadeInFrames == 662 && ex->cut.fadeOutFrames == 44100, "fade lengths 662 / 44,100");
        expect(a[0] == 0.0f && a[1] == 0.0f, "frame 0 exactly 0 in both channels");
        double worstIn = 0, worstMid = 0;
        for (std::size_t f = 1; f < 662 + 2000; ++f)
            for (std::size_t c = 0; c < 2; ++c) {
                const double src = w[(s0 + f) * 2 + c] * g;
                const double want = f < 662 ? src * static_cast<double>(f) / 662.0 : src;
                const double d = std::fabs(a[f * 2 + c] - want);
                (f < 662 ? worstIn : worstMid) = std::max(f < 662 ? worstIn : worstMid, d);
            }
        expect(worstIn <= kLsb && worstMid <= kLsb, "fade-in and unfaded frames within 1 LSB");
        const std::size_t n = ex->cut.audio.frames();
        expect(a[(n - 1) * 2] == 0.0f && a[(n - 1) * 2 + 1] == 0.0f, "last frame 0");
        double worstOut = 0;
        for (std::size_t f = 0; f < 44100; ++f) {
            const std::size_t frame = n - 1 - f;
            const double want = w[(s0 + frame) * 2] * g * static_cast<double>(f) / 44100.0;
            worstOut = std::max(worstOut, std::fabs(a[frame * 2] - want));
        }
        expect(worstOut <= kLsb, "fade-out linear to 0 within 1 LSB");
    }
    // A bar-1 short song (L < 60 s).
    auto shortSong = make(song(20));
    expect(shortSong.start.startBar == 1 && shortSong.cut.startFrame == 0 && shortSong.cut.audio.frames() == 1984500 &&
               shortSong.cut.padSeconds > 0 && shortSong.cut.audio.samples[0] == 0.0f,
           "bar-1 short song: padded, faded");
}

void loudnessAndSilence() {
    // Test 6: RMS within 0.05 dB of -23.0; a loud transient triggers peak_limited at or below -1.0 dBFS; no clipping.
    auto full = make(song(100));
    expect(!full.cut.peakLimited && std::fabs(full.cut.rmsAfterDbfs + 23.0) <= 0.05, "RMS -23.0 +/- 0.05 dB");
    logv("test 6 rms_after_dbfs", full.cut.rmsAfterDbfs);
    mg::audio::Buffer spike;
    spike.samples.assign(2 * 44100 * 50, 0.0f);
    for (std::size_t i = 0; i < spike.samples.size(); ++i) spike.samples[i] = 0.001f * static_cast<float>(std::sin(i * 0.01));
    for (std::size_t i = 2 * 44100 * 20; i < 2 * 44100 * 20 + 20; ++i) spike.samples[i] = 0.9f;
    auto lim = mg::blind::cutExcerpt(spike);
    expect(lim.ok() && lim->peakLimited && lim->peakAfterDbfs <= -1.0 + 1e-6, "peak_limited at or below -1 dBFS");
    std::size_t clipped = 0;
    if (lim.ok())
        for (float s : lim->audio.samples) clipped += std::abs(s) > 1.0f;
    expect(clipped == 0, "no clipped sample");
    // Test 7: notes only in the first 10% gives a silent excerpt, kept and flagged; no notes is flagged no_notes.
    auto early = make(song(100, 0, 10));
    expect(early.cut.silent && early.cut.gainDb == 0.0 && early.cut.audio.frames() == 1984500, "silent excerpt kept");
    auto none = mg::analysis::listen::excerptStart(mg::Composition{});
    expect(none.noNotes, "no_notes");
    mg::audio::Buffer bad;
    bad.channels = 0;
    expect(!mg::blind::cutExcerpt(bad).ok(), "bad buffer refused");
}

// G7 (research answer 2): 1 kHz sine at -12 dBFS from t = 0; (a) |first sample| <= 1e-3 FS; (b) the 1 ms-block abs-max
// envelope rises monotonically over the first 15 ms (+/- 1 block) and reaches >= 0.95 of steady state by 16 ms;
// (c) the largest sample-to-sample step over the first 15 ms is <= the steady-state largest step.
void fadeInG7(int rate) {
    mg::audio::Buffer b;
    b.sampleRate = rate;
    const double amp = std::pow(10.0, -12.0 / 20.0);
    const auto frames = static_cast<std::size_t>(rate) * 50;
    b.samples.resize(frames * 2);
    for (std::size_t i = 0; i < frames; ++i)
        b.samples[2 * i] = b.samples[2 * i + 1] = static_cast<float>(amp * std::sin(2 * kPi * 1000.0 * i / rate));
    auto r = mg::blind::cutExcerpt(b);
    expect(r.ok(), "G7 cut ok");
    if (!r.ok()) return;
    const auto& s = r->audio.samples;
    const std::string tag = "G7 " + std::to_string(rate) + " Hz";
    const double first = std::fabs(s[0]);
    logv(tag + " (a) |first sample|", first);
    logv(tag + " fade-in frames", static_cast<double>(r->fadeInFrames));
    expect(first <= 1e-3, tag + " (a)");
    const std::size_t blk = static_cast<std::size_t>(rate) / 1000;
    auto env = [&](std::size_t k) {
        double m = 0;
        for (std::size_t i = k * blk; i < (k + 1) * blk; ++i) m = std::max(m, static_cast<double>(std::fabs(s[2 * i])));
        return m;
    };
    double steady = 0;
    for (std::size_t k = 100; k < 110; ++k) steady = std::max(steady, env(k));
    bool mono = true;
    for (std::size_t k = 1; k < 16; ++k) {  // first 15 ms plus one block
        logv(tag + " (b) env block " + std::to_string(k - 1), env(k - 1) / steady);
        if (env(k) < env(k - 1)) mono = false;
    }
    const double at16 = env(15) / steady;
    logv(tag + " (b) env at 16 ms / steady", at16);
    expect(mono, tag + " (b) monotonic envelope");
    expect(at16 >= 0.95, tag + " (b) >= 0.95 of steady state by 16 ms");
    auto maxStep = [&](std::size_t from, std::size_t to) {
        double m = 0;
        for (std::size_t i = from + 1; i < to; ++i) m = std::max(m, static_cast<double>(std::fabs(s[2 * i] - s[2 * i - 2])));
        return m;
    };
    const double fadeStep = maxStep(0, 15 * blk), steadyStep = maxStep(100 * blk, 110 * blk);
    logv(tag + " (c) max step first 15 ms", fadeStep);
    logv(tag + " (c) max step steady", steadyStep);
    expect(fadeStep <= steadyStep, tag + " (c) no step larger than steady state");
}

}  // namespace

MG_TEST_MAIN(blind_listening_ext_check) {
    lengthAndFades();
    loudnessAndSilence();
    fadeInG7(44100);
    fadeInG7(48000);
    if (g_failures) {
        std::cerr << "blind_listening_ext_check: " << g_failures << " failure(s)\n";
        return 1;
    }
    std::cout << "blind_listening_ext_check: OK\n";
    return 0;
}
