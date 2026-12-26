// Original offline oscillator synthesizer, WAV I/O and descriptors.
#include "midigenesis/export/audio.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace mg::audio {

namespace {
constexpr double kTwoPi = 6.283185307179586;
double midiHz(int p) { return 440.0 * std::pow(2.0, (p - 69) / 12.0); }
enum class Wave { Sine, Triangle, Saw, Square };
struct Voice { Wave wave; double attack, decay, sustain, release; double harmonics; };
Voice voiceFor(int program) {
    if (program < 8) return {Wave::Triangle, 0.004, 0.6, 0.25, 0.25, 0.3};      // piano-like decay
    if (program < 16) return {Wave::Sine, 0.002, 0.4, 0.0, 0.2, 0.5};          // chromatic percussion
    if (program < 24) return {Wave::Square, 0.01, 0.05, 0.8, 0.08, 0.0};       // organ
    if (program < 32) return {Wave::Saw, 0.003, 0.5, 0.15, 0.2, 0.0};          // plucked guitar
    if (program < 40) return {Wave::Saw, 0.005, 0.2, 0.7, 0.08, 0.0};          // bass
    if (program < 56) return {Wave::Saw, 0.12, 0.3, 0.8, 0.4, 0.0};            // strings/ensemble
    if (program < 64) return {Wave::Saw, 0.04, 0.2, 0.75, 0.15, 0.0};          // brass
    if (program < 80) return {Wave::Square, 0.03, 0.2, 0.7, 0.12, 0.0};        // reed/pipe
    if (program < 88) return {Wave::Saw, 0.01, 0.15, 0.7, 0.1, 0.0};           // lead
    if (program < 96) return {Wave::Triangle, 0.4, 0.5, 0.8, 0.8, 0.0};        // pad
    return {Wave::Sine, 0.02, 0.3, 0.6, 0.3, 0.0};
}
double osc(Wave w, double phase) {
    double x = phase - std::floor(phase);
    switch (w) {
        case Wave::Sine: return std::sin(kTwoPi * x);
        case Wave::Triangle: return 4.0 * std::abs(x - 0.5) - 1.0;
        case Wave::Saw: return 2.0 * x - 1.0;
        case Wave::Square: return x < 0.5 ? 0.8 : -0.8;
    }
    return 0.0;
}
double envelope(const Voice& v, double t, double noteLen) {
    if (t < 0) return 0;
    double level;
    if (t < v.attack) level = t / v.attack;
    else if (t < v.attack + v.decay) level = 1.0 - (1.0 - v.sustain) * (t - v.attack) / v.decay;
    else level = v.sustain;
    if (v.sustain <= 0.0 && t >= v.attack + v.decay) level = 0.0;
    if (t > noteLen) {
        double rel = (t - noteLen) / std::max(1e-4, v.release);
        if (rel >= 1.0) return 0.0;
        double atRelease = envelope({v.wave, v.attack, v.decay, v.sustain, v.release, v.harmonics}, std::min(noteLen, t), noteLen + 1e9);
        return atRelease * (1.0 - rel);
    }
    return level;
}
std::uint32_t lcg(std::uint32_t& s) { s = s * 1664525u + 1013904223u; return s; }
}  // namespace

Result<std::size_t> renderFrames(const Composition& c, const RenderOptions& opt) {
    using R = Result<std::size_t>;
    if (opt.sampleRate < 8000 || opt.sampleRate > 192000) return R::fail("audio.bad_rate", "sample rate must be 8000..192000");
    double endSec = c.timeMap.tickToSeconds(c.endTick()) + opt.tailSeconds;
    if (endSec > opt.maxSeconds)  // MG-1607: the value and the limit
        return R::fail("audio.too_long", "render lasts " + std::to_string(static_cast<long long>(std::ceil(endSec))) + " seconds, limit " +
                                             std::to_string(static_cast<long long>(opt.maxSeconds)) + " seconds");
    return static_cast<std::size_t>(std::ceil(endSec * opt.sampleRate));
}

// MG-519: frames [first, first + count) of the whole render, sample-identical to the same frames of render(): every
// note contributes to a sample from its own start (a pure function of the absolute sample index), tracks and notes
// are summed in the same order, and the limiter is applied per sample.
Result<Buffer> renderRegion(const Composition& c, const RenderOptions& opt, std::size_t first, std::size_t count) {
    auto totalFrames = renderFrames(c, opt);
    if (!totalFrames) return totalFrames.error();
    const std::size_t frames = totalFrames.value();
    first = std::min(first, frames);
    const std::size_t last = count == kToEnd ? frames : std::min(frames, first + count);
    Buffer b;
    b.sampleRate = opt.sampleRate;
    b.channels = 2;
    b.samples.assign((last - first) * 2, 0.0f);
    bool anySolo = std::any_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return t.solo; });
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        if (opt.respectMute && (t.muted || (anySolo && !t.solo))) continue;
        double pan = c.tracks.size() > 1 ? -0.6 + 1.2 * double(ti) / double(c.tracks.size() - 1) : 0.0;
        double gl = std::cos((pan + 1) * kTwoPi / 8), gr = std::sin((pan + 1) * kTwoPi / 8);
        bool drums = t.channel == kPercussionChannel || t.role == TrackRole::Drums;
        Voice v = voiceFor(t.program);
        for (const auto& n : t.notes) {
            double s0 = c.timeMap.tickToSeconds(n.start);
            double len = c.timeMap.tickToSeconds(n.end()) - s0;
            std::size_t start = static_cast<std::size_t>(std::llround(s0 * opt.sampleRate));
            double amp = opt.masterGain * n.velocity / 127.0;
            std::uint32_t noise = static_cast<std::uint32_t>(n.start * 31 + n.pitch * 7 + 12345);
            double total = drums ? 0.35 : len + v.release;
            std::size_t cnt = static_cast<std::size_t>(total * opt.sampleRate);
            if (start >= last || start + cnt <= first) continue;  // outside the region
            double hz = midiHz(n.pitch);
            // The drum noise generator is sequential: advance it over samples before the region.
            std::size_t i0 = first > start ? first - start : 0;
            if (drums)
                for (std::size_t i = 0; i < i0; ++i) lcg(noise);
            for (std::size_t i = i0; i < cnt && start + i < last; ++i) {
                double tt = double(i) / opt.sampleRate;
                double x;
                if (drums) {
                    double nz = double(lcg(noise) >> 8) / 8388608.0 - 1.0;
                    if (n.pitch == 35 || n.pitch == 36) x = std::sin(kTwoPi * (50.0 * tt + 60.0 * (1 - std::exp(-tt * 30)) / 30.0)) * std::exp(-tt * 9);
                    else if (n.pitch == 38 || n.pitch == 40 || n.pitch == 39) x = (0.6 * nz + 0.4 * std::sin(kTwoPi * 190 * tt)) * std::exp(-tt * 18);
                    else if (n.pitch >= 41 && n.pitch <= 50 && n.pitch != 42 && n.pitch != 44 && n.pitch != 46) x = std::sin(kTwoPi * hz * 0.5 * tt) * std::exp(-tt * 10);
                    else x = nz * std::exp(-tt * (n.pitch == 46 ? 8 : 35)) * 0.6;
                    double attack = std::min(1.0, tt / 0.0015);
                    x *= attack;
                } else {
                    x = osc(v.wave, hz * tt);
                    if (v.harmonics > 0) x = (1 - v.harmonics) * x + v.harmonics * std::sin(kTwoPi * hz * 2 * tt);
                    x *= envelope(v, tt, len);
                }
                const std::size_t o = start + i - first;
                b.samples[o * 2] += static_cast<float>(x * amp * gl);
                b.samples[o * 2 + 1] += static_cast<float>(x * amp * gr);
            }
        }
    }
    if (opt.limiter)
        for (auto& s : b.samples) s = static_cast<float>(0.98 * std::tanh(double(s)));
    return b;
}

Result<Buffer> render(const Composition& c, const RenderOptions& opt) { return renderRegion(c, opt, 0, kToEnd); }

std::vector<std::uint8_t> encodeWav16(const Buffer& b) {
    std::vector<std::uint8_t> out;
    auto put32 = [&](std::uint32_t v) { for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i))); };
    auto put16 = [&](std::uint16_t v) { out.push_back(static_cast<std::uint8_t>(v)); out.push_back(static_cast<std::uint8_t>(v >> 8)); };
    std::uint32_t dataBytes = static_cast<std::uint32_t>(b.samples.size() * 2);
    out.insert(out.end(), {'R', 'I', 'F', 'F'}); put32(36 + dataBytes);
    out.insert(out.end(), {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '}); put32(16);
    put16(1); put16(static_cast<std::uint16_t>(b.channels)); put32(static_cast<std::uint32_t>(b.sampleRate));
    put32(static_cast<std::uint32_t>(b.sampleRate * b.channels * 2)); put16(static_cast<std::uint16_t>(b.channels * 2)); put16(16);
    out.insert(out.end(), {'d', 'a', 't', 'a'}); put32(dataBytes);
    for (float s : b.samples) {
        double x = std::clamp(double(s), -1.0, 1.0);
        auto v = static_cast<std::int16_t>(std::lround(x * 32767.0));
        put16(static_cast<std::uint16_t>(v));
    }
    return out;
}

Result<WavInfo> parseWav(const std::vector<std::uint8_t>& d) {
    using R = Result<WavInfo>;
    auto u32 = [&](std::size_t p) { return std::uint32_t(d[p]) | (std::uint32_t(d[p + 1]) << 8) | (std::uint32_t(d[p + 2]) << 16) | (std::uint32_t(d[p + 3]) << 24); };
    auto u16 = [&](std::size_t p) { return static_cast<std::uint16_t>(d[p] | (d[p + 1] << 8)); };
    if (d.size() < 44 || std::memcmp(d.data(), "RIFF", 4) || std::memcmp(d.data() + 8, "WAVE", 4)) return R::fail("wav.bad_header", "not a RIFF/WAVE file");
    std::size_t p = 12;
    WavInfo info{0, 0, 0, 0, 0};
    bool fmt = false;
    while (p + 8 <= d.size()) {
        std::uint32_t len = u32(p + 4);
        if (len > d.size() - p - 8) return R::fail("wav.truncated", "chunk exceeds file size");
        if (!std::memcmp(d.data() + p, "fmt ", 4)) {
            if (len < 16 || u16(p + 8) != 1) return R::fail("wav.unsupported", "only PCM is supported");
            info.channels = u16(p + 10);
            info.sampleRate = static_cast<int>(u32(p + 12));
            info.bitsPerSample = u16(p + 22);
            fmt = true;
        } else if (!std::memcmp(d.data() + p, "data", 4)) {
            if (!fmt || info.channels == 0 || info.bitsPerSample == 0) return R::fail("wav.bad_order", "data before fmt");
            info.frames = len / (static_cast<std::size_t>(info.channels) * static_cast<std::size_t>(info.bitsPerSample / 8));
            info.seconds = double(info.frames) / info.sampleRate;
            return info;
        }
        p += 8 + len + (len & 1u);
    }
    return R::fail("wav.no_data", "no data chunk");
}

Descriptors describe(const Buffer& b) {
    Descriptors d;
    std::size_t frames = b.frames();
    if (frames == 0) return d;
    std::vector<double> mono(frames);
    double peak = 0, sq = 0;
    const std::size_t ch = b.channels > 0 ? static_cast<std::size_t>(b.channels) : 1;  // mono or interleaved stereo
    for (std::size_t i = 0; i < frames; ++i) {
        double l = b.samples[i * ch], r = ch > 1 ? b.samples[i * ch + 1] : l;
        for (double x : {l, r}) { peak = std::max(peak, std::abs(x)); if (std::abs(x) >= 0.999) ++d.clippedSamples; }
        mono[i] = 0.5 * (l + r);
        sq += mono[i] * mono[i];
    }
    auto db = [](double v) { return v > 1e-6 ? 20.0 * std::log10(v) : -120.0; };
    d.peakDbfs = db(peak);
    d.rmsDbfs = db(std::sqrt(sq / double(frames)));
    std::size_t win = std::max<std::size_t>(1, static_cast<std::size_t>(b.sampleRate / 10));
    for (std::size_t s = 0; s < frames; s += win) {
        double e = 0; std::size_t n = std::min(win, frames - s);
        for (std::size_t i = 0; i < n; ++i) e += mono[s + i] * mono[s + i];
        d.loudnessDbfs.push_back(db(std::sqrt(e / double(n))));
    }
    std::size_t hop = std::max<std::size_t>(1, static_cast<std::size_t>(b.sampleRate / 200));  // 5 ms
    double prev = 0, globalMax = 0;
    std::vector<double> env;
    for (std::size_t s = 0; s + hop <= frames; s += hop) {
        double e = 0; for (std::size_t i = 0; i < hop; ++i) e += mono[s + i] * mono[s + i];
        env.push_back(std::sqrt(e / double(hop)));
        globalMax = std::max(globalMax, env.back());
    }
    double lastOnset = -1.0;
    for (std::size_t k = 0; k < env.size(); ++k) {
        double t = double(k * hop) / b.sampleRate;
        if (env[k] > globalMax * 0.05 && env[k] > prev * 1.8 + globalMax * 0.01 && (lastOnset < 0 || t - lastOnset > 0.06)) { d.onsetsSeconds.push_back(t); lastOnset = t; }
        prev = env[k];
    }
    return d;
}

}  // namespace mg::audio
