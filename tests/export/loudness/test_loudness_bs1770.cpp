// MG-1140 S2: BS.1770-5 integrated loudness, b5 section 13 tests 16-22 on planted buffers (no renderer).
// Tests 16, 17, 18 and the tone pair of 22 are mechanical checks that the code implements the algorithm (BS.1770-5
// p. 7: not suitable for the subjective loudness of pure tones); no listening claim.
//   loudness_bs1770_check
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#include "midigenesis/export/audio.h"
#include "midigenesis/export/loudness_bs1770.h"
#include "mg_test_main.h"

namespace {

namespace B = mg::audio::bs1770;
constexpr double kPi = 3.14159265358979323846;
constexpr int kRate = 44100;
int g_failures = 0;

void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}
void near(double got, double want, double tol, const std::string& what) {
    char buf[200];
    std::snprintf(buf, sizeof buf, "%s: got %.17g want %.17g (tol %g)", what.c_str(), got, want, tol);
    std::cout << buf << "\n";
    if (!(std::fabs(got - want) <= tol)) {
        ++g_failures;
        std::cerr << "FAIL: " << buf << "\n";
    }
}

// Stereo, in phase, peak `dbfs` per channel, `seconds` long, appended to v.
void tone(std::vector<float>& v, double hz, double dbfs, double seconds, int rate = kRate) {
    const double a = std::pow(10.0, dbfs / 20.0);
    const auto n = static_cast<std::size_t>(std::llround(seconds * rate));
    for (std::size_t i = 0; i < n; ++i) {
        const auto s = static_cast<float>(a * std::sin(2.0 * kPi * hz * static_cast<double>(i) / rate));
        v.push_back(s);
        v.push_back(s);
    }
}
void silence(std::vector<float>& v, double seconds) { v.insert(v.end(), 2 * static_cast<std::size_t>(seconds * kRate), 0.0f); }

// After the product 16-bit encode (export/audio encodeWav16), decoded as sample / 32768.0.
B::Loudness viaPcm16(const std::vector<float>& v) {
    mg::audio::Buffer b;
    b.sampleRate = kRate;
    b.channels = 2;
    b.samples = v;
    const auto wav = mg::audio::encodeWav16(b);
    std::vector<std::int16_t> pcm((wav.size() - 44) / 2);
    for (std::size_t i = 0; i < pcm.size(); ++i)
        pcm[i] = static_cast<std::int16_t>(static_cast<std::uint16_t>(wav[44 + 2 * i] | (wav[45 + 2 * i] << 8)));
    return B::integratedLoudnessPcm16(pcm.data(), pcm.size() / 2, 2, kRate);
}

void coefficients() {
    // Test 20: 44.1 kHz rows of b5 section 5.3 to 1e-12; 48 kHz BS.1770-5 Tables 1-2 to the 14 printed places.
    const auto k44 = B::kWeighting(44100);
    near(k44.shelf.b0, 1.53084123005035, 1e-12, "44.1k shelf b0");
    near(k44.shelf.b1, -2.65097999515473, 1e-12, "44.1k shelf b1");
    near(k44.shelf.b2, 1.16907907992159, 1e-12, "44.1k shelf b2");
    near(k44.shelf.a1, -1.66365511325602, 1e-12, "44.1k shelf a1");
    near(k44.shelf.a2, 0.71259542807323, 1e-12, "44.1k shelf a2");
    near(k44.highpass.b0, 1.0, 0, "44.1k hp b0");
    near(k44.highpass.b1, -2.0, 0, "44.1k hp b1");
    near(k44.highpass.b2, 1.0, 0, "44.1k hp b2");
    near(k44.highpass.a1, -1.98916967362980, 1e-12, "44.1k hp a1");
    near(k44.highpass.a2, 0.98919903578704, 1e-12, "44.1k hp a2");
    const double printed = 0.5e-14 + 1e-16;  // half a unit in the 14th printed place
    const auto k48 = B::kWeighting(48000);
    near(k48.shelf.b0, 1.53512485958697, printed, "48k shelf b0 (Table 1)");
    near(k48.shelf.b1, -2.69169618940638, printed, "48k shelf b1 (Table 1)");
    near(k48.shelf.b2, 1.19839281085285, printed, "48k shelf b2 (Table 1)");
    near(k48.shelf.a1, -1.69065929318241, printed, "48k shelf a1 (Table 1)");
    near(k48.shelf.a2, 0.73248077421585, printed, "48k shelf a2 (Table 1)");
    near(k48.highpass.a1, -1.99004745483398, printed, "48k hp a1 (Table 2)");
    near(k48.highpass.a2, 0.99007225036621, printed, "48k hp a2 (Table 2)");
}

void tones() {
    // Test 16: 1 kHz, -23 dBFS peak per channel, in phase, 20 s: -23.0 +/- 0.1 (float and after the 16-bit encode).
    std::vector<float> t16;
    tone(t16, 1000.0, -23.0, 20.0);
    auto f = B::integratedLoudness(t16, 2, kRate);
    expect(f.lufs.has_value(), "test 16 float defined");
    if (f.lufs) near(*f.lufs, -23.0, 0.1, "test 16 float LUFS");
    auto p = viaPcm16(t16);
    expect(p.lufs.has_value(), "test 16 pcm16 defined");
    if (p.lufs) near(*p.lufs, -23.0, 0.1, "test 16 pcm16 LUFS");

    // Test 17: tone 20 s then 20 s digital silence: -23.0 +/- 0.1, 397 blocks, 200 kept.
    std::vector<float> t17 = t16;
    silence(t17, 20.0);
    auto r17 = B::integratedLoudness(t17, 2, kRate);
    expect(r17.lufs.has_value(), "test 17 defined");
    if (r17.lufs) near(*r17.lufs, -23.0, 0.1, "test 17 LUFS (absolute gate)");
    near(static_cast<double>(r17.blocksTotal), 397, 0, "test 17 blocks total");
    near(static_cast<double>(r17.blocksKept), 200, 0, "test 17 blocks kept");

    // Test 18: tone 20 s then 20 s at -40 dBFS: -23.0 +/- 0.1 (relative gate; about -25.9 without it).
    std::vector<float> t18 = t16;
    tone(t18, 1000.0, -40.0, 20.0);
    auto r18 = B::integratedLoudness(t18, 2, kRate);
    expect(r18.lufs.has_value(), "test 18 defined");
    if (r18.lufs) near(*r18.lufs, -23.0, 0.1, "test 18 LUFS (relative gate)");
    near(static_cast<double>(r18.blocksTotal), 397, 0, "test 18 blocks total");
    near(static_cast<double>(r18.blocksKept), 200, 0, "test 18 blocks kept");

    // Test 19: a 45 s excerpt (1,984,500 frames) has 447 blocks.
    std::vector<float> t19;
    tone(t19, 440.0, -20.0, 45.0);
    expect(t19.size() == 2u * 1984500u, "45 s = 1,984,500 frames");
    near(static_cast<double>(B::integratedLoudness(t19, 2, kRate).blocksTotal), 447, 0, "test 19 blocks total");

    // Test 21: silence is undefined, and its pair is flagged with no difference.
    std::vector<float> t21;
    silence(t21, 45.0);
    auto r21 = B::integratedLoudness(t21, 2, kRate);
    expect(!r21.lufs.has_value(), "test 21 silence undefined");
    near(static_cast<double>(r21.blocksKept), 0, 0, "test 21 no block kept");
    auto pu = B::pairLoudness(r21.lufs, -23.0);
    expect(pu.flag && !pu.diffLu, "test 21 undefined side flags the pair, diff null");
    expect(!B::integratedLoudness(std::vector<float>(2 * 1000, 0.1f), 2, kRate).lufs, "shorter than a block: none");

    // Test 22: flags at 1.01 / 1.00 / 0.99 LU on planted key values; equal-RMS 60 Hz vs 2 kHz pair is flagged.
    expect(B::pairLoudness(-23.00, -24.01).flag, "test 22 1.01 flagged");
    expect(!B::pairLoudness(-23.00, -24.00).flag, "test 22 1.00 not flagged");
    expect(!B::pairLoudness(-23.00, -23.99).flag, "test 22 0.99 not flagged");
    expect(!B::pairLoudness(-22.99, -23.99).flag, "test 22 1.00 (binary-inexact) not flagged");
    std::vector<float> lo, hi;
    tone(lo, 60.0, -20.0, 45.0);
    tone(hi, 2000.0, -20.0, 45.0);  // equal peak, so equal RMS
    auto l60 = B::integratedLoudness(lo, 2, kRate), l2k = B::integratedLoudness(hi, 2, kRate);
    expect(l60.lufs && l2k.lufs, "test 22 tones defined");
    if (l60.lufs && l2k.lufs) {
        auto pr = B::pairLoudness(*l60.lufs, *l2k.lufs);
        near(*pr.diffLu, 1.5, 10.0, "test 22 60 Hz vs 2 kHz difference (logged)");
        expect(pr.flag && *pr.diffLu > 1.0, "test 22 60 Hz vs 2 kHz pair flagged");
    }

    // Mono input and a bad rate.
    std::vector<float> mono;
    for (std::size_t i = 0; i < t16.size(); i += 2) mono.push_back(t16[i]);
    auto m = B::integratedLoudness(mono, 1, kRate);
    if (m.lufs) near(*m.lufs, -26.01, 0.1, "mono tone is 3 dB lower");
    expect(!B::integratedLoudness(t16, 2, 44101).lufs, "rate not a multiple of 10 refused (none)");
}

}  // namespace

MG_TEST_MAIN(loudness_bs1770_check) {
    coefficients();
    tones();
    if (g_failures) {
        std::cerr << "loudness_bs1770_check: " << g_failures << " failure(s)\n";
        return 1;
    }
    std::cout << "loudness_bs1770_check: OK\n";
    return 0;
}
