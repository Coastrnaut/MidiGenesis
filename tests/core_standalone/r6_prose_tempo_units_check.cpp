// MG-886 core.r6_prose_tempo_units: the brief's prose tempo reader (composer::tempoFromText, EP-25) reads every common
// way of writing a tempo (`N bpm`, `NBPM`, `N-bpm`, `N beats per minute`, `N beats a minute`, `tempo N`, `bpm N`),
// keeps its earlier results, and composer::tempoPhrasesNotUsed names each tempo-like phrase whose value is outside
// 20..300 so the plan path can announce it instead of defaulting silently. Qt-free.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/composer/brief.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
void reads(const std::string& text, double want) {
    const std::optional<double> got = mg::composer::tempoFromText(text);
    check(got && std::fabs(*got - want) < 1e-9,
          "'" + text + "' reads " + std::to_string(want) + ", got " + (got ? std::to_string(*got) : std::string("nothing")));
    check(mg::composer::tempoPhrasesNotUsed(text).empty(), "'" + text + "' reports no unused phrase");
}
void none(const std::string& text) {
    check(!mg::composer::tempoFromText(text), "'" + text + "' reads no tempo");
    check(mg::composer::tempoPhrasesNotUsed(text).empty(), "'" + text + "' reports no unused phrase");
}
void unused(const std::string& text, const std::string& phrase, double value) {
    check(!mg::composer::tempoFromText(text), "'" + text + "' reads no tempo");
    const auto p = mg::composer::tempoPhrasesNotUsed(text);
    check(p.size() == 1 && p[0].text == phrase && std::fabs(p[0].value - value) < 1e-9,
          "'" + text + "' reports '" + phrase + "' (" + std::to_string(value) + "), got " + std::to_string(p.size()) +
              (p.empty() ? std::string() : " '" + p[0].text + "'"));
}
}  // namespace

MG_TEST_MAIN(r6_prose_tempo_units_check) {
    int forms = 0;
    for (double n : {20.0, 124.0, 300.0}) {
        const std::string s = std::to_string(static_cast<int>(n));
        // The seven forms of SC-001.
        reads("a song at " + s + " bpm, calm", n);
        reads("a song at " + s + " BPM", n);
        reads("a song at " + s + "BPM", n);
        reads("a song at " + s + "-bpm", n);
        reads("steady " + s + " beats per minute groove", n);
        reads("steady " + s + " beats a minute", n);
        reads("a ballad, tempo " + s, n);
        forms += 7;
        // Further spellings of FR-001.
        reads("Tempo: " + s + ", in D minor", n);
        reads("a tempo of " + s + " please", n);
        reads("bpm " + s, n);
        reads("BPM: " + s, n);
        reads("bpm=" + s, n);
        reads("Steady " + s + " Beats Per Minute", n);
        reads("tempo " + s + " BPM", n);  // one phrase, one value
    }
    // Earlier results stay as they were.
    reads("house groove at 124 bpm then 90 bpm", 124.0);
    reads("tempo 2 and later 96 bpm", 96.0);  // a usable phrase exists: nothing is announced
    reads("124.5 bpm", 124.5);
    // Numbers written in words before a unit (robustness template syn_tempo_words).
    reads("F major at one hundred fifty-four beats per minute, running 52 bars", 154.0);
    reads("ninety bpm", 90.0);
    reads("two hundred and ten beats a minute", 210.0);
    reads("Sixty Beats Per Minute", 60.0);
    reads("one hundred beats per minute", 100.0);
    reads("seventy two bpm", 72.0);
    // Not tempo-like at all.
    none("a calm piano piece");
    none("3 bpms of nothing");
    none("a 1990s pop song");
    none("keep the tempo steady");
    none("v2bpm");
    none("beats per minute");
    // Tempo-like but outside 20..300: announced.
    unused("a ballad, tempo 2", "tempo 2", 2.0);
    unused("900 beats per minute madness", "900 beats per minute", 900.0);
    unused("at 3 bpm", "3 bpm", 3.0);
    unused("BPM: 1000", "BPM: 1000", 1000.0);
    unused("ten beats per minute", "ten beats per minute", 10.0);
    none("one hundred fifty-four reasons");
    {
        const auto p = mg::composer::tempoPhrasesNotUsed("tempo 2 then 900 bpm");
        check(p.size() == 2 && p[0].text == "tempo 2" && p[1].text == "900 bpm", "two unused phrases in order");
    }
    if (failures) {
        std::printf("r6_prose_tempo_units_check: FAILED (%d)\n", failures);
        return 1;
    }
    std::printf("r6_prose_tempo_units_check: OK (%d forms read, unused phrases named)\n", forms);
    return 0;
}
