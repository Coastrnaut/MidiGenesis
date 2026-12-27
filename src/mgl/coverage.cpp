// MGL construct coverage catalog (MG-164): documented semantics and realization of every construct of MGL version 1.
#include "midigenesis/mgl/coverage.h"

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/theory/theory.h"

namespace mg::mgl {

const char* constructKindName(ConstructKind k) {
    switch (k) {
        case ConstructKind::Statement: return "statement";
        case ConstructKind::Field: return "field";
        case ConstructKind::Value: return "value";
        case ConstructKind::Notation: return "notation";
    }
    return "field";
}

const char* realizationName(Realization r) {
    switch (r) {
        case Realization::Compiled: return "compiled";
        case Realization::Validated: return "validated";
        case Realization::Recorded: return "recorded";
    }
    return "compiled";
}

namespace {
using K = ConstructKind;
using R = Realization;

ConstructInfo c(const char* id, K kind, const char* json, const char* text, const char* semantics, R r, const char* since,
                std::vector<std::string> aliases = {}) {
    return ConstructInfo{id, kind, json, text, semantics, r, since, std::move(aliases)};
}

std::string upper(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
    return s;
}

std::vector<ConstructInfo> build() {
    std::vector<ConstructInfo> v;
    // ---- document ----
    v.push_back(c("document.version", K::Statement, "/mgl_version", "MGL 1", "Declares language version 1; required and first; other versions are refused (mgl.parse.unsupported_version, mgl.schema.unsupported_version) or migrated explicitly.", R::Validated, "MG-147"));
    v.push_back(c("document.title", K::Statement, "/title", "COMPOSITION \"Title\"", "Free-text title (1..256 UTF-8 bytes), copied to the composition title; inert data.", R::Compiled, "MG-147"));
    v.push_back(c("document.genre", K::Statement, "/genre", "GENRE POP", "Stated genre: an id of `midigenesis presets`. A track with no ENGINE, THEME, IN material or PATCH takes the preset's engine for its role, and a track with no INSTRUMENT or PROGRAM its instrument (note mgl.compile.genre_default); nothing the plan states changes. The compiled song records it and `midigenesis analyze` compares it with the brief.", R::Compiled, "MG-3763"));
    v.push_back(c("document.style", K::Statement, "/style", "STYLE LOFI", "Stated style: a free word of 1 to 32 letters, digits or underscores. It changes no note; the compiled song records it (mgl.style) and `midigenesis mgl validate --brief` compares it with the brief genre.", R::Recorded, "MG-1959"));
    v.push_back(c("document.arrange", K::Statement, "/arrange", "ARRANGE ENERGY", "Section ENERGY also shapes ENGINE cells: pad, strings, arpeggio, winds, brass and percussion rest below 0.4 (PARAM energy_entry sets a track's own entry), pitched non-drum cells keep 0.4 + 1.2 e of their onsets (chords whole) below 0.5, and pitched non-bass cells double strong-beat notes an octave up from 0.7. Without it every plan compiles as before.", R::Compiled, "MG-3756"));
    v.push_back(c("document.cue", K::Statement, "/cue_seconds", "CUE 42.5 SECONDS", "Cue length in seconds (0 < n <= 3600, at most 3 decimals), before the first SECTION: one tempo change at the first bar of the last section makes the compiled song end on the cue within 1 ms, within 15% of the tempo there (mgl.cue.unreachable otherwise). `mgl inspect` lists the section times and the fit. Without it every plan compiles as before.", R::Compiled, "MG-2339"));
    v.push_back(c("document.channels", K::Statement, "/channels", "CHANNELS REPEAT", "For a file that a DAW plays: after the 15th melodic channel the other melodic tracks use the channels again, with one warning. Without it more than 15 melodic tracks without CHANNEL are refused (mgl.arr.too_many_tracks).", R::Compiled, "MG-3546"));
    v.push_back(c("document.ppq", K::Statement, "/ppq", "PPQ 960", "Ticks per quarter note of the compiled score (default 480).", R::Compiled, "MG-147"));
    v.push_back(c("document.pickup", K::Statement, "/pickup", "PICKUP 1/4", "Anacrusis: a bar 0 of the given length before bar 1; sections still start at bar 1, so pickup notes are the upbeat of a theme (PICKUP in THEME) or written with PATCH TRACK t BAR 0 (warning mgl.compile.pickup_empty otherwise).", R::Compiled, "MG-151"));
    v.push_back(c("document.key", K::Statement, "/key", "KEY D_MINOR", "Tonic and mode of the composition; roman numerals resolve in it.", R::Compiled, "MG-147"));
    v.push_back(c("document.scale", K::Statement, "/scale", "SCALE BLUES", "The scale that the engines, DIATONIC and DEVELOPMENT use on the tonic of KEY. Chord numerals and key changes keep to KEY.", R::Compiled, "MG-1404"));
    v.push_back(c("document.tuning", K::Statement, "/tuning", "TUNING EDO19 0 189.474 378.947 505.263 694.737 884.211 1073.684", "Name and cents above the tonic of each degree of the scale in use (or 12 values, one per semitone). The song records it (mgl.tuning); exported MIDI plays every pitched note there with a pitch bend on a channel of its own, the built-in sound and the written score do not. A note between two degrees takes the place in proportion (mgl.compile.tuning_between).", R::Compiled, "MG-1424"));
    v.push_back(c("tempo.bpm", K::Statement, "/tempos/*/bpm", "TEMPO 128", "Tempo in quarter notes per minute from the start of the piece (or from its position).", R::Compiled, "MG-147", {"TEMPO 128 BPM"}));
    v.push_back(c("tempo.at", K::Field, "/tempos/*/at", "TEMPO 140 AT BAR 17", "Places a tempo change at a bar position (MIDI microsecond resolution).", R::Compiled, "MG-151"));
    v.push_back(c("position.beat", K::Field, "/tempos/*/at/beat", "AT BAR 5 BEAT 5/2", "1-based rational beat inside the bar (beat 1 = downbeat, the default).", R::Compiled, "MG-151", {"AT BAR 5"}));
    v.push_back(c("meter.signature", K::Statement, "/meters/*/numerator", "METER 6/8", "Time signature numerator/denominator from the start (or from its bar).", R::Compiled, "MG-147"));
    v.push_back(c("meter.bar", K::Field, "/meters/*/bar", "METER 7/8 AT BAR 9", "Bar at which a meter change starts.", R::Compiled, "MG-151"));
    // ---- sections ----
    v.push_back(c("section.declaration", K::Statement, "/sections/*/name", "SECTION VERSE 16 BARS", "Declares a named section; sections tile the form in order from bar 1 and become composition sections.", R::Compiled, "MG-147"));
    v.push_back(c("section.bars", K::Field, "/sections/*/bars", "SECTION VERSE 16 BARS", "Length of the section in bars.", R::Compiled, "MG-147"));
    v.push_back(c("section.type", K::Field, "/sections/*/type", "{ TYPE CHORUS }", "Form function (intro, verse, chorus, ...) stored on the composition section.", R::Compiled, "MG-147", {"TYPE chorus"}));
    v.push_back(c("section.energy", K::Field, "/sections/*/energy", "{ ENERGY 0.8 }", "Target energy 0..1 stored on the section; scales every note velocity of the section by (0.6 + 0.4 e) / 0.8 (0.5 neutral, MG-894) and is passed to engines that have an energy parameter.", R::Compiled, "MG-147"));
    v.push_back(c("section.energy_to", K::Field, "/sections/*/energy_to", "{ ENERGY 0.2 TO 0.6 }", "End of a linear energy ramp (MG-637, MG-894): the velocity factor (0.6 + 0.4 e) / 0.8 follows e from the start energy to this value by note onset across the section; engines still receive the start energy. ENERGY a TO a warns mgl.compile.no_effect.", R::Compiled, "MG-154"));
    v.push_back(c("section.tension", K::Field, "/sections/*/tension", "{ TENSION 0.4 }", "Target tension 0..1 stored on the composition section and realized on its ENGINE notes (0.5 neutral; higher: denser, higher, louder, more tension tones; lower: sparser, lower, softer, more tonic-triad chord tones); a section no pitched ENGINE track plays is warned (mgl.compile.no_effect).", R::Compiled, "MG-147"));
    v.push_back(c("section.velocity", K::Field, "/sections/*/velocity", "{ VELOCITY 80 }", "Mean velocity of the generated notes of every track in the first bar of the section (in every bar without TO), applied after ENERGY and TENSION. Accents stay.", R::Compiled, "MG-1519"));
    v.push_back(c("section.ending", K::Field, "/sections/*/ending", "{ ENDING HIT }", "Only on the last section. HIT: from the hit beat of the last bar every playing track holds one final hit (drums kick 36 and crash 49, bass the chord root, chordal roles the chord, single-line roles the nearest chord tone) to the end; FADE: velocities of the last bars fall on a line to 20 percent.", R::Compiled, "MG-3759"));
    v.push_back(c("section.ending_beat", K::Field, "/sections/*/ending_beat", "{ ENDING HIT AT BEAT 3 }", "The beat of the last bar where the final hit starts (default 1); notes before it in that bar stay.", R::Compiled, "MG-3759"));
    v.push_back(c("section.ending_bars", K::Field, "/sections/*/ending_bars", "{ ENDING FADE 2 BARS }", "The number of last bars the fade takes (default 2, at most the section).", R::Compiled, "MG-3759"));
    v.push_back(c("section.velocity_to", K::Field, "/sections/*/velocity_to", "{ VELOCITY 50 TO 100 }", "Mean velocity of the last bar; the bars between follow a straight line.", R::Compiled, "MG-1519"));
    v.push_back(c("section.level_from", K::Field, "/sections/*/levels/*/from", "{ BAR 3 INTENSITY 0.2 }", "First bar of a level, counted from 1 inside the section.", R::Compiled, "MG-1404"));
    v.push_back(c("section.level_to", K::Field, "/sections/*/levels/*/to", "{ BARS 2..4 INTENSITY 0.2 }", "Last bar of a level; each bar of a section has at most one.", R::Compiled, "MG-1404"));
    v.push_back(c("section.level_intensity", K::Field, "/sections/*/levels/*/intensity", "{ BAR 3 INTENSITY 0.2 }", "Velocity factor of ENERGY for the notes that start in these bars (0.5 changes nothing), after ENERGY and VELOCITY.", R::Compiled, "MG-1404"));
    v.push_back(c("section.level_polyphony", K::Field, "/sections/*/levels/*/polyphony", "{ BAR 3 POLYPHONY 1 }", "At most this many notes that start in the bar sound together in a track (1..16, not for drums).", R::Compiled, "MG-1404"));
    v.push_back(c("section.harmony", K::Field, "/sections/*/harmony", "{ HARMONY verse_prog }", "Harmony progression realized over this section (tiled to its length).", R::Compiled, "MG-147"));
    // ---- harmony ----
    v.push_back(c("harmony.declaration", K::Statement, "/harmonies/*/name", "HARMONY main { ... }", "Declares a named chord progression (default name main); its chords become composition chord events.", R::Compiled, "MG-147", {"HARMONY { ... }"}));
    v.push_back(c("harmony.bar", K::Field, "/harmonies/*/bars/*", "Dm | Bb", "One harmony bar; bars are separated by |.", R::Compiled, "MG-147"));
    v.push_back(c("harmony.split_bar", K::Field, "/harmonies/*/bars/*/*", "Bb Gm", "Several chords in one bar split it into equal parts.", R::Compiled, "MG-147"));
    v.push_back(c("harmony.chord_symbol", K::Notation, "/harmonies/*/bars/*/*=symbol", "C/E", "Chord symbol: root, quality suffix and optional slash bass.", R::Compiled, "MG-147"));
    v.push_back(c("harmony.roman_numeral", K::Notation, "/harmonies/*/bars/*/*=numeral", "V7/V", "Roman numeral resolved in the key in force (document key or latest modulation).", R::Compiled, "MG-152"));
    v.push_back(c("harmony.repeat_group", K::Field, "/harmonies/*/bars/*/repeat", "[ F | C ] x2", "Repeats a group of bars; groups nest up to 8 levels in text.", R::Compiled, "MG-147"));
    v.push_back(c("cadence.bar", K::Field, "/harmonies/*/cadences/*/bar", "CADENCE HALF AT BAR 4", "Harmony bar where a cadence goal is checked against its last two chords, numerals or chord names read in the key in force (default: the last bar; mismatches give mgl.harm.cadence_mismatch, a warning when a chord is a name) and whose last chord shapes the ENGINE notes (melody arrival and approach, bass roots, chord top and bottom).", R::Validated, "MG-152"));
    v.push_back(c("modulation.key", K::Field, "/harmonies/*/modulations/*/key", "MODULATE A_MINOR AT BAR 9", "Key in force from the modulation bar for roman numerals; written as a score key change where the key in force changes.", R::Compiled, "MG-152"));
    v.push_back(c("modulation.bar", K::Field, "/harmonies/*/modulations/*/bar", "MODULATE A_MINOR AT BAR 9", "Harmony bar at which the modulation takes effect.", R::Compiled, "MG-152"));
    v.push_back(c("harmony.lock", K::Field, "/harmonies/*/locks/*", "LOCK BARS 2..3", "Marks harmony bars as locked chord events; recompiles and patches never change them.", R::Compiled, "MG-152", {"LOCK BAR 2"}));
    // ---- themes ----
    v.push_back(c("theme.declaration", K::Statement, "/themes/*/name", "THEME MAIN { ... }", "Declares a named melodic theme; engine-less tracks tile it.", R::Compiled, "MG-147"));
    v.push_back(c("theme.from", K::Field, "/themes/*/from", "THEME B FROM A { ... }", "Derives a theme from another theme's material (then its own transforms apply).", R::Compiled, "MG-147"));
    v.push_back(c("theme.motif", K::Field, "/themes/*/motif", "MOTIF D5 F5 A5", "Pitch sequence of the theme in scientific pitch notation.", R::Compiled, "MG-147"));
    v.push_back(c("theme.motif_rest", K::Value, "/themes/*/motif/*=r", "MOTIF D5 R F5", "A rest in the motif.", R::Compiled, "MG-147"));
    v.push_back(c("theme.rhythm", K::Field, "/themes/*/rhythm", "RHYTHM 1/4 1/8 1/8", "Durations, one per motif item (rests included); without RHYTHM every item is a quarter note.", R::Compiled, "MG-147"));
    v.push_back(c("theme.intervals", K::Field, "/themes/*/intervals/start", "INTERVALS D5 2 -1", "Interval motif: start pitch, then signed semitone steps from the previous sounding pitch.", R::Compiled, "MG-153"));
    v.push_back(c("theme.interval_step", K::Field, "/themes/*/intervals/steps/*", "INTERVALS D5 2 -1", "Signed step -127..127 relative to the previous sounding pitch.", R::Compiled, "MG-153"));
    v.push_back(c("theme.interval_rest", K::Value, "/themes/*/intervals/steps/*=r", "INTERVALS D5 2 R -1", "A rest inside an interval motif (the next step is relative to the last sounding pitch).", R::Compiled, "MG-153"));
    v.push_back(c("theme.meter", K::Field, "/themes/*/meter", "METER 4/4", "The meter the theme is written in; where the section has other bars, each written bar is regrouped into one bar.", R::Compiled, "MG-1400"));
    v.push_back(c("transform.semitones", K::Field, "/themes/*/transforms/*/semitones", "TRANSFORM TRANSPOSE 5", "Transposition amount in semitones.", R::Compiled, "MG-153"));
    v.push_back(c("theme.pickup", K::Field, "/themes/*/pickup", "PICKUP 1/4", "The theme's first notes up to this length are its upbeat: the note after it is on beat 1 of the section. With a plan PICKUP at least as long, the first upbeat sounds before bar 1.", R::Compiled, "MG-1478"));
    v.push_back(c("transform.steps", K::Field, "/themes/*/transforms/*/steps", "TRANSFORM DIATONIC 2", "Move by scale steps of the plan's key (C major without KEY).", R::Compiled, "MG-1409"));
    v.push_back(c("transform.axis", K::Field, "/themes/*/transforms/*/axis", "TRANSFORM INVERT F#4", "Mirror pitch of an inversion.", R::Compiled, "MG-153"));
    v.push_back(c("transform.factor", K::Field, "/themes/*/transforms/*/factor", "TRANSFORM AUGMENT 3/2", "Positive rational duration factor of augmentation or diminution.", R::Compiled, "MG-153"));
    v.push_back(c("transform.range", K::Field, "/themes/*/transforms/*/from", "TRANSFORM FRAGMENT 1..2", "1-based inclusive item range kept by a fragment.", R::Compiled, "MG-153"));
    // ---- phrases ----
    v.push_back(c("phrase.declaration", K::Statement, "/phrases/*/name", "PHRASE A { ... }", "Declares a phrase from themes, phrases and rests; engine-less tracks play it with THEME <phrase> (MG-164).", R::Compiled, "MG-153"));
    v.push_back(c("phrase.ref", K::Field, "/phrases/*/items/*/ref", "PHRASE A { MAIN }", "Places a theme or phrase in the phrase.", R::Compiled, "MG-153"));
    v.push_back(c("phrase.item_transform", K::Field, "/phrases/*/items/*/transforms", "PHRASE A { MAIN TRANSPOSE 5 }", "Transforms applied to one referenced item.", R::Compiled, "MG-153"));
    v.push_back(c("phrase.rest", K::Field, "/phrases/*/items/*/rest", "PHRASE A { REST 1/4 }", "Silence of the given duration inside the phrase.", R::Compiled, "MG-153"));
    // ---- tracks ----
    v.push_back(c("track.declaration", K::Statement, "/tracks/*/name", "TRACK LEAD { ... }", "Declares a composition track.", R::Compiled, "MG-147"));
    v.push_back(c("track.engine", K::Field, "/tracks/*/engine", "ENGINE bass_octave", "Registered generator strategy that writes the track's notes per active section.", R::Compiled, "MG-147"));
    v.push_back(c("track.follow_target", K::Field, "/tracks/*/follow/target", "FOLLOW HARMONY main", "Names the harmony or track followed (FOLLOW HARMONY without a name means main); unknown targets and follow cycles are errors (engines follow the plan harmony regardless; an engine-less THEME track realizes FOLLOW HARMONY against the sounding chords, MG-620).", R::Validated, "MG-147"));
    v.push_back(c("track.register_low", K::Field, "/tracks/*/register/low", "REGISTER D2..D3", "Lowest pitch generated notes may use.", R::Compiled, "MG-147"));
    v.push_back(c("track.register_high", K::Field, "/tracks/*/register/high", "REGISTER D2..D3", "Highest pitch generated notes may use.", R::Compiled, "MG-147"));
    v.push_back(c("track.theme", K::Field, "/tracks/*/theme", "THEME MAIN", "Theme or phrase an engine-less track tiles from each active section start (ignored with an ENGINE, which warns mgl.compile.no_effect, MG-1401).", R::Compiled, "MG-147"));
    v.push_back(c("track.variation", K::Field, "/tracks/*/variation", "VARIATION 0.35", "Variation 0..1 (MG-637): round(v/2 x n) engine notes move to neighbouring chord tones within the register (drums: velocity spread up to 20 x v); on theme tracks or at 0 it warns mgl.compile.no_effect.", R::Compiled, "MG-147"));
    v.push_back(c("track.param", K::Field, "/tracks/*/params/*", "PARAM rest = 0.2", "Named engine parameter, validated against the engine's parameter contract and passed to it.", R::Compiled, "MG-147"));
    v.push_back(c("track.sections", K::Field, "/tracks/*/sections", "SECTIONS INTRO, VERSE", "Sections in which the track plays (default: all).", R::Compiled, "MG-147"));
    v.push_back(c("track.channel", K::Field, "/tracks/*/channel", "CHANNEL 2", "MIDI channel 1..16 (human numbering).", R::Compiled, "MG-147"));
    v.push_back(c("track.program", K::Field, "/tracks/*/program", "PROGRAM 33", "General MIDI program 0..127.", R::Compiled, "MG-147"));
    v.push_back(c("track.instrument", K::Field, "/tracks/*/instrument", "INSTRUMENT cello", "Instrument catalog entry: default program and playable range for engines.", R::Compiled, "MG-154"));
    v.push_back(c("track.drum_map", K::Field, "/tracks/*/drum_map/*", "DRUM_MAP 36 38 42", "The notes the kit has; every other note of the finished track is named with its bar (mgl.compile.drum_map). Changes no note.", R::Validated, "MG-1404"));
    v.push_back(c("track.key_change", K::Field, "/tracks/*/key_change", "KEY_CHANGE KEEP", "FOLLOW (default): THEME and PHRASE notes move by the tonic interval from the plan KEY to the key in force (the smaller way); KEEP: they stay as written, and lint.theme.key_mismatch names pitch classes outside the key.", R::Compiled, "MG-3760"));
    v.push_back(c("track.max_leap", K::Field, "/tracks/*/max_leap", "MAX_LEAP 12", "Largest step of the top line in semitones; larger ones in the finished track are named with their bar (mgl.compile.max_leap). Changes no note.", R::Validated, "MG-1404"));
    v.push_back(c("track.density", K::Field, "/tracks/*/density", "DENSITY 0.6", "Arrangement density 0..1: keeps an evenly spread share of each engine cell's notes (MG-164).", R::Compiled, "MG-154"));
    v.push_back(c("override.section", K::Field, "/tracks/*/overrides/*/section", "IN CHORUS { ... }", "Section to which a track override applies.", R::Compiled, "MG-154"));
    v.push_back(c("override.engine", K::Field, "/tracks/*/overrides/*/engine", "IN CHORUS { ENGINE bass_walking }", "Engine used in that section only.", R::Compiled, "MG-154"));
    v.push_back(c("override.theme", K::Field, "/tracks/*/overrides/*/theme", "IN CHORUS { THEME HOOK }", "Theme or phrase the track tiles in that section instead of its THEME or ENGINE (an ENGINE in the same block wins and the THEME warns mgl.compile.no_effect, MG-1401).", R::Compiled, "MG-617"));
    v.push_back(c("override.theme_transforms", K::Field, "/tracks/*/overrides/*/theme_transforms", "IN CHORUS { THEME MAIN TRANSPOSE 5 }", "Phrase-item transforms after the override THEME vary that theme in that section only; the motif keeps its identity and the cell origin names the transforms.", R::Compiled, "MG-2370"));
    v.push_back(c("override.density", K::Field, "/tracks/*/overrides/*/density", "IN CHORUS { DENSITY 0.9 }", "Density in that section only (MG-164).", R::Compiled, "MG-154"));
    v.push_back(c("override.param", K::Field, "/tracks/*/overrides/*/params/*", "IN CHORUS { PARAM rest = 0.5 }", "Engine parameter merged over the track's parameters in that section.", R::Compiled, "MG-154"));
    v.push_back(c("override.variation", K::Field, "/tracks/*/overrides/*/variation", "IN CHORUS { VARIATION 0.4 }", "Variation in that section only (MG-637, as track VARIATION); a muted, theme or unplayed section warns mgl.compile.no_effect.", R::Compiled, "MG-154"));
    v.push_back(c("override.controller", K::Field, "/tracks/*/overrides/*/controllers/*/controller", "IN CHORUS { CC 74 = 20 }", "Controller 0..119 that the track sends at the start of that section; PATCH events at the same beat replace it.", R::Compiled, "MG-1465"));
    v.push_back(c("override.controller_from", K::Field, "/tracks/*/overrides/*/controllers/*/from", "IN CHORUS { CC 74 = 20 }", "Controller value 0..127 at the start of the section.", R::Compiled, "MG-1465"));
    v.push_back(c("override.controller_to", K::Field, "/tracks/*/overrides/*/controllers/*/to", "IN CHORUS { CC 74 = 20 TO 110 }", "Controller value at the end of the section, on a straight line of at most eight events per quarter note. It stays until the plan sets it again.", R::Compiled, "MG-1465"));
    v.push_back(c("override.anchor", K::Field, "/tracks/*/overrides/*/anchors/*/pitch", "IN CHORUS { ANCHOR G4 AT BAR 1 LENGTH 1/4 }", "A note the track keeps in that section; a melody is made around the anchors instead of the track's ENGINE or THEME (1 to 64 in a block).", R::Compiled, "MG-3812"));
    v.push_back(c("override.anchor_at", K::Field, "/tracks/*/overrides/*/anchors/*/at", "IN CHORUS { ANCHOR G4 AT BAR 1 BEAT 2 LENGTH 1/4 }", "Start of the anchor; bar 1 is the first bar of the section.", R::Compiled, "MG-3812"));
    v.push_back(c("override.anchor_length", K::Field, "/tracks/*/overrides/*/anchors/*/length", "IN CHORUS { ANCHOR G4 AT BAR 1 LENGTH 1/4 }", "Length of the anchor; it ends inside the section.", R::Compiled, "MG-3812"));
    v.push_back(c("override.anchor_velocity", K::Field, "/tracks/*/overrides/*/anchors/*/velocity", "IN CHORUS { ANCHOR G4 AT BAR 1 LENGTH 1/4 VELOCITY 110 }", "Velocity of the anchor 1..127 before the dynamics of the section (default 96).", R::Compiled, "MG-3812"));
    v.push_back(c("override.mute", K::Field, "/tracks/*/overrides/*/mute", "IN INTRO { MUTE }", "Silences the track in that section.", R::Compiled, "MG-154"));
    // ---- patches ----
    v.push_back(c("patch.region", K::Statement, "/patches/*/track", "PATCH TRACK LEAD BARS 2..3 { ... }", "Exact edits of a composition track inside bars a..b; all-or-nothing; locked material refused.", R::Compiled, "MG-155"));
    v.push_back(c("patch.pitch", K::Field, "/patches/*/ops/*/pitch", "NOTE C#5 ...", "Pitch of an exact note, or the key of a PRESSURE event.", R::Compiled, "MG-155"));
    v.push_back(c("patch.at", K::Field, "/patches/*/ops/*/at", "NOTE C5 AT BAR 2 BEAT 3/2", "Position of a note, controller, bend or pressure event.", R::Compiled, "MG-155"));
    v.push_back(c("patch.length", K::Field, "/patches/*/ops/*/length", "NOTE C5 AT BAR 2 LENGTH 1/8", "Exact duration of a note.", R::Compiled, "MG-155"));
    v.push_back(c("patch.velocity_arg", K::Field, "/patches/*/ops/*/velocity", "NOTE C5 AT BAR 2 LENGTH 1/8 VELOCITY 96", "Velocity 1..127 of a note, or the new velocity of a VELOCITY operation.", R::Compiled, "MG-155"));
    v.push_back(c("patch.controller", K::Field, "/patches/*/ops/*/controller", "CC 64 = 127 AT BAR 3", "Controller number 0..127 of a CC event.", R::Compiled, "MG-155"));
    v.push_back(c("patch.value", K::Field, "/patches/*/ops/*/value", "BEND -200 AT BAR 3", "Controller or pressure value 0..127, or pitch bend -8192..8191.", R::Compiled, "MG-155"));
    // ---- notations ----
    v.push_back(c("notation.duration", K::Notation, "duration", "1/4", "Fraction of a whole note; terms 1..65536, reduced denominator a power of two.", R::Compiled, "MG-147"));
    v.push_back(c("notation.dots", K::Notation, "duration=dots", "1/4.", "Each dot adds half of the previous value (at most two).", R::Compiled, "MG-147"));
    v.push_back(c("notation.tuplet", K::Notation, "duration=tuplet", "1/8t3:2", "Tuplet ratio: actual notes in the time of normal ones.", R::Compiled, "MG-147", {"1/8t", "1/8t3"}));
    v.push_back(c("notation.pitch", K::Notation, "pitch", "F#4", "Scientific pitch notation, C4 = MIDI 60; spelling preserved.", R::Compiled, "MG-147"));

    // ---- enumerated values (each distinct semantics; the enumerated field itself is not counted) ----
    auto values = [&](const char* group, const char* json, const char* textPrefix, R r, const char* since,
                      std::initializer_list<std::pair<const char*, std::string>> items) {
        for (const auto& [value, meaning] : items)
            v.push_back(ConstructInfo{std::string(group) + "." + value, K::Value, std::string(json) + "=" + value,
                                      std::string(textPrefix) + upper(value), meaning, r, since, {std::string(textPrefix) + value}});
    };
    // MG-637: every second statement of a tiled theme is developed (SEQUENTIAL: statement k moves k mod 3 scale steps);
    // NONE, an unplayed theme or a single statement per section warns mgl.compile.no_effect.
    values("development", "/themes/*/development", "DEVELOPMENT ", R::Recorded, "MG-147", {{"none", "Use the theme as written (no effect; warns mgl.compile.no_effect)."}});
    values("development", "/themes/*/development", "DEVELOPMENT ", R::Compiled, "MG-147",
           {{"sequential", "Statement k is transposed by k mod 3 scale steps."},
            {"inversion", "Every second statement mirrors its intervals diatonically around the first pitch."},
            {"retrograde", "Every second statement is played backwards."},
            {"retrograde_inversion", "Every second statement is mirrored and played backwards."},
            {"augmentation", "Every second statement doubles its durations."},
            {"diminution", "Every second statement halves its durations."},
            {"fragmentation", "Every second statement keeps its first half."}});
    // MG-1518: the chords of ENGINE tracks that play chords; without such a track it warns mgl.compile.no_effect.
    values("voicing", "/harmonies/*/voicing", "VOICING ", R::Compiled, "MG-152",
           {{"close", "Chord tones within one octave below the highest."},
            {"open", "Close, with the second voice from the bottom an octave higher."},
            {"drop2", "Close, with the second voice from the top an octave lower."},
            {"drop3", "Close, with the third voice from the top an octave lower (three voices: the second and the third, MG-2035)."},
            {"spread", "Close, with the lowest voice an octave lower."}});
    values("cadence", "/harmonies/*/cadences/*/type", "CADENCE ", R::Validated, "MG-152",
           {{"authentic", "The cadence bar must move dominant to tonic (mgl.harm.cadence_mismatch otherwise); the melody lands on the tonic by step."},
            {"half", "The cadence bar must end on the dominant; the melody lands on its root or fifth."},
            {"plagal", "The cadence bar must move subdominant to tonic; the melody lands on the tonic."},
            {"deceptive", "The cadence bar must move dominant to a chord other than the tonic; the melody lands on the tonic by step."}});
    values("transform", "/themes/*/transforms/*/op", "TRANSFORM ", R::Compiled, "MG-153",
           {{"transpose", "Shifts every pitch by SEMITONES."},
            {"invert", "Mirrors pitches around AXIS."},
            {"retrograde", "Reverses the order of items."},
            {"augment", "Multiplies durations by FACTOR."},
            {"diminish", "Divides durations by FACTOR."},
            {"fragment", "Keeps items FROM..TO."},
            {"diatonic", "Shifts every pitch by STEPS of the plan's key."}});
    values("patch_op", "/patches/*/ops/*/op", "", R::Compiled, "MG-155",
           {{"clear", "Removes notes, controllers or both inside the region."},
            {"note", "Adds one exact note."},
            {"velocity", "Sets the velocity of every unlocked note in the region."},
            {"articulation", std::string("Marks every unlocked note in the region: ") + kMarkOnlyText},
            {"cc", "Adds one controller event."},
            {"bend", "Adds one pitch-bend event."},
            {"pressure", "Adds one channel pressure event, or with a pitch one poly pressure event for that key (MG-1393)."}});
    values("clear_target", "/patches/*/ops/*/target", "CLEAR ", R::Compiled, "MG-155",
           {{"notes", "CLEAR removes notes only."}, {"controls", "CLEAR removes controller, bend and pressure events only."}, {"all", "CLEAR removes notes and controls (text CLEAR without a target)."}});
    values("articulation", "/patches/*/ops/*/articulation", "ARTICULATION ", R::Compiled, "MG-155",
           {{"normal", "No mark."},  // MG-4839: the others are marks only; nothing here may promise another sound
            {"staccato", std::string("Staccato, ") + kMarkOnlyText},
            {"legato", std::string("Legato, ") + kMarkOnlyText},
            {"accent", std::string("Accent, ") + kMarkOnlyText},
            {"tenuto", std::string("Tenuto, ") + kMarkOnlyText},
            {"marcato", std::string("Marcato, ") + kMarkOnlyText}});
    values("follow", "/tracks/*/follow/kind", "FOLLOW ", R::Validated, "MG-147",
           {{"harmony", "The target must name a declared harmony (mgl.sem.unknown_reference otherwise)."},
            {"track", "The target must name another track; follow cycles are errors (mgl.sem.cycle)."}});
    values("follow_mode", "/tracks/*/follow/mode", "FOLLOW HARMONY main ", R::Compiled, "MG-620",
           {{"snap", "Default on a THEME track: strong-beat theme notes (beat 1, and beat 3 in 4/4) that are not chord tones move to the nearest chord tone."},
            {"transpose", "Every theme note moves by the scale steps from the key tonic to the sounding chord's root (smallest move; chromatic roots move by semitones)."},
            {"relative", "MG-2592: theme notes on the tonic triad or its diatonic seventh keep that role in the sounding chord (A major turns C E G into A C# E); other notes keep their scale steps from the preceding role note."}});
    // Track roles: score roles with role defaults (instrument program/range, drum channel 10), validated against TrackRole.
    for (int i = 0; i <= static_cast<int>(TrackRole::Other); ++i) {
        const auto role = static_cast<TrackRole>(i);
        const std::string name = roleName(role);
        const auto& inst = theory::defaultInstrumentFor(role);
        std::string meaning = "Score track role '" + name + "'; default instrument " + inst.name + " (GM program " + std::to_string(inst.program) + ")";
        if (role == TrackRole::Drums || role == TrackRole::Percussion) meaning += "; MIDI channel 10 and program 0 by default";
        meaning += "; engines declare which roles they suit.";
        v.push_back(ConstructInfo{"role." + name, K::Value, "/tracks/*/role=" + name, "ROLE " + upper(name), meaning, R::Compiled, "MG-147", {"ROLE " + name}});
    }
    return v;
}
}  // namespace

const std::vector<ConstructInfo>& constructCatalog() {
    static const std::vector<ConstructInfo> catalog = build();
    return catalog;
}

const ConstructInfo* findConstruct(const std::string& id) {
    for (const auto& e : constructCatalog()) if (e.id == id) return &e;
    return nullptr;
}

std::size_t countedConstructs() {
    std::size_t n = 0;
    for (const auto& e : constructCatalog()) n += e.realization != Realization::Recorded;
    return n;
}

std::string coverageMatrix() {
    std::size_t compiled = 0, validated = 0, recorded = 0;
    for (const auto& e : constructCatalog()) {
        compiled += e.realization == Realization::Compiled;
        validated += e.realization == Realization::Validated;
        recorded += e.realization == Realization::Recorded;
    }
    auto esc = [](const std::string& s) {
        std::string r;
        for (char ch : s) { if (ch == '|') r += "\\|"; else r += ch; }
        return r;
    };
    std::string out = "# MGL 1 construct coverage matrix\n\n";
    out += "Generated by `midigenesis mgl coverage` (MG-164) from the core catalog. " + std::to_string(constructCatalog().size()) +
           " constructs: " + std::to_string(compiled) + " compiled, " + std::to_string(validated) + " validated, " + std::to_string(recorded) +
           " recorded. Counted (compiled + validated): " + std::to_string(countedConstructs()) +
           ". Aliases are listed and never counted; enumerated fields count their values. Every row is exercised by "
           "tests/unit/test_mgl_coverage.cpp.\n\n";
    out += "| id | kind | realization | text | JSON identity | semantics | since | aliases |\n|---|---|---|---|---|---|---|---|\n";
    for (const auto& e : constructCatalog()) {
        std::string al;
        for (const auto& a : e.aliases) al += (al.empty() ? "" : ", ") + ("`" + esc(a) + "`");
        out += "| " + e.id + " | " + constructKindName(e.kind) + " | " + realizationName(e.realization) + " | `" + esc(e.text) + "` | `" + esc(e.json) +
               "` | " + esc(e.semantics) + " | " + e.since + " | " + al + " |\n";
    }
    return out;
}

}  // namespace mg::mgl
