// MG-1405 (AC-4, specs/1405-mg-1405-mgl-plan-and-diagnostics-musician-measure) core.brief.tempo_words: on the ranges
// route (new briefs) "slow", "fast" and "upbeat" give a tempo inside 60-80, 130-160 and 110-130 BPM for every preset,
// and the tempo note names the word and its range; the MG-2603 preset-band route (stored and recorded work) keeps the
// preset low, high or default. Lab arm (lead correction 2026-12-22): a new request is stamped tempo_words "ranges" and
// equals generate --prompt; a stored request without the field (the recorded e57 P-text manifest) is the MG-2603
// reading and replays byte-identically (pinned MIDI sha256, same manifest); other values are refused. Planted faults:
// the preset-band route used for a new brief leaves a range for at least one preset; reading the stored request's
// missing field as "ranges" changes its bytes.
// Qt-free, offline.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/json.h"
#include "midigenesis/evolution/lab_commands.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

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

// The recorded P-text request of tests/evidence/entries/e57/real/lab_arm.json (result.manifest, no tempo_words) and the
// MIDI sha256 recorded there (result.midi_sha256): the replay must give these bytes again.
const char* const kStoredPrompt = "A slow piano reverie in D minor that rises to one hopeful climax and fades out";
const char* const kStoredManifest =
    R"({"arm":"P-text","engine_version":"midigenesis 0.1.0","generate_preset":null,"generate_tempo":null,"genre_hint":null,)"
    R"("grammar":"current","prompt":"A slow piano reverie in D minor that rises to one hopeful climax and fades out",)"
    R"("prompt_id":"P001","provider_calls":0,"seed":2026,"tempo_hint":null})";
const std::string kStoredSha = "69a8f085ca6c6f7540d3402cf7598de686713fa72edc4474bed1f318bc73e582";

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
    // The lab arm (lead correction 2026-12-22): a new request is stamped "ranges" and equals generate --prompt; a stored
    // request without tempo_words is the MG-2603 reading and replays byte-identically; any other value is refused.
    {
        const std::string prompt = "a slow lofi hip hop beat";
        const auto lofi = gen::findPreset("lofi_hiphop");
        auto oldSong = labcmd::generateLikeCli(prompt, 1, std::nullopt, std::nullopt, ai::TempoWordRoute::PresetBand);
        auto newSong = labcmd::generateLikeCli(prompt, 1, std::nullopt, std::nullopt, ai::TempoWordRoute::Ranges);
        expect(oldSong.ok() && newSong.ok(), "lab generation failed");
        if (oldSong.ok() && newSong.ok() && lofi.ok()) {
            const double o = oldSong.value().timeMap.bpmAt(0), n = newSong.value().timeMap.bpmAt(0);
            expect(std::abs(o - lofi.value().tempoMin) < 0.01, "the MG-2603 route left the preset low: " + ai::formatBpm(o));
            expect(n >= 60 && n <= 80, "the ranges route is outside 60-80: " + ai::formatBpm(n));
        }
        labcmd::ArmRequest fresh;
        expect(fresh.tempoWords && *fresh.tempoWords == "ranges", "a new lab arm request is not stamped tempo_words \"ranges\"");
        fresh.arm = "P-text";
        fresh.prompt = kStoredPrompt;
        fresh.seed = 2026;
        const auto fr = labcmd::runArm(fresh);
        const auto gen = labcmd::generateLikeCli(kStoredPrompt, 2026, std::nullopt, std::nullopt, ai::TempoWordRoute::Ranges);
        expect(fr.ok() && gen.ok(), "new P-text request failed");
        if (fr.ok() && gen.ok()) {
            const auto bytes = midi::writeSmf(midi::compositionToSmf(gen.value(), midi::SmfExportVersion::V3));
            expect(fr.value().smf == std::string(bytes.begin(), bytes.end()),
                   "a new P-text request differs from generate --prompt");
            expect(fr.value().result["manifest"]["tempo_words"].asString() == "ranges", "the new request's manifest lacks tempo_words \"ranges\"");
        }
        // A stored P-text manifest (the recorded request, no tempo_words) replays byte-identically.
        auto stored = Json::parse(kStoredManifest);
        expect(stored.ok(), "stored manifest fixture does not parse");
        if (stored.ok()) {
            auto q = labcmd::armRequestFromManifest(stored.value());
            expect(q.ok() && !q.value().tempoWords, "a stored request without tempo_words gained the field");
            if (q.ok()) {
                const auto r = labcmd::runArm(q.value());
                expect(r.ok(), "stored request replay failed");
                if (r.ok()) {
                    const std::string sha = r.value().result["midi_sha256"].asString();
                    expect(sha == kStoredSha, "stored request replay changed its bytes: " + sha + " (recorded " + kStoredSha + ")");
                    expect(r.value().result["manifest"].dump() == stored.value().dump(), "stored request replay changed its manifest: " + r.value().result["manifest"].dump());
                    // Planted fault: reading the missing field as "ranges" (the new route) changes the stored bytes.
                    auto planted = q.value();
                    planted.tempoWords = "ranges";
                    const auto pr = labcmd::runArm(planted);
                    expect(pr.ok() && pr.value().result["midi_sha256"].asString() != kStoredSha,
                           "planted fault not caught: the ranges route gives the stored request's bytes");
                }
            }
        }
        expect(!labcmd::armRequestFromManifest(Json::parse("{\"arm\":\"P-text\"}").value()).ok(), "a manifest without prompt and seed was read");
        for (const char* bad : {"earlier", "bands"}) {
            labcmd::ArmRequest q;
            q.arm = "P-text";
            q.prompt = prompt;
            q.seed = 1;
            q.tempoWords = bad;
            const auto r = labcmd::runArm(q);
            expect(!r.ok() && r.error().code == "lab.usage.tempo_words", std::string("lab arm accepted tempo_words \"") + bad + "\"");
        }
    }
    if (g_failures) return 1;
    std::printf("brief_tempo_words_mg1405_check: OK (%d presets)\n", presets);
    return 0;
}
