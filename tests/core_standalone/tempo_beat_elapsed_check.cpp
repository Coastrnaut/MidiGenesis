// MG-3384 backlog.mg3384.ac01_dotted_quarter_elapsed / ac02_export_reimport_elapsed (DRAFT-02d "Tempo keeps its beat unit"):
// the offline plan keeps a tempo's beat unit, the number as written and the written text; the song, the preview schedule and an
// SMF export and re-import keep the elapsed time it implies. 72 dotted quarters in 6/8 are 108 quarters: three bars (9
// quarters) last 5 s, never the 7.5 s of 72 quarters. Expected values were worked out by hand.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/output_schedule.h"
#include "midigenesis/midi/smf.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
bool near(double a, double b, double tol) { return std::abs(a - b) <= tol; }

// AC-1: three bars of the song last `seconds` (within 1 ms) in its tempo map.
bool threeBarsLast(const Composition& c, double seconds) { return near(c.timeMap.tickToSeconds(c.timeMap.barToTick(3)), seconds, 0.001); }

// The preview schedule plays every note-on at the time the tempo map gives its tick (within 1 ms).
bool scheduleMatchesTempoMap(const Composition& c) {
    const auto messages = midi::output::scheduleComposition(c);
    std::vector<double> noteOns;
    for (const auto& m : messages)
        if ((m.packed & 0xF0u) == 0x90u && ((m.packed >> 16) & 0x7Fu) > 0) noteOns.push_back(m.seconds);
    std::vector<double> wanted;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) wanted.push_back(c.timeMap.tickToSeconds(n.start));
    std::sort(noteOns.begin(), noteOns.end());
    std::sort(wanted.begin(), wanted.end());
    if (noteOns.empty() || noteOns.size() != wanted.size()) return false;
    for (std::size_t i = 0; i < wanted.size(); ++i)
        if (!near(noteOns[i], wanted[i], 0.001)) return false;
    return true;
}

// AC-2: every bar line of `back` is within one tick and 1 ms of the same bar line of `original`.
bool barLinesKept(const Composition& original, const Composition& back) {
    const int bars = std::max(1, original.totalBars());
    for (int bar = 1; bar <= bars; ++bar) {
        const Tick a = original.timeMap.barToTick(bar), b = back.timeMap.barToTick(bar);
        if (std::llabs(static_cast<long long>(a - b)) > 1) return false;
        if (!near(original.timeMap.tickToSeconds(a), back.timeMap.tickToSeconds(b), 0.001)) return false;
    }
    return true;
}

Json copyOf(const Json& j) { return Json::parse(j.dump()).value(); }  // Json copies share their objects

Result<Composition> reimport(const Composition& c) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    const auto smf = midi::readSmf(bytes);
    if (!smf.ok()) return Result<Composition>(smf.error());
    midi::ImportReport report;
    return midi::smfToComposition(smf.value(), report);
}
// Read as a new brief, as generate --prompt does (a replayed stored brief plans as before).
ai::ConstraintSet fresh(const std::string& prompt) {
    auto c = ai::compilePrompt(prompt);
    c.newBrief = true;
    return c;
}
}  // namespace

MG_TEST_MAIN(tempo_beat_elapsed_check) {
    const std::string jig = "a jig in 6/8, dotted quarter = 72";
    const auto plan = ai::planFromConstraints(fresh(jig), 7);
    check(plan.ok(), "the jig plans");
    {  // a stored brief replayed: no tempo_beat, the plan as before
        const auto replayed = ai::planFromConstraints(ai::compilePrompt(jig), 7);
        check(replayed.ok() && !replayed.value().tempoBeat && !ai::planToJson(replayed.value()).contains("tempo_beat"), "a replayed brief plans as before");
    }
    if (!plan.ok()) {
        std::printf("tempo_beat_elapsed_check: %d failures\n", failures + 1);
        return 1;
    }
    const ai::SongPlan& p = plan.value();
    check(near(p.tempo, 108, 1e-9) && p.meterNumerator == 6 && p.meterDenominator == 8, "the jig runs at 108 quarters in 6/8");

    // US2: the plan keeps the unit, the number as written and the text.
    check(p.tempoBeat && near(p.tempoBeat->quartersPerBeat, 1.5, 1e-9) && near(p.tempoBeat->perMinute, 72, 1e-9) &&
              p.tempoBeat->written == "dotted quarter = 72",
          "the plan records 1.5 quarters, 72 per minute and \"dotted quarter = 72\"");
    const Json saved = ai::planToJson(p);
    check(saved.contains("tempo_beat"), "the saved plan has tempo_beat");
    const auto loaded = ai::planFromJson(saved);
    check(loaded.ok() && loaded.value().tempoBeat && loaded.value().tempoBeat->written == "dotted quarter = 72" &&
              ai::planToJson(loaded.value()).dump() == saved.dump(),
          "tempo_beat survives a save and load");

    // Other beat units of the MG-1408 list record theirs (SC-003); quarter-note and tempo-free prompts record none.
    const struct {
        const char* text;
        double unit, perMinute;
    } units[] = {{"half note = 70", 2, 70}, {"eighth = 180", 0.5, 180}, {"dotted half = 50", 3, 50},
                 {"dotted quarter = 60-66 bpm", 1.5, 63}, {"sixteenth note = 400", 0.25, 400}, {"minim = 48", 2, 48}};
    for (const auto& u : units) {
        const auto q = ai::planFromConstraints(fresh(std::string("a song, ") + u.text), 1);
        check(q.ok() && q.value().tempoBeat && near(q.value().tempoBeat->quartersPerBeat, u.unit, 1e-9) &&
                  near(q.value().tempoBeat->perMinute, u.perMinute, 1e-9) && ai::planFromJson(ai::planToJson(q.value())).ok(),
              std::string("'") + u.text + "' records its unit");
    }
    for (const char* text : {"a rock song at 120 bpm", "a song about the rain", "quarter note = 96 bpm", "tempo 140", "a slow ballad"}) {
        const auto q = ai::planFromConstraints(fresh(text), 1);
        check(q.ok() && !q.value().tempoBeat && !ai::planToJson(q.value()).contains("tempo_beat"), std::string("'") + text + "' records no unit");
    }
    // A tempo clamped to 200 keeps the stated unit and number; the saved plan still loads.
    const auto clamped = ai::planFromConstraints(fresh("a reel, half note = 130"), 1);
    check(clamped.ok() && near(clamped.value().tempo, 200, 1e-9) && clamped.value().tempoBeat && near(clamped.value().tempoBeat->perMinute, 130, 1e-9) &&
              ai::planFromJson(ai::planToJson(clamped.value())).ok(),
          "a clamped tempo keeps its unit and loads");

    // A stored plan without the field loads as before; a disagreeing or malformed field is refused.
    Json old = copyOf(saved);
    old.mutObject().erase("tempo_beat");
    const auto oldLoaded = ai::planFromJson(old);
    check(oldLoaded.ok() && !oldLoaded.value().tempoBeat && !ai::planToJson(oldLoaded.value()).contains("tempo_beat"), "a plan without tempo_beat loads as before");
    Json wrong = copyOf(saved);
    wrong["tempo_beat"]["per_minute"] = 60.0;
    const auto refused = ai::planFromJson(wrong);
    check(!refused.ok() && refused.error().code == "plan.tempo_beat", "a tempo_beat that does not give the tempo is refused");
    Json quarter = copyOf(saved);
    quarter["tempo_beat"]["quarters_per_beat"] = 1.0;
    check(!ai::planFromJson(quarter).ok(), "a quarter-note tempo_beat is refused");
    Json noText = copyOf(saved);
    noText["tempo_beat"]["written"] = std::string();
    check(!ai::planFromJson(noText).ok(), "a tempo_beat without text is refused");

    // US1 / AC-1: the song and the preview take 5 s for three bars.
    const auto song = gen::composeSong(ai::requestFromPlan(p, 7));
    check(song.ok(), "the jig composes");
    if (song.ok()) {
        const Composition& c = song.value();
        check(threeBarsLast(c, 5.0), "three bars of the jig last 5 s, got " + std::to_string(c.timeMap.tickToSeconds(c.timeMap.barToTick(3))));
        check(scheduleMatchesTempoMap(c), "the preview plays every note at its tempo-map time");
        // The song is that of the plan without the field (provenance only).
        ai::SongPlan bare = p;
        bare.tempoBeat.reset();
        const auto same = gen::composeSong(ai::requestFromPlan(bare, 7));
        check(same.ok() && midi::writeSmf(midi::compositionToSmf(same.value())) == midi::writeSmf(midi::compositionToSmf(c)),
              "the MIDI bytes are those of the plan without tempo_beat");

        // Planted AC-1 fault: the number taken as quarters (72) gives 7.5 s and is rejected.
        ai::SongPlan slow = bare;
        slow.tempo = 72;
        const auto planted = gen::composeSong(ai::requestFromPlan(slow, 7));
        check(planted.ok() && !threeBarsLast(planted.value(), 5.0) && threeBarsLast(planted.value(), 7.5),
              "planted: the song at 72 quarters lasts 7.5 s and is rejected");

        // US3 / AC-2: export and re-import keep every bar line.
        const auto back = reimport(c);
        check(back.ok() && barLinesKept(c, back.value()) && threeBarsLast(back.value(), 5.0), "export and re-import keep the elapsed time");
        // Planted AC-2 fault: a re-import whose tempo was written as 72 quarters is off by far more than a tick per bar.
        if (back.ok()) {
            Composition off = back.value();
            off.timeMap.setTempo(0, 72);
            check(!barLinesKept(c, off), "planted: a re-import at 72 quarters is rejected");
            Composition shifted = back.value();
            shifted.timeMap.setMeter(1, 7, 8);  // bar lines move by an eighth (240 ticks) from bar 2 on
            check(!barLinesKept(c, shifted), "planted: bar lines off by more than one tick are rejected");
        }
    }

    if (failures) {
        std::printf("tempo_beat_elapsed_check: %d failures\n", failures);
        return 1;
    }
    std::printf("tempo_beat_elapsed_check: OK\n");
    return 0;
}
