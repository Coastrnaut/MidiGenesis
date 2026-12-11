// MG-1140: ITU-R BS.1770-5 Annex 1 integrated loudness (see loudness_bs1770.h).
#include "midigenesis/export/loudness_bs1770.h"

#include <cmath>

namespace mg::audio::bs1770 {

namespace {

constexpr double kPi = 3.14159265358979323846;

struct State {
    double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    double step(const Biquad& f, double x) {
        const double y = f.b0 * x + f.b1 * x1 + f.b2 * x2 - f.a1 * y1 - f.a2 * y2;
        x2 = x1;
        x1 = x;
        y2 = y1;
        y1 = y;
        return y;
    }
};

template <class Sample, class Decode>
Loudness measure(const Sample* in, std::size_t frames, int channels, int sampleRate, Decode decode) {
    Loudness out;
    if (!in || channels < 1 || channels > 2 || sampleRate <= 0 || sampleRate % 10 != 0) return out;
    const std::size_t step = static_cast<std::size_t>(sampleRate / 10);  // 100 ms
    const std::size_t len = 4 * step;                                     // 400 ms
    if (frames < len) return out;
    out.blocksTotal = (frames - len) / step + 1;
    const KWeighting k = kWeighting(sampleRate);
    // Sum of squared K-weighted samples per 100 ms segment, channel-summed (G = 1.0 each).
    const std::size_t segments = out.blocksTotal + 3;
    std::vector<double> seg(segments, 0.0);
    State st[2][2];
    const std::size_t used = segments * step;  // frames past the last whole block are not needed
    for (std::size_t f = 0; f < used; ++f) {
        double e = 0.0;
        for (int c = 0; c < channels; ++c) {
            const double x = decode(in[f * static_cast<std::size_t>(channels) + static_cast<std::size_t>(c)]);
            const double y = st[c][1].step(k.highpass, st[c][0].step(k.shelf, x));
            e += y * y;
        }
        seg[f / step] += e;
    }
    std::vector<double> energy(out.blocksTotal);  // G_L z_L + G_R z_R per block
    for (std::size_t j = 0; j < out.blocksTotal; ++j)
        energy[j] = (seg[j] + seg[j + 1] + seg[j + 2] + seg[j + 3]) / static_cast<double>(len);
    auto loud = [](double e) { return -0.691 + 10.0 * std::log10(e); };
    double sumAbs = 0.0;
    std::size_t nAbs = 0;
    for (double e : energy)
        if (e > 0.0 && loud(e) > -70.0) {
            sumAbs += e;
            ++nAbs;
        }
    if (nAbs == 0) return out;
    const double gammaR = loud(sumAbs / static_cast<double>(nAbs)) - 10.0;
    double sumRel = 0.0;
    for (double e : energy)
        if (e > 0.0) {
            const double l = loud(e);
            if (l > -70.0 && l > gammaR) {
                sumRel += e;
                ++out.blocksKept;
            }
        }
    if (out.blocksKept == 0) return out;
    out.lufs = loud(sumRel / static_cast<double>(out.blocksKept));
    return out;
}

}  // namespace

KWeighting kWeighting(double fs) {
    KWeighting w;
    {
        const double K = std::tan(kPi * kShelfF0 / fs);
        const double Vh = std::pow(10.0, kShelfGainDb / 20.0);
        const double Vb = std::pow(Vh, kShelfVbExponent);
        const double a0 = 1.0 + K / kShelfQ + K * K;
        w.shelf.b0 = (Vh + Vb * K / kShelfQ + K * K) / a0;
        w.shelf.b1 = 2.0 * (K * K - Vh) / a0;
        w.shelf.b2 = (Vh - Vb * K / kShelfQ + K * K) / a0;
        w.shelf.a1 = 2.0 * (K * K - 1.0) / a0;
        w.shelf.a2 = (1.0 - K / kShelfQ + K * K) / a0;
    }
    {
        const double K = std::tan(kPi * kHighpassF0 / fs);
        const double a0 = 1.0 + K / kHighpassQ + K * K;
        w.highpass.b0 = 1.0;
        w.highpass.b1 = -2.0;
        w.highpass.b2 = 1.0;
        w.highpass.a1 = 2.0 * (K * K - 1.0) / a0;
        w.highpass.a2 = (1.0 - K / kHighpassQ + K * K) / a0;
    }
    return w;
}

Loudness integratedLoudness(const float* interleaved, std::size_t frames, int channels, int sampleRate) {
    return measure(interleaved, frames, channels, sampleRate, [](float s) { return static_cast<double>(s); });
}

Loudness integratedLoudness(const std::vector<float>& interleaved, int channels, int sampleRate) {
    if (channels < 1) return {};
    return integratedLoudness(interleaved.data(), interleaved.size() / static_cast<std::size_t>(channels), channels,
                              sampleRate);
}

Loudness integratedLoudnessPcm16(const std::int16_t* interleaved, std::size_t frames, int channels, int sampleRate) {
    return measure(interleaved, frames, channels, sampleRate,
                   [](std::int16_t s) { return static_cast<double>(s) / 32768.0; });
}

PairLoudness pairLoudness(const std::optional<double>& a, const std::optional<double>& b, double thresholdLu) {
    PairLoudness p;
    if (!a || !b) {
        p.flag = true;
        return p;
    }
    // Compared at the key's 0.01 LU rounding, so the stored difference and the flag always agree.
    p.diffLu = std::round(std::fabs(*a - *b) * 100.0) / 100.0;
    p.flag = *p.diffLu > thresholdLu;
    return p;
}

}  // namespace mg::audio::bs1770
