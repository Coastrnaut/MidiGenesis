// MG-1408 core.brief.tempo_beat_unit: a tempo written with a note value is converted to quarter notes per minute, in the
// text of a brief and in a prompt. The expected numbers were worked out by hand: stated number x quarters in the note.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/ai/ai.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/generators/song.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
std::string show(const std::optional<double>& v) { return v ? std::to_string(*v) : std::string("none"); }
bool is(const std::optional<double>& v, double wanted) { return v && std::abs(*v - wanted) < 1e-9; }
}  // namespace

MG_TEST_MAIN(tempo_beat_unit_check) {
    const struct {
        const char* text;
        double quarters;
    } converted[] = {
        {"dotted quarter = 60 in 6/8", 90},
        {"A slow jig, Dotted-Quarter=60", 90},
        {"a dotted quarter at 60 bpm", 90},
        {"dotted quarter notes = 60", 90},
        {"dotted crotchet = 60 bpm", 90},
        {"\xE2\x99\xA9. = 60", 90},
        {"dotted quarter = 60-66 bpm", 94.5},
        {"half note = 70", 140},
        {"half note at 60 beats per minute", 120},
        {"minim = 48", 96},
        {"dotted half = 50", 150},
        {"whole note = 30", 120},
        {"eighth = 180", 90},
        {"\xE2\x99\xAA = 180", 90},
        {"dotted eighth = 120", 90},
        {"sixteenth note = 400", 100},
        {"quarter = 96", 96},
        {"quarter note = 96 bpm", 96},
        {"\xE2\x99\xA9=120", 120},
        {"tempo dotted quarter = 60", 90},
    };
    for (const auto& c : converted) {
        check(is(composer::tempoFromText(c.text), c.quarters), std::string("brief '") + c.text + "': " + show(composer::tempoFromText(c.text)));
        check(is(ai::compilePrompt(c.text).tempo, c.quarters), std::string("prompt '") + c.text + "': " + show(ai::compilePrompt(c.text).tempo));
    }

    // A note value that is not the beat of a tempo changes nothing.
    for (const char* text : {"driving eighth notes at 120 bpm", "the second half at 120 bpm", "sixteenth-note hi-hats at 120 bpm",
                             "half = 16 bars, 120 bpm", "quarter = 50% of the notes, 120 bpm", "first half slow, 120 bpm"}) {
        check(is(composer::tempoFromText(text), 120), std::string("brief '") + text + "': " + show(composer::tempoFromText(text)));
        check(is(ai::compilePrompt(text).tempo, 120), std::string("prompt '") + text + "': " + show(ai::compilePrompt(text).tempo));
    }
    for (const char* text : {"half = 16 bars", "the last quarter = 10 seconds", "an eighth = 5", "dotted quarter notes"}) {
        check(!composer::tempoFromText(text), std::string("brief '") + text + "' states no tempo");
        check(!ai::compilePrompt(text).tempo, std::string("prompt '") + text + "' states no tempo");
    }

    // Two tempos in one text: a prompt takes the first and says so, a brief prefers the one with "bpm" (as before MG-1408).
    const std::string two = "dotted quarter = 60, later 120 bpm";
    const ai::ConstraintSet prompt = ai::compilePrompt(two);
    check(is(prompt.tempo, 90) && prompt.conflicts.size() == 1, "a prompt takes the first of two tempos and names the conflict");
    check(is(composer::tempoFromText(two), 120), "a brief prefers the tempo with bpm: " + show(composer::tempoFromText(two)));

    // The tempo field of a brief wins over its text.
    composer::SongBrief brief;
    brief.prompt = "a jig, dotted quarter = 60";
    const auto fromText = composer::requestFromBrief(brief, 1);
    check(fromText.ok() && fromText.value().tempo && std::abs(*fromText.value().tempo - 90) < 1e-9, "the song of a brief runs at 90");
    brief.tempo = 100;
    const auto fromField = composer::requestFromBrief(brief, 1);
    check(fromField.ok() && fromField.value().tempo && std::abs(*fromField.value().tempo - 100) < 1e-9, "the tempo field wins");

    // MG-1399: a brief without a metre takes the one of its genre; a preset replaces the genre only.
    brief.tempo.reset();
    const auto jig = composer::requestFromBrief(brief, 1);
    check(jig.ok() && jig.value().meterNumerator == 6 && jig.value().meterDenominator == 8, "the song of a jig runs in 6/8");
    brief.prompt = "a rock song in 3/4 at 220 bpm, 2 minutes";
    std::string note;
    const auto waltz = composer::requestFromBrief(brief, 1, "pop", &note);
    int bars = 0;
    if (waltz.ok())
        for (const auto& s : waltz.value().sections) bars += s.bars;
    check(waltz.ok() && waltz.value().preset == "pop" && waltz.value().meterNumerator == 3 && waltz.value().tempo &&
              std::abs(*waltz.value().tempo - 200) < 1e-9,
          "a preset keeps the metre of the brief; 220 BPM is moved to the limit of 200");
    check(std::abs(bars - 133) <= 1, "2 minutes at 200 in 3/4 are 133 bars, got " + std::to_string(bars));
    check(!composer::requestFromBrief(brief, 1, "no_such_preset").ok(), "an unknown preset is refused");
    check(note == "the brief asks for 220 BPM, the composer's limit is 200; the song runs at 200 BPM", "the tempo note: '" + note + "'");

    // The songs themselves: both tempos outside the limits give a song, and a preset keeps its form when the brief states no length.
    const struct {
        const char* text;
        const char* preset;
        double tempo;  // 0: the preset's own
        bool noted;
    } songs[] = {{"a rock song at 220 bpm", "", 200, true},
                 {"a slow song at 30 bpm", "", 40, true},
                 {"a jig at 120 bpm", "", 120, false},
                 {"a song about the rain", "pop", 0, false}};
    for (const auto& s : songs) {
        brief.prompt = s.text;
        const auto request = composer::requestFromBrief(brief, 1, s.preset, &note);
        const auto song = request.ok() ? gen::composeSong(request.value()) : Result<Composition>(request.error());
        check(song.ok(), std::string("'") + s.text + "' gives a song: " + (song.ok() ? std::string() : song.error().message));
        if (!song.ok()) continue;
        check(note.empty() != s.noted, std::string("'") + s.text + "': the tempo note is '" + note + "'");
        const auto preset = gen::findPreset(request.value().preset);
        const double wanted = s.tempo > 0 ? s.tempo : preset.value().tempoDefault;
        check(std::abs(6e7 / song.value().timeMap.tempos().front().microsPerQuarter - wanted) < 0.01, std::string("'") + s.text + "' runs at the wrong tempo");
        check((song.value().metadata.at("form") == preset.value().form) == (*s.preset != 0), std::string("'") + s.text + "': form " + song.value().metadata.at("form"));
    }

    // The tempo note shows the words as written and the converted value.
    ai::FallbackReport report;
    const auto plan = ai::planWithFallback(nullptr, "techno, dotted quarter = 60", 1, 1, &report);
    check(plan.ok() && std::abs(plan.value().tempo - 90) < 1e-9, "the plan runs at 90");
    check(report.tempoNote == "prompt tempo: 90 BPM (stated \"dotted quarter = 60\", converted to quarter notes)", "tempo note: '" + report.tempoNote + "'");

    // The older reading of a stored benchmark takes the number as it stands.
    const auto older = ai::statedTemposInPrompt("dotted quarter = 60 bpm", ai::PromptTempoGrammar::Round1);
    check(older.size() == 1 && older.front().bpm == 60, "the older reading is unchanged");

    if (failures) {
        std::printf("tempo_beat_unit_check: %d failures\n", failures);
        return 1;
    }
    std::printf("tempo_beat_unit_check: OK\n");
    return 0;
}
