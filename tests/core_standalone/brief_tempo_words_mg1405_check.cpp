// MG-1405 (AC-4, specs/1405-mg-1405-mgl-plan-and-diagnostics-musician-measure) core.brief.tempo_words: on the ranges
// route (new briefs) "slow", "fast" and "upbeat" give a tempo inside 60-80, 130-160 and 110-130 BPM for every preset,
// and the tempo note names the word and its range; the MG-2603 preset-band route (stored and recorded work) keeps the
// preset low, high or default; the lab arm follows generate (ranges) unless its request says tempo_words "earlier"
// (then the MG-2603 route), and refuses another value. Planted fault: the preset-band route used for a new brief leaves a range for at least one preset.
// Qt-free, offline.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/evolution/lab_commands.h"
#include "midigenesis/generators/song.h"

using namespace mg;

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
    }
}

struct Word {
    const char* prompt;
    const char* word;
    double lo, hi;
};
const Word kWords[] = {{"a slow song", "slow", 60, 80}, {"a fast song", "fast", 130, 160}, {"an upbeat song", "upbeat", 110, 130}};

ai::ConstraintSet withWord(const std::string& preset, const char* prompt, ai::TempoWordRoute route) {
    ai::ConstraintSet c;
    c.genre = preset;
    ai::applyTempoWords(c, prompt, route);
    return c;
}

}  // namespace

MG_TEST_MAIN(brief_tempo_words_mg1405_check) {
    int presets = 0, plantedOutside = 0;
    for (const auto& p : gen::genrePresets()) {
        ++presets;
        for (const auto& w : kWords) {
            const std::string at = p.id + " / " + w.word;
            const auto c = withWord(p.id, w.prompt, ai::TempoWordRoute::Ranges);
            expect(c.tempo.has_value(), at + ": no tempo");
            if (!c.tempo) continue;
            expect(*c.tempo >= w.lo && *c.tempo <= w.hi, at + ": " + ai::formatBpm(*c.tempo) + " BPM is outside the range");
            const std::string note = ai::tempoAnnouncement(c, *c.tempo, p.id);
            const std::string range = "the " + ai::formatBpm(w.lo) + "-" + ai::formatBpm(w.hi) + " BPM range";
            expect(note.find("tempo word \"" + std::string(w.word) + "\"") != std::string::npos && note.find(range) != std::string::npos,
                   at + ": note does not name the word and range: " + note);
            // The MG-2603 route keeps the preset band (stored and recorded work).
            const auto old = withWord(p.id, w.prompt, ai::TempoWordRoute::PresetBand);
            const double want = std::string(w.word) == "slow" ? p.tempoMin : std::string(w.word) == "fast" || std::string(w.word) == "upbeat" ? p.tempoMax : p.tempoDefault;
            expect(old.tempo && std::abs(*old.tempo - want) < 1e-9, at + ": the preset-band route changed");
            if (old.tempo && (*old.tempo < w.lo || *old.tempo > w.hi)) ++plantedOutside;  // planted fault: old route on a new brief
        }
        // A moderate word keeps the preset default on both routes.
        const auto m = withWord(p.id, "a mid-tempo song", ai::TempoWordRoute::Ranges);
        expect(m.tempo && std::abs(*m.tempo - p.tempoDefault) < 1e-9, p.id + ": a moderate word moved off the preset default");
    }
    expect(presets > 0, "no presets");
    expect(plantedOutside > 0, "planted fault not caught: the preset band never leaves a range");
    // A stated tempo still wins; the word is kept as unused.
    {
        auto c = ai::compilePrompt("slow house at 124 bpm");
        ai::applyTempoWords(c, "slow house at 124 bpm", ai::TempoWordRoute::Ranges);
        expect(c.tempo && std::abs(*c.tempo - 124) < 1e-9 && c.tempoResolution.unusedWord == "slow", "a stated tempo did not win");
    }
    // The lab arm: missing field = the generate (ranges) route; "earlier" = the MG-2603 route; another value refused.
    {
        const std::string prompt = "a slow lofi hip hop beat";
        const auto lofi = gen::findPreset("lofi_hiphop");
        auto oldSong = labcmd::generateLikeCli(prompt, 1, std::nullopt, std::nullopt, ai::TempoWordRoute::PresetBand);
        auto newSong = labcmd::generateLikeCli(prompt, 1, std::nullopt, std::nullopt);
        expect(oldSong.ok() && newSong.ok(), "lab generation failed");
        if (oldSong.ok() && newSong.ok() && lofi.ok()) {
            const double o = oldSong.value().timeMap.bpmAt(0), n = newSong.value().timeMap.bpmAt(0);
            expect(std::abs(o - lofi.value().tempoMin) < 0.01, "lab arm with earlier left the MG-2603 route: " + ai::formatBpm(o));
            expect(n >= 60 && n <= 80, "lab arm without the field is outside 60-80: " + ai::formatBpm(n));
        }
        labcmd::ArmRequest q;
        q.arm = "P-text";
        q.prompt = prompt;
        q.seed = 1;
        q.tempoWords = "bands";
        const auto r = labcmd::runArm(q);
        expect(!r.ok() && r.error().code == "lab.usage.tempo_words", "lab arm accepted tempo_words \"bands\"");
    }
    if (g_failures) return 1;
    std::printf("brief_tempo_words_mg1405_check: OK (%d presets)\n", presets);
    return 0;
}
