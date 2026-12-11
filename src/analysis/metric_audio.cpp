// MG-269 audio preview descriptors: level, peak, clipping, crest factor, silence, transient density and
// spectral centroid of a 16-bit PCM preview rendered offline with the project's own original oscillator
// instrument set (export/audio.cpp, "midigenesis-osc-v1"). These are measurements of the render - instrument
// timbre, panning, gain and limiter included - not statements about the composition, perceived loudness
// (no K-weighting or gating, cf. ITU-R BS.1770), perceived brightness or quality. Concepts: Peeters et al.
// 2011 (Timbre Toolbox: spectral centroid, energy envelope), Bello et al. 2005 (energy-based onset detection),
// Harris 1978 (Hann window). Independent implementation, own radix-2 FFT; Qt-free, no network, no samples.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>

#include "metric_families.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr std::size_t kBlock = 1024;                // spectral block (frames)
const double kSilent = std::pow(10.0, -60.0 / 20);  // window RMS below this is silent
const double kOnsetFloor = std::pow(10.0, -40.0 / 20);
constexpr double kOnsetRise = 2.0;                  // +6 dB over the previous window
constexpr int kRefractory = 5;                      // windows (50 ms)
const char* kNotComposition = "describes the preview audio (timbre, mix, limiter), not the composition";

MetricSpec audioSpec(std::string id, std::string formula, std::string units, std::string direction, double lo, double hi, std::string confidence,
                     std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::Arrangement;
    s.family = "audio";
    s.version = 1;
    s.baseline = false;
    s.kind = MetricKind::Descriptor;
    s.formula = std::move(formula);
    s.units = std::move(units);
    s.direction = std::move(direction);
    s.targetLow = lo;
    s.targetHigh = hi;
    s.scope = std::string("song preview render (16-bit PCM, 22050 Hz stereo, instrument set ") + audio::kInstrumentSetId +
              "; mono = mean of channels); describes timbre and mix, not the composition";
    s.confidence = std::move(confidence);
    s.unknownWhen = std::move(unknownWhen);
    s.overlap = std::move(overlap);
    s.fixture = "tests/unit/test_metric_audio.cpp analytic PCM (sine, half silence, full-scale square, click train) and timbre-vs-composition fixtures; reference fixture previews; oracle tests/oracles/metric_family_oracle.py";
    return s;
}
double dbOf(double x) { return 20.0 * std::log10(x); }
std::string fmt(double v) {
    char b[48];
    std::snprintf(b, sizeof b, "%.3f", v);
    return b;
}

void fftInPlace(std::vector<std::complex<double>>& a) {
    const std::size_t n = a.size();
    for (std::size_t i = 1, j = 0; i < n; ++i) {
        std::size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j |= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (std::size_t size = 2; size <= n; size *= 2) {
        const std::size_t half = size / 2;
        std::vector<std::complex<double>> tw(half);
        for (std::size_t k = 0; k < half; ++k)
            tw[k] = {std::cos(-2.0 * kPi * double(k) / double(size)), std::sin(-2.0 * kPi * double(k) / double(size))};
        for (std::size_t start = 0; start < n; start += size)
            for (std::size_t k = 0; k < half; ++k) {
                auto u = a[start + k];
                auto v = a[start + k + half] * tw[k];
                a[start + k] = u + v;
                a[start + k + half] = u - v;
            }
    }
}

std::vector<MetricValue> allUnknown(const std::string& why) {
    std::vector<MetricValue> out;
    for (const auto& s : detail::audioSpecs()) out.push_back(detail::unknownValue(s, why));
    return out;
}
}  // namespace

namespace detail {

std::vector<MetricSpec> audioSpecs() {
    const std::string sil = "; silent clip (every 10 ms window below -60 dBFS)";
    const std::string inv = "invalid or empty PCM (channels not 1/2, rate outside 8000..192000, no frames) or failed preview render";
    const std::string conf = "min(1, seconds / 10)";
    return {
        audioSpec("audio.rms_dbfs", "20 log10(sqrt(mean of mono^2)), samples = int16 / 32768; normalized = (raw + 60) / 60", "dBFS (digital full scale, not loudness)",
                  "higher average signal level of the preview", 0.5, 0.9, conf, inv + sil, "shared-input: audio.crest_factor_db"),
        audioSpec("audio.peak_dbfs", "20 log10(max |sample| over every channel sample); -120 for digital zero; normalized = (raw + 60) / 60", "dBFS (sample peak, not true peak)",
                  "higher sample peak of the preview", 0.8, 1.0, conf, inv, "shared-input: audio.clipping_ratio, audio.crest_factor_db"),
        audioSpec("audio.clipping_ratio", "samples (all channels) with |int16| >= 32767 / all samples; normalized = min(1, 100 x raw)", "ratio 0..1",
                  "more samples at digital full scale", 0.0, 0.01, conf, inv, "shared-input: audio.peak_dbfs"),
        audioSpec("audio.crest_factor_db", "20 log10(max |mono| / RMS(mono)); normalized = raw / 20", "dB",
                  "peakier signal relative to its average level", 0.3, 0.9, conf, inv + sil, "shared-input: audio.rms_dbfs, audio.peak_dbfs"),
        audioSpec("audio.silence_fraction", "consecutive windows of floor(rate / 100) mono frames (shorter last window included); silent if window RMS < -60 dBFS; silent / all windows",
                  "ratio 0..1", "more of the preview is (near) digital silence", 0.0, 0.3, conf, inv, "independent"),
        audioSpec("audio.transient_density",
                  "10 ms window RMS e_k; transient at k if e_k >= -40 dBFS, e_k >= 2 e_(k-1) (e_(-1) = 0) and k - previous transient >= 5 windows; raw = transients / seconds; normalized = min(1, raw / 10)",
                  "transients per second", "more energy onsets per second in the render (slow-attack instruments add none)", 0.1, 0.6, conf, inv + sil,
                  "shared-input: audio.silence_fraction"),
        audioSpec("audio.spectral_centroid_hz",
                  "non-overlapping 1024-frame mono blocks with unwindowed RMS >= -60 dBFS; periodic Hann window 0.5 - 0.5 cos(2 pi n / 1024); |X_k|, k = 0..512, f_k = k rate / 1024; block centroid = sum f_k |X_k| / sum |X_k|; raw = mean over blocks; normalized = raw / (rate / 2)",
                  "Hz", "spectral energy weighted towards higher frequencies (physical statistic, not perceived brightness; aliasing of the naive oscillators included)", 0.05, 0.4,
                  "min(1, blocks / 20)", inv + sil + "; no full 1024-frame block at or above -60 dBFS", "independent"),
    };
}

std::vector<MetricValue> computeAudioMetrics(const Composition& c) {
    if (core::guardMetricFamily("audio")) return {};  // MG-1146: a denied family is never computed in a GEN tool call
    return computeAudioPreviewDescriptors(c);
}

}  // namespace detail

audio::RenderOptions audioPreviewOptions() {
    audio::RenderOptions o;
    o.sampleRate = kAudioPreviewRate;
    o.tailSeconds = 1.0;
    o.masterGain = 0.25;
    o.limiter = true;
    o.maxSeconds = kAudioPreviewMaxSeconds;
    o.respectMute = true;
    return o;
}

PcmClip pcmFromBuffer(const audio::Buffer& b) {
    PcmClip p;
    p.sampleRate = b.sampleRate;
    p.channels = b.channels;
    p.samples.reserve(b.samples.size());
    for (float s : b.samples) {
        double x = std::clamp(double(s), -1.0, 1.0);
        p.samples.push_back(static_cast<std::int16_t>(std::lround(x * 32767.0)));
    }
    return p;
}

Result<PcmClip> previewPcm(const Composition& c) {
    auto r = audio::render(c, audioPreviewOptions());
    if (!r.ok()) return r.error();
    return pcmFromBuffer(r.value());
}

Result<PcmClip> decodePcm16Wav(const std::vector<std::uint8_t>& d) {
    using R = Result<PcmClip>;
    auto u32 = [&](std::size_t p) { return std::uint32_t(d[p]) | (std::uint32_t(d[p + 1]) << 8) | (std::uint32_t(d[p + 2]) << 16) | (std::uint32_t(d[p + 3]) << 24); };
    auto u16 = [&](std::size_t p) { return static_cast<std::uint16_t>(d[p] | (d[p + 1] << 8)); };
    if (d.size() < 12 || std::memcmp(d.data(), "RIFF", 4) || std::memcmp(d.data() + 8, "WAVE", 4)) return R::fail("wav.bad_header", "not a RIFF/WAVE file");
    std::size_t p = 12;
    PcmClip clip;
    bool fmt = false;
    while (p + 8 <= d.size()) {
        std::uint32_t len = u32(p + 4);
        if (len > d.size() - p - 8) return R::fail("wav.truncated", "chunk exceeds file size");
        if (!std::memcmp(d.data() + p, "fmt ", 4)) {
            if (len < 16 || u16(p + 8) != 1 || u16(p + 22) != 16) return R::fail("wav.unsupported", "only 16-bit PCM is supported");
            clip.channels = u16(p + 10);
            clip.sampleRate = static_cast<int>(u32(p + 12));
            fmt = true;
        } else if (!std::memcmp(d.data() + p, "data", 4)) {
            if (!fmt || clip.channels == 0) return R::fail("wav.bad_order", "data before fmt");
            clip.samples.resize(len / 2);
            for (std::size_t i = 0; i < clip.samples.size(); ++i) clip.samples[i] = static_cast<std::int16_t>(u16(p + 8 + 2 * i));
            return clip;
        }
        p += 8 + len + (len & 1u);
    }
    return R::fail("wav.no_data", "no data chunk");
}

std::vector<MetricValue> computeAudioDescriptors(const PcmClip& clip) {
    const auto specs = detail::audioSpecs();
    if (clip.channels != 1 && clip.channels != 2) return allUnknown("PCM must have 1 or 2 channels");
    if (clip.sampleRate < 8000 || clip.sampleRate > 192000) return allUnknown("sample rate outside 8000..192000 Hz");
    if (clip.samples.empty() || clip.samples.size() % static_cast<std::size_t>(clip.channels)) return allUnknown("no frames, or samples not a whole number of frames");
    const std::size_t n = clip.frames();
    const double rate = clip.sampleRate;
    std::vector<double> mono(n);
    for (std::size_t i = 0; i < n; ++i)
        mono[i] = clip.channels == 1 ? clip.samples[i] / 32768.0 : (clip.samples[2 * i] / 32768.0 + clip.samples[2 * i + 1] / 32768.0) / 2;
    const double seconds = double(n) / rate;
    const double conf = detail::confidenceFor(n, 10.0 * rate);
    int peakInt = 0;
    std::size_t clipped = 0;
    for (std::int16_t s : clip.samples) {
        int a = std::abs(int(s));
        peakInt = std::max(peakInt, a);
        if (a >= 32767) ++clipped;
    }
    const double peak = peakInt / 32768.0;
    const double peakDb = peakInt > 0 ? dbOf(peak) : -120.0;
    const double clipRatio = double(clipped) / double(clip.samples.size());

    const std::size_t w = static_cast<std::size_t>(clip.sampleRate / 100);
    std::vector<double> env;
    for (std::size_t s0 = 0; s0 < n; s0 += w) {
        std::size_t len = std::min(w, n - s0);
        double e = 0;
        for (std::size_t i = 0; i < len; ++i) e += mono[s0 + i] * mono[s0 + i];
        env.push_back(std::sqrt(e / double(len)));
    }
    std::size_t silent = 0;
    for (double e : env) if (e < kSilent) ++silent;
    const double silence = double(silent) / double(env.size());

    std::vector<MetricValue> out;
    out.reserve(7);
    const bool allSilent = silent == env.size();
    const std::string silentWhy = "silent clip: every 10 ms window below -60 dBFS, no signal to describe";
    // 0 rms, 3 crest, 5 transients, 6 centroid need signal
    double rms = 0, maxMono = 0;
    for (double x : mono) { rms += x * x; maxMono = std::max(maxMono, std::abs(x)); }
    rms = std::sqrt(rms / double(n));
    if (allSilent) out.push_back(detail::unknownValue(specs[0], silentWhy));
    else {
        double r = dbOf(rms);
        out.push_back(detail::knownValue(specs[0], r, (r + 60) / 60, conf, "RMS " + fmt(r) + " dBFS over " + fmt(seconds) + " s"));
    }
    out.push_back(detail::knownValue(specs[1], peakDb, (peakDb + 60) / 60, conf, "sample peak " + fmt(peakDb) + " dBFS"));
    out.push_back(detail::knownValue(specs[2], clipRatio, std::min(1.0, 100 * clipRatio), conf,
                                     std::to_string(clipped) + " of " + std::to_string(clip.samples.size()) + " samples at full scale"));
    if (allSilent) out.push_back(detail::unknownValue(specs[3], silentWhy));
    else {
        double cr = dbOf(maxMono / rms);
        out.push_back(detail::knownValue(specs[3], cr, cr / 20, conf, "crest factor " + fmt(cr) + " dB"));
    }
    out.push_back(detail::knownValue(specs[4], silence, silence, conf, std::to_string(silent) + " of " + std::to_string(env.size()) + " 10 ms windows below -60 dBFS"));
    if (allSilent) out.push_back(detail::unknownValue(specs[5], silentWhy));
    else {
        int count = 0;
        long long last = -1;
        double prev = 0.0;
        for (std::size_t k = 0; k < env.size(); ++k) {
            if (env[k] >= kOnsetFloor && env[k] >= kOnsetRise * prev && (last < 0 || static_cast<long long>(k) - last >= kRefractory)) {
                ++count;
                last = static_cast<long long>(k);
            }
            prev = env[k];
        }
        double d = count / seconds;
        out.push_back(detail::knownValue(specs[5], d, std::min(1.0, d / 10), conf, std::to_string(count) + " energy onsets in " + fmt(seconds) + " s"));
    }
    if (allSilent) out.push_back(detail::unknownValue(specs[6], silentWhy));
    else {
        std::vector<double> win(kBlock);
        for (std::size_t j = 0; j < kBlock; ++j) win[j] = 0.5 - 0.5 * std::cos(2 * kPi * double(j) / double(kBlock));
        std::vector<std::complex<double>> buf(kBlock);
        double sumCent = 0;
        std::size_t blocks = 0;
        for (std::size_t b = 0; b + 1 <= n / kBlock; ++b) {
            const double* blk = mono.data() + b * kBlock;
            double e = 0;
            for (std::size_t j = 0; j < kBlock; ++j) e += blk[j] * blk[j];
            if (std::sqrt(e / double(kBlock)) < kSilent) continue;
            for (std::size_t j = 0; j < kBlock; ++j) buf[j] = {blk[j] * win[j], 0.0};
            fftInPlace(buf);
            double num = 0, den = 0;
            for (std::size_t k = 0; k <= kBlock / 2; ++k) {
                double m = std::abs(buf[k]);
                num += double(k) * rate / double(kBlock) * m;
                den += m;
            }
            if (den > 0) { sumCent += num / den; ++blocks; }
        }
        if (blocks == 0) out.push_back(detail::unknownValue(specs[6], "no full 1024-frame block at or above -60 dBFS"));
        else {
            double cen = sumCent / double(blocks);
            out.push_back(detail::knownValue(specs[6], cen, cen / (rate / 2), detail::confidenceFor(blocks, 20.0),
                                             "spectral centroid " + fmt(cen) + " Hz over " + std::to_string(blocks) + " blocks"));
        }
    }
    return out;
}

std::vector<MetricValue> computeAudioPreviewDescriptors(const Composition& c) {
    const std::string suffix = std::string("; render of instrument set ") + audio::kInstrumentSetId + ", " + kNotComposition;
    auto pcm = previewPcm(c);
    if (!pcm.ok()) {
        auto out = allUnknown("preview render failed (" + pcm.error().code + ": " + pcm.error().message + ")");
        for (auto& v : out) v.explanation += suffix;
        return out;
    }
    auto out = computeAudioDescriptors(pcm.value());
    for (auto& v : out) v.explanation += suffix;
    return out;
}

}  // namespace mg::analysis
