// MG-2313 (extends MG-092): per-track silent and clipped naming, and a labelled loudness-matched A/B.
//   ac01  backlog.r8_040.ac01: a five-track synthetic song (normal, no notes, velocity-0 notes, an overloaded chord,
//         muted) rendered without the limiter names the silent and clipped tracks; with the limiter nothing clips;
//         the song is not changed and the whole-song render repeats sample for sample.
//   ac02  backlog.r8_040.ac02: two renders 6 dB apart are matched within 0.1 dB by lowering the louder one only,
//         labels and gains are shown with the no-claim line; silent input, bad labels and format mismatches are refused.
// Synthetic fixtures only (the original oscillator set); no listening claim. Qt-free.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/export/audio_eval.h"

using namespace mg;
using namespace mg::audio;

namespace {

int g_failures = 0;
#define EXPECT(cond, what) do { if (!(cond)) { std::fprintf(stderr, "FAIL %s (%s:%d)\n", what, __FILE__, __LINE__); ++g_failures; } } while (0)

Track track(Composition& c, const std::string& name, int channel) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = TrackRole::Other;
    t.channel = channel;
    return t;
}

void beats(Composition& c, Track& t, std::vector<int> pitches, int velocity) {
    for (int q = 0; q < 8; ++q)
        for (int p : pitches) t.notes.push_back({c.allocateId(), q * 480, 480, p, velocity});
}

Composition song() {
    Composition c;
    Track keys = track(c, "Keys", 0), empty = track(c, "Empty", 1), ghost = track(c, "Ghost", 2), loud = track(c, "Loud", 3),
          muted = track(c, "Muted", 4);
    beats(c, keys, {60}, 80);
    beats(c, ghost, {64}, 0);
    beats(c, loud, {48, 52, 55, 60, 64, 67, 72, 76}, 127);
    beats(c, muted, {67}, 100);
    muted.muted = true;
    c.tracks = {keys, empty, ghost, loud, muted};
    return c;
}

int ac01() {
    const Composition c = song();
    RenderOptions hot;
    hot.limiter = false;
    hot.masterGain = 1.0;
    auto lines = trackRenderReport(c, hot);
    EXPECT(lines.ok() && lines.value().size() == 5, "one line per track");
    if (!lines.ok()) return 1;
    const std::vector<std::string> want = {"ok", "silent", "silent", "clipped", "muted"};
    for (std::size_t i = 0; i < want.size() && i < lines.value().size(); ++i)
        EXPECT(lines.value()[i].status == want[i], ("status of " + lines.value()[i].name).c_str());
    const auto text = trackRenderReportText(lines.value());
    for (const auto& l : text) std::printf("REPORT %s\n", l.c_str());
    EXPECT(text.back() == "silent: Empty, Ghost; clipped: Loud", "the summary names the silent and clipped tracks");
    EXPECT(text[1].rfind("Empty: silent (peak -120.0 dBFS", 0) == 0 && text[4] == "Muted: muted", "line wording");
    // With the limiter (default options) nothing clips.
    auto limited = trackRenderReport(c);
    EXPECT(limited.ok(), "report with the limiter");
    if (limited.ok())
        for (const auto& l : limited.value()) EXPECT(l.status != "clipped", "the limiter leaves no clipped track");
    // The song is not changed and the whole-song render repeats (render and describe untouched).
    const Composition again = song();
    EXPECT(c.tracks == again.tracks, "the report changes no track");
    auto r1 = render(c, hot), r2 = render(c, hot);
    EXPECT(r1.ok() && r2.ok() && r1.value().samples == r2.value().samples, "the whole-song render repeats");
    if (r1.ok()) std::printf("WHOLE peak %.1f dBFS, clipped %zu\n", describe(r1.value()).peakDbfs, describe(r1.value()).clippedSamples);
    if (g_failures) return 1;
    std::printf("mg2313_audio_eval_check ac01: OK\n");
    return 0;
}

Buffer keysAt(double gain) {
    Composition c = song();
    c.tracks.resize(1);
    RenderOptions o;
    o.masterGain = gain;
    o.limiter = false;
    return render(c, o).value();
}

int ac02() {
    const Buffer quiet = keysAt(0.25), loud = keysAt(0.5);
    auto ab = matchLoudnessAB(loud, "take 1", quiet, "take 2");
    EXPECT(ab.ok(), "the match succeeds");
    if (!ab.ok()) return 1;
    const LabelledAB& m = ab.value();
    for (const auto& l : m.text) std::printf("AB %s\n", l.c_str());
    EXPECT(std::fabs(m.a.rmsAfterDbfs - m.b.rmsAfterDbfs) < 0.1, "both sides at the same loudness within 0.1 dB");
    EXPECT(std::fabs(m.a.gainDb + 6.02) < 0.2 && m.b.gainDb == 0.0, "the louder side is lowered about 6 dB, the quieter one kept");
    EXPECT(m.b.audio.samples == quiet.samples, "the quieter side is unchanged");
    bool noneGrew = m.a.audio.samples.size() == loud.samples.size();
    for (std::size_t i = 0; noneGrew && i < loud.samples.size(); ++i) noneGrew = std::fabs(m.a.audio.samples[i]) <= std::fabs(loud.samples[i]);
    EXPECT(noneGrew, "no sample grows");
    EXPECT(m.text.size() == 3 && m.text[0] == kAbNotice && m.text[1].rfind("take 1: gain -6.0 dB", 0) == 0 && m.text[2].rfind("take 2: gain 0.0 dB", 0) == 0,
           "labels, gains and the no-claim line");
    // Refusals.
    Buffer silent = quiet;
    for (auto& x : silent.samples) x = 0.0f;
    auto s = matchLoudnessAB(quiet, "take 1", silent, "take 2");
    EXPECT(!s.ok() && s.error().code == "ab.silent" && s.error().message.find("take 2") != std::string::npos, "silent side refused and named");
    for (const auto& [la, lb] : {std::pair<std::string, std::string>{"", "x"}, {"same", "same"}}) {
        auto bad = matchLoudnessAB(quiet, la, loud, lb);
        EXPECT(!bad.ok() && bad.error().code == "ab.bad_label", "empty or equal labels refused");
    }
    Buffer mono = quiet;
    mono.channels = 1;
    Buffer rate = quiet;
    rate.sampleRate = 48000;
    for (const Buffer* other : {&mono, &rate}) {
        auto bad = matchLoudnessAB(quiet, "take 1", *other, "take 2");
        EXPECT(!bad.ok() && bad.error().code == "ab.format_mismatch", "format mismatch refused");
    }
    if (g_failures) return 1;
    std::printf("mg2313_audio_eval_check ac02: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2313_audio_eval_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") return ac01();
    if (mode == "ac02") return ac02();
    std::fprintf(stderr, "usage: mg2313_audio_eval_check ac01|ac02\n");
    return 2;
}
