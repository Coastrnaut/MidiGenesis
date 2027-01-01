// Model-facing MGL examples and reference (MG-163). All plans are original material written for MidiGenesis (no copied songs,
// melodies or lyrics, no artist imitation); each is canonical formatText output and is proven by tests/unit/test_mgl_schema.cpp.
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/reference_coverage.h"

#include "midigenesis/mgl/schema.h"

namespace mg::mgl {

const std::vector<ModelExample>& modelExamples() {
    static const std::vector<ModelExample> examples = {
        {"minimal_form", "Two sections, one chord loop, bass and piano engines over the harmony.",
         R"MGL(MGL 1
COMPOSITION "Minimal form"
KEY A_MINOR
TEMPO 96
METER 4/4
SECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }
SECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }
HARMONY main { Am | F | C | G }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO }
)MGL"},
        {"roman_harmony", "Roman numerals in the key, a final authentic cadence (validated) and a modulation at bar 5.",
         R"MGL(MGL 1
COMPOSITION "Roman numerals and a cadence"
KEY G_MAJOR
TEMPO 84
SECTION A 8 BARS { HARMONY walk }
HARMONY walk { I | vi | ii | V7 | I | IV | V7 | I; CADENCE AUTHENTIC; MODULATE D_MAJOR AT BAR 5 }
TRACK PAD { ENGINE pad_voice_led; ROLE PAD }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER G1..G2 }
)MGL"},
        {"theme_development", "A written motif and a derived answer (transposed, then reversed), each on its own section.",
         R"MGL(MGL 1
COMPOSITION "Theme and answer"
KEY E_DORIAN
TEMPO 108
SECTION CALL 4 BARS
SECTION ANSWER 4 BARS
THEME MAIN { MOTIF E4 G4 A4 R B4 A4; RHYTHM 1/4 1/8 1/8 1/4 1/8 1/8 }
THEME REPLY FROM MAIN { TRANSFORM TRANSPOSE 5; TRANSFORM RETROGRADE }
TRACK LEAD { ROLE LEAD; THEME MAIN; SECTIONS CALL }
TRACK ECHO { ROLE LEAD; THEME REPLY; SECTIONS ANSWER }
)MGL"},
        {"phrase_building", "An interval motif (steps in semitones) and a phrase assembled from it, played by a track.",
         R"MGL(MGL 1
COMPOSITION "Phrase from a cell"
KEY D_MINOR
TEMPO 120
SECTION A 4 BARS
THEME CELL { INTERVALS D5 -2 -1 3; RHYTHM 1/8 1/8 1/8 1/8 }
PHRASE LINE { CELL; REST 1/4; CELL TRANSPOSE -2; REST 1/4 }
TRACK LEAD { ROLE LEAD; THEME LINE }
)MGL"},
        {"arrangement_overrides", "Section-specific strategies: muted intro parts, a different lead engine and parameter in the drop, instruments by name.",
         R"MGL(MGL 1
COMPOSITION "Arrangement by section"
KEY C_MINOR
TEMPO 124
SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.2 TO 0.5 }
SECTION DROP 8 BARS { TYPE CHORUS; ENERGY 0.9 }
HARMONY main { Cm | Ab | Eb | Bb }
TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS; IN INTRO { MUTE } }
TRACK BASS { ENGINE bass_octave; ROLE BASS; INSTRUMENT electric_bass }
TRACK LEAD { ENGINE contour_arch; ROLE LEAD; SECTIONS DROP; INSTRUMENT synth_lead; IN DROP { ENGINE contour_wave; PARAM rest = 0.1 } }
TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; IN INTRO { MUTE } }
)MGL"},
        {"exact_notes", "Exact notes, a triplet, articulation, sustain pedal and pitch bend written as a patch.",
         R"MGL(MGL 1
COMPOSITION "Exact notes"
TEMPO 100
SECTION A 2 BARS
TRACK LEAD { ROLE LEAD; PROGRAM 73 }
PATCH TRACK LEAD BARS 1..2 { NOTE C5 AT BAR 1 LENGTH 1/4 VELOCITY 96; NOTE E5 AT BAR 1 BEAT 2 LENGTH 1/8 ARTICULATION STACCATO; NOTE G5 AT BAR 1 BEAT 5/2 LENGTH 1/8t3:2; NOTE C6 AT BAR 2 LENGTH 1/2.; CC 64 = 127 AT BAR 2; BEND 512 AT BAR 2 BEAT 3 }
)MGL"},
        {"meter_and_tempo", "A 3/4 section followed by a faster 6/8 section at a higher resolution.",
         R"MGL(MGL 1
COMPOSITION "Changing meter and tempo"
PPQ 960
KEY F_MAJOR
TEMPO 90
TEMPO 112 AT BAR 5
METER 3/4
METER 6/8 AT BAR 5
SECTION WALTZ 4 BARS
SECTION JIG 4 BARS
HARMONY main { F | C7 | F | Bb | F | C7 | F | F }
TRACK BASS { ENGINE bass_octave; ROLE BASS }
TRACK KEYS { ENGINE comp_block; ROLE PIANO }
)MGL"},
        // MG-831 (RP-178 F4-04): sections and themes start at bar 1, so the pickup note is written with PATCH on bar 0.
        {"pickup_melody", "A quarter-note pickup patched into bar 0, a theme track and a pad.",
         R"MGL(MGL 1
COMPOSITION "Pickup into the melody"
PICKUP 1/4
KEY Bb_MAJOR
TEMPO 72
SECTION A 4 BARS
HARMONY main { Bb | Eb | F | Bb }
THEME TUNE { MOTIF D5 C5 Bb4 G4 A4 C5 Bb4; RHYTHM 1/2. 1/4 1/2 1/2 1/2. 1/4 1/1 }
TRACK MELODY { ROLE LEAD; REGISTER F4..F5; THEME TUNE }
TRACK PAD { ENGINE pad_voice_led; ROLE PAD }
PATCH TRACK MELODY BAR 0 { NOTE F4 AT BAR 0 BEAT 4 LENGTH 1/4 }
)MGL"},
    };
    return examples;
}

namespace {

// MG-3792: the examples above whose plan check or lint warned, corrected with the same id, purpose and teaching point (mostly a
// missing REGISTER). Only modelReferenceLintClean() shows them: the prompts of plan prompt versions 1..3, 5 and 6 keep the text above.
const std::vector<ModelExample>& lintCleanReplacements() {
    static const std::vector<ModelExample> v = {
        {"minimal_form", "",
         R"MGL(MGL 1
COMPOSITION "Minimal form"
KEY A_MINOR
TEMPO 96
METER 4/4
SECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }
SECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }
HARMONY main { Am | F | C | G }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..G4 }
)MGL"},
        {"roman_harmony", "",
         R"MGL(MGL 1
COMPOSITION "Roman numerals and a cadence"
KEY G_MAJOR
TEMPO 84
SECTION A 8 BARS { HARMONY walk }
HARMONY walk { I | vi | ii | V7 | I | IV | V7 | I; CADENCE AUTHENTIC; MODULATE D_MAJOR AT BAR 5 }
TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4 }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER G1..G2 }
)MGL"},
        {"theme_development", "",
         R"MGL(MGL 1
COMPOSITION "Theme and answer"
KEY E_DORIAN
TEMPO 108
SECTION CALL 4 BARS
SECTION ANSWER 4 BARS
THEME MAIN { MOTIF E4 G4 A4 R B4 A4; RHYTHM 1/4 1/8 1/8 1/4 1/8 1/8 }
THEME REPLY FROM MAIN { TRANSFORM TRANSPOSE 7; TRANSFORM RETROGRADE }
TRACK LEAD { ROLE LEAD; THEME MAIN; SECTIONS CALL }
TRACK ECHO { ROLE LEAD; THEME REPLY; SECTIONS ANSWER }
)MGL"},
        {"phrase_building", "",
         R"MGL(MGL 1
COMPOSITION "Phrase from a cell"
KEY D_MINOR
TEMPO 120
SECTION A 4 BARS
THEME CELL { INTERVALS D5 -2 -1 3; RHYTHM 1/8 1/8 1/8 1/8 }
PHRASE LINE { CELL; REST 1/2; CELL TRANSPOSE -2; REST 1/2 }
TRACK LEAD { ROLE LEAD; THEME LINE }
)MGL"},
        {"arrangement_overrides", "",
         R"MGL(MGL 1
COMPOSITION "Arrangement by section"
KEY C_MINOR
TEMPO 124
SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.2 TO 0.5 }
SECTION DROP 8 BARS { TYPE CHORUS; ENERGY 0.9 }
HARMONY main { Cm | Ab | Eb | Bb }
TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS; IN INTRO { MUTE } }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3; INSTRUMENT electric_bass }
TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C5; SECTIONS DROP; INSTRUMENT synth_lead; IN DROP { ENGINE contour_wave; PARAM rest = 0.1 } }
TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER A5..A6; IN INTRO { MUTE } }
)MGL"},
        {"meter_and_tempo", "",
         R"MGL(MGL 1
COMPOSITION "Changing meter and tempo"
PPQ 960
KEY F_MAJOR
TEMPO 90
TEMPO 112 AT BAR 5
METER 3/4
METER 6/8 AT BAR 5
SECTION WALTZ 4 BARS
SECTION JIG 4 BARS
HARMONY main { F | C7 | F | Bb | F | C7 | F | F }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER F1..F2 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..G4 }
)MGL"},
        {"pickup_melody", "",
         R"MGL(MGL 1
COMPOSITION "Pickup into the melody"
PICKUP 1/4
KEY Bb_MAJOR
TEMPO 72
SECTION A 4 BARS
HARMONY main { Bb | Eb | F | Bb }
THEME TUNE { MOTIF D5 C5 Bb4 G4 A4 C5 Bb4; RHYTHM 1/2. 1/4 1/2 1/2 1/2. 1/4 1/1 }
TRACK MELODY { ROLE LEAD; REGISTER F4..F5; THEME TUNE }
TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..E4 }
PATCH TRACK MELODY BAR 0 { NOTE F4 AT BAR 0 BEAT 4 LENGTH 1/4 }
)MGL"},
    };
    return v;
}

}  // namespace

const std::vector<ModelExample>& modelExamplesLintClean() {
    static const std::vector<ModelExample> examples = [] {
        std::vector<ModelExample> v = modelExamples();
        for (auto& e : v)
            for (const auto& fixed : lintCleanReplacements())
                if (fixed.id == e.id) e.text = fixed.text;
        return v;
    }();
    return examples;
}

namespace {

std::string referenceText(const std::string& origin, const std::vector<ModelExample>& examples, int revision = kMglSchemaRevision,
                          const char* schemaSha256 = kMglSchemaSha256) {
    std::string r;
    r += "# MGL 1 quick reference\n\n";
    r += origin + " Schema `" + std::string(kMglSchemaId) + "` revision " +
         std::to_string(revision) + ", sha256 `" + schemaSha256 + "` (`midigenesis mgl schema`).\n\n";
    r += "## Rules\n\n";
    r += "- A plan states intent and structure; the compiler makes the notes. Text starts with `MGL 1`; JSON is\n"
         "  `{\"mgl_version\": 1, ...}` and matches the schema.\n";
    r += "- One statement per line, in this order: COMPOSITION, GENRE, STYLE, PPQ, PICKUP, KEY, TEMPO, METER, SECTION, HARMONY, THEME,\n"
         "  PHRASE, TRACK, PATCH. Block items are separated by `;`. `//` starts a comment.\n";
    r += "- Names are identifiers (`[A-Za-z_][A-Za-z0-9_]*`, at most 64). Keywords and enum words are uppercase in text.\n";
    r += "- Pitches use scientific notation (`C4` = middle C, `F#3`, `Bb2`); `R` is a rest in a MOTIF.\n";
    r += "- Durations are fractions of a whole note: `1/4`, `1/8.` (dotted), `1/8t3:2` (triplet).\n";
    r += "- Positions are `AT BAR n [BEAT b]` with 1-based bars and beats (`BEAT 5/2` = mid beat 2).\n";
    r += "- KEY is `TONIC_MODE` (`D_MINOR`, `F#_DORIAN`). HARMONY bars are separated by `|`; chords in one bar split it;\n"
         "  roman numerals (`ii`, `V7/V`, `bVII`) resolve in the key; `[ ... ] x2` repeats; `LOCK BARS a..b` keeps those\n"
         "  bars from tool and agent changes.\n";
    r += "- `TEMPO 96` (or `TEMPO 96 BPM`) sets the tempo; `TEMPO 112 AT BAR 5` changes it.\n";
    r += "- `SECTION name N BARS { TYPE ...; ENERGY a [TO b]; TENSION t; HARMONY name }` sets the form from bar 1, in order.\n"
         "  TENSION t (0..1, 0.5 neutral) shapes ENGINE notes: above 0.5 louder and more dissonant, below softer, nearer\n"
         "  chord tones; tension.curve_correlation measures it.\n";
    r += "- TRACK uses a registered ENGINE (generator) or plays a THEME or PHRASE, shaped by ROLE, REGISTER, INSTRUMENT, CHANNEL,\n"
         "  PROGRAM, PARAM, SECTIONS, DENSITY (0..1, thins engine notes) and `IN <SECTION> { ENGINE ...; THEME ...; PARAM ...;\n"
         "  DENSITY ...; MUTE }` (`IN CHORUS { THEME HOOK }` switches to a chorus theme). A track with no engine or theme stays\n"
         "  empty unless patched. Engines follow the plan harmony.\n";
    if (revision <= 10)  // the words that the scoped requests were registered with
        r += "- `FOLLOW HARMONY [name [SNAP|TRANSPOSE]]` on a THEME track fits the theme to the sounding chords: SNAP (default) moves\n"
             "  strong-beat notes to the nearest chord tone, TRANSPOSE follows each chord root. A theme whose length does not fit\n"
             "  its section's harmony loop warns mgl.compile.theme_loop.\n";
    else  // MG-2592 T016; not longer than the words before it: plan prompt v3 has a byte budget
        r += "- `FOLLOW HARMONY [name [SNAP|TRANSPOSE|RELATIVE]]` fits a THEME track to the chords: SNAP (default) moves strong-beat\n"
             "  notes to the nearest chord tone, TRANSPOSE follows each root, RELATIVE keeps each chord role. A theme that does\n"
             "  not fit its harmony loop warns mgl.compile.theme_loop.\n";
    r += "- `ENERGY a TO b` ramps velocities across the section; `VARIATION v` (track or IN block, ENGINE material only)\n"
         "  moves about v/2 of the notes to nearby chord tones; `DEVELOPMENT` develops every second statement of a\n"
         "  theme (SEQUENTIAL: each a scale step further). `THEME T { METER 4/4; ... }` names the theme's own\n"
         "  meter, so a section in 3/4 regroups its bars.\n";
    r += "- `GENRE POP` (an id of `midigenesis presets`) fills missing ENGINE and INSTRUMENT.\n";
    r += "- `STYLE LOFI` (a free word) changes no note.\n";
    r += "- CADENCE (checked against the chords) shapes ENGINE notes at the goal bar's last chord: melody arrival and\n"
         "  approach, bass roots, top voice of chords and pads. VOICING CLOSE|OPEN|DROP2|DROP3|SPREAD shapes chords of ENGINE\n"
         "  tracks (else `mgl.compile.no_effect`). FOLLOW on ENGINE tracks and FOLLOW TRACK are recorded only (with a note). Prefer the\n"
         "  realized constructs of the examples; `midigenesis mgl coverage` lists every construct.\n";
    r += "- PATCH TRACK t BARS a..b { CLEAR [NOTES|CONTROLS|ALL]; NOTE ...; CC ...; BEND ...; PRESSURE ... } writes exact events in order\n"
         "  (CLEAR alone = ALL); locked material stays.\n";
    r += "- PICKUP adds bar 0; sections and themes start at bar 1, so write pickup notes with PATCH on BAR 0 (a 1/4 pickup\n"
         "  in 4/4 is BEAT 4, see pickup_melody); otherwise validation warns `mgl.compile.pickup_empty`.\n";
    r += "- One plan and seed always give the same MIDI. Never include URLs, paths, code or copied music.\n\n";
    r += "## Examples\n\n";
    for (const auto& e : examples) {
        r += "### " + e.id + "\n\n" + e.purpose + "\n\n```mgl\n" + e.text + "```\n\n";
    }
    return r;
}

}  // namespace

std::string modelReference() { return referenceText("Generated by `midigenesis mgl examples` (MG-163).", modelExamples()); }

std::string modelReferenceRevision10() {
    return referenceText("Generated by `midigenesis mgl examples` (MG-163).", modelExamples(), 10, kMglSchemaSha256Revision10);
}

std::string modelReferenceLintClean() { return referenceText("Every example passes `midigenesis mgl validate --lint` (MG-3792).", modelExamplesLintClean()); }

// MG-2689: the statements the model reference leaves to docs/mgl/grammar.md (data for the completeness check only).
const std::vector<GrammarPageOnlyStatement>& referenceGrammarPageOnly() {
    static const std::string why = "kept out of the plan prompt for its byte budget; described in docs/mgl/grammar.md";
    static const std::vector<GrammarPageOnlyStatement> list = {{"CHANNELS", why}, {"ARRANGE", why}, {"SCALE", why}, {"TUNING", why},
                                                                       {"CUE", why}};  // CUE: grammar revision 9 (MG-2339), after the spec
    return list;
}

}  // namespace mg::mgl
