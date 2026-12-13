// MG-1408 core.brief.tempo_beat_unit: a tempo written with a note value is converted to quarter notes per minute, in the
// text of a brief and in a prompt. The expected numbers were worked out by hand: stated number x quarters in the note.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/ai/ai.h"
#include "midigenesis/composer/brief.h"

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
