// Machine-readable MGL 1 text grammar (MG-724, R6-166): one production table, three generated forms (EBNF, JSON grammar,
// JSON Schema of the grammar format). The table mirrors parser.cpp (recursive descent) and lexer.cpp; the conformance test
// core.r6_mgl_grammar_conformance proves that every lexer keyword is covered and every sentence below parses.
// Change the table, bump nothing else, then regenerate docs/mgl/grammar/ with `midigenesis mgl grammar [--json|--schema]
// --out ...`; a change of the output format bumps kMglGrammarRevision. Part of mg_core: no Qt, no I/O.
#include "midigenesis/mgl/grammar_export.h"

#include <algorithm>
#include <set>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/lexer.h"

namespace mg::mgl {
namespace {

using Strings = std::vector<std::string>;
using Limits = std::map<std::string, std::string>;

const char* const kOnce = "once";
const char* const kOncePerDocument = "once_per_document";
const char* const kRepeatable = "repeatable";

const char* const kStmt = "MGL 1\n%s\n";

std::vector<GrammarProduction> buildProductions() {
    std::vector<GrammarProduction> v;
    auto add = [&](GrammarProduction p) { v.push_back(std::move(p)); };

    // ---- start symbols and statements ----
    add({"document", "start", R"("MGL" , Integer , { ";" | statement })", "Document",
         {"mgl.parse.missing_header", "mgl.parse.unsupported_version", "mgl.parse.unexpected_token", "mgl.parse.expected"},
         {"mgl.compile.no_sections", "mgl.sem.duplicate_name"},
         {{"MGL", kOncePerDocument}}, "%s",
         {"MGL 1\nTEMPO 90; KEY C_MAJOR\nSECTION A 4 BARS", "MGL 1;"},
         "A plan: the header MGL 1 first, then statements separated by line breaks or ';'."});
    add({"statement", "statement",
         "composition | genre | style | channels | arrange | ppq | pickup | tempo | cue | key | scale | tuning | meter | section | harmony | theme | phrase | track | patch", "",
         {"mgl.parse.unexpected_token", "mgl.parse.duplicate_statement"}, {}, {}, kStmt,
         {"PPQ 480", "TEMPO 120"},
         "Canonical order written by `mgl format`: COMPOSITION, GENRE, STYLE, CHANNELS, ARRANGE, PPQ, PICKUP, KEY, SCALE, TUNING, TEMPO, CUE, METER, SECTION, HARMONY, THEME, PHRASE, TRACK, PATCH."});
    add({"composition", "statement", R"("COMPOSITION" , String)", "Document", {"mgl.parse.duplicate_statement", "mgl.parse.expected"},
         {"mgl.schema.string_length"}, {{"COMPOSITION", kOncePerDocument}}, kStmt, {"COMPOSITION \"Night Bus\""},
         "The title (1..256 bytes)."});
    add({"genre", "statement", R"('GENRE' , word)", "Document", {"mgl.parse.duplicate_statement", "mgl.parse.expected", "mgl.parse.bad_enum"},
         {"mgl.sem.unknown_genre"}, {{"GENRE", kOncePerDocument}}, kStmt, {"GENRE POP"},
         "The stated genre, an id of `midigenesis presets`; at most once. A track with no ENGINE, THEME, IN material or PATCH takes the "
         "preset's engine for its role, and a track with no INSTRUMENT or PROGRAM its instrument (note mgl.compile.genre_default)."});
    add({"style", "statement", R"('STYLE' , word)", "Document", {"mgl.parse.duplicate_statement", "mgl.parse.expected", "mgl.parse.bad_enum"},
         {"mgl.sem.bad_style"}, {{"STYLE", kOncePerDocument}}, kStmt, {"STYLE LOFI"},
         "MG-1959: the stated style, a free word of 1 to 32 letters, digits or underscores; at most once. It is recorded "
         "and changes no note; `mgl validate --brief` compares it with the brief genre."});
    add({"channels", "statement", R"('CHANNELS' , 'REPEAT')", "Document", {"mgl.parse.duplicate_statement", "mgl.parse.expected"},
         {}, {{"CHANNELS", kOncePerDocument}}, kStmt, {"CHANNELS REPEAT"},
         "For a file that a DAW plays: more than 15 melodic tracks share the melodic channels; at most once."});
    add({"arrange", "statement", R"('ARRANGE' , "ENERGY")", "Document", {"mgl.parse.duplicate_statement", "mgl.parse.expected"},
         {"mgl.compile.energy_arranged"}, {{"ARRANGE", kOncePerDocument}}, kStmt, {"ARRANGE ENERGY"},
         "Section ENERGY also shapes the arrangement: support roles rest below 0.4 (PARAM energy_entry sets a track's own entry), pitched tracks keep fewer onsets below 0.5 and get strong-beat octave doublings from 0.7; at most once (MG-3756)."});
    add({"ppq", "statement", R"("PPQ" , Integer)", "Document", {"mgl.parse.duplicate_statement", "mgl.parse.expected"},
         {"mgl.time.ppq", "mgl.time.ppq_indivisible"}, {{"PPQ", kOncePerDocument}}, kStmt, {"PPQ 960"},
         "Pulses per quarter note."});
    add({"pickup", "statement", R"("PICKUP" , duration)", "Document", {"mgl.parse.duplicate_statement", "mgl.parse.bad_duration"},
         {"mgl.time.pickup_too_long", "mgl.time.pickup_unrepresentable", "mgl.compile.pickup_empty"}, {{"PICKUP", kOncePerDocument}},
         kStmt, {"PICKUP 1/8"}, "Anacrusis before bar 1 (bar 0)."});
    add({"tempo", "statement", R"("TEMPO" , number , [ "BPM" ] , [ "AT" , position ])", "TempoStmt", {"mgl.parse.expected"},
         {"mgl.time.tempo_range"}, {{"TEMPO", kRepeatable}}, kStmt, {"TEMPO 96 BPM", "TEMPO 104 AT BAR 3 BEAT 3"},
         "Without AT the starting tempo; BPM is an optional unit word."});
    add({"cue", "statement", R"('CUE' , number , 'SECONDS')", "Document", {"mgl.parse.duplicate_statement", "mgl.parse.expected"},
         {"mgl.sem.range", "mgl.cue.unreachable"}, {{"CUE", kOncePerDocument}}, kStmt, {"CUE 42.5 SECONDS"},
         "MG-2339: the cue length in seconds (0 < n <= 3600, at most 3 decimals), before the first SECTION; at most once. One tempo "
         "change at the first bar of the last section makes the song end on the cue (within 1 ms); it must stay within 15% of the "
         "tempo there (mgl.cue.unreachable names the tempo and a bar count that fits). Bar counts and earlier tempos stay."});
    add({"key", "statement", R"("KEY" , tonic_mode)", "KeySpec", {"mgl.parse.duplicate_statement", "mgl.parse.bad_key"},
         {"mgl.sem.unknown_scale", "mgl.sem.unknown_pitch_class"}, {{"KEY", kOncePerDocument}}, kStmt, {"KEY F#_DORIAN"},
         "Tonic and mode joined by '_'."});
    add({"scale", "statement", R"('SCALE' , word)", "Document", {"mgl.parse.duplicate_statement", "mgl.parse.expected", "mgl.parse.bad_enum"},
         {"mgl.sem.unknown_scale"}, {{"SCALE", kOncePerDocument}}, kStmt, {"SCALE BLUES"},
         "The scale the engines use on the tonic of KEY; chord numerals and key changes keep to KEY."});
    add({"tuning", "statement", R"('TUNING' , word , number , { number })", "TuningStmt", {"mgl.parse.duplicate_statement", "mgl.parse.expected", "mgl.parse.bad_enum"},
         {"mgl.sem.bad_tuning_name", "mgl.sem.tuning_length", "mgl.sem.tuning_value", "mgl.compile.tuning_channels", "mgl.compile.tuning_between", "mgl.compile.tuning_export_only", "mgl.compile.tuning_kept"},
         {{"TUNING", kOncePerDocument}}, kStmt, {"TUNING EDO19 0 189.474 378.947 505.263 694.737 884.211 1073.684"},
         "MG-1424: the cents of each degree of the scale in use above the tonic (or 12 values, one per semitone), first 0; at most once. "
         "The exported MIDI plays it with pitch bends on separate channels; the built-in sound does not."});
    add({"meter", "statement", R"("METER" , Fraction , [ "AT" , "BAR" , Integer ])", "MeterStmt", {"mgl.parse.bad_meter", "mgl.parse.expected"},
         {"mgl.time.meter_range", "mgl.time.meter_bar"}, {{"METER", kRepeatable}}, kStmt, {"METER 4/4", "METER 7/8 AT BAR 5"},
         "Digits only (6/8, not 6/8.)."});
    add({"section", "statement", R"("SECTION" , name , Integer , ( "BARS" | "BAR" ) , [ "{" , { ";" | section_item } , "}" ])", "SectionStmt",
         {"mgl.parse.expected", "mgl.parse.unclosed_block", "mgl.parse.unexpected_token"},
         {"mgl.sem.duplicate_name", "mgl.sem.range", "mgl.compile.locked_section"}, {{"SECTION", kRepeatable}}, kStmt,
         {"SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.2 TO 0.6 }", "SECTION OUTRO 1 BAR"},
         "Sections run in order from bar 1 and define the form."});
    add({"section_item", "item", R"("TYPE" , word | "ENERGY" , number , [ "TO" , number ] | "TENSION" , number | "HARMONY" , name | section_velocity | section_level | section_ending)",
         "SectionStmt", {"mgl.parse.duplicate_item", "mgl.parse.expected"}, {"mgl.sem.range", "mgl.sem.contradiction", "mgl.sem.unknown_reference"},
         {{"TYPE", kOnce}, {"ENERGY", kOnce}, {"TENSION", kOnce}, {"HARMONY", kOnce}}, "MGL 1\nSECTION A 4 BARS { %s }\n",
         {"TYPE VERSE", "ENERGY 0.2 TO 0.6", "TENSION 0.7", "VELOCITY 50 TO 100", "BAR 3 INTENSITY 0.2", "BARS 1..2 POLYPHONY 1", "HARMONY main"},
         "ENERGY a TO b ramps velocities; TENSION 0..1 (0.5 neutral); HARMONY selects a named harmony (default main)."});
    add({"section_ending", "item", R"('ENDING' , ( 'HIT' , [ "AT" , "BEAT" , beat ] | 'FADE' , [ Integer , ( "BARS" | "BAR" ) ] ))", "SectionStmt",
         {"mgl.parse.duplicate_item", "mgl.parse.expected"}, {"mgl.sem.ending_not_last", "mgl.sem.range", "mgl.sem.contradiction", "mgl.compile.ending"},
         {{"ENDING", kOnce}}, "MGL 1\nSECTION A 4 BARS { %s }\n", {"ENDING HIT", "ENDING HIT AT BEAT 3", "ENDING FADE 2 BARS", "ENDING FADE 1 BAR"},
         "Only on the last section. HIT: from the beat of the last bar every playing track holds one final hit (drums kick and crash, bass the root, the others chord tones); FADE: velocities of the last n bars (default 2) fall to 20 percent (MG-3759)."});
    add({"section_velocity", "item", R"("VELOCITY" , Integer , [ "TO" , Integer ])", "SectionStmt", {"mgl.parse.duplicate_item", "mgl.parse.expected"},
         {"mgl.sem.range"}, {{"VELOCITY", kOnce}}, "MGL 1\nSECTION A 4 BARS { %s }\n", {"VELOCITY 50 TO 100", "VELOCITY 64"},
         "The mean velocity (1..127) of each bar, on a straight line from the first to the last bar."});
    add({"section_level", "item", R"("BAR" , Integer , bar_level | "BARS" , Integer , ".." , Integer , bar_level)", "BarLevel", {"mgl.parse.expected"},
         {"mgl.sem.range", "mgl.sem.contradiction"}, {{"BAR", kRepeatable}, {"BARS", kRepeatable}}, "MGL 1\nSECTION A 4 BARS { %s }\n",
         {"BAR 3 INTENSITY 0.2", "BARS 1..2 POLYPHONY 1"}, "A level of single bars, counted from 1 inside the section; each bar at most once."});
    add({"bar_level", "operand", R"('INTENSITY' , number , [ 'POLYPHONY' , Integer ] | 'POLYPHONY' , Integer)", "BarLevel", {"mgl.parse.expected"}, {"mgl.sem.range"}, {},
         "MGL 1\nSECTION A 4 BARS { BAR 3 %s }\n", {"INTENSITY 0.2", "POLYPHONY 1", "INTENSITY 0.2 POLYPHONY 2"},
         "INTENSITY 0..1 scales the velocities (0.5 neutral); POLYPHONY 1..16 limits the notes that sound together in a track, drums excepted."});
    add({"harmony", "statement", R"("HARMONY" , [ name ] , "{" , harmony_bars , { ";" , [ harmony_item ] } , "}")", "HarmonyStmt",
         {"mgl.parse.expected", "mgl.parse.bad_identifier"}, {"mgl.sem.duplicate_name", "mgl.sem.unknown_chord", "mgl.compile.locked_chord"},
         {{"HARMONY", kRepeatable}}, kStmt, {"HARMONY { C | Am | F G | C }", "HARMONY loop { Dm7 | G7; VOICING DROP2; }"},
         "The default harmony name is main; a keyword names a harmony only when '{' follows."});
    add({"harmony_bars", "operand", R"(harmony_element , { "|" , harmony_element })", "HarmonyBar", {"mgl.parse.expected"},
         {"mgl.sem.unknown_chord"}, {}, "MGL 1\nHARMONY { %s }\n", {"C | Am | F G | C", "[ C | Am ] x2 | F"},
         "Bars separated by '|'; several chords in one bar split it evenly."});
    add({"harmony_element", "operand", R"(chord , { chord } | "[" , harmony_bars , "]" , [ repeat_count ])", "HarmonyBar",
         {"mgl.parse.too_deep", "mgl.parse.bad_repeat", "mgl.parse.bad_chord", "mgl.parse.expected"}, {}, {},
         "MGL 1\nHARMONY { %s }\n", {"F G", "[ C | [ Dm | G ] x2 ] x3"}, "Repeat groups nest at most 8 deep."});
    add({"chord", "value", "Identifier | Symbol", "", {"mgl.parse.bad_chord"}, {"mgl.sem.unknown_chord"}, {}, "MGL 1\nHARMONY { %s }\n",
         {"Dm7", "Bb/D", "V7/V", "bVII", "Bm7b5"}, "A chord symbol (root A-G, accidental, quality, /bass) or a roman numeral."});
    add({"repeat_count", "value", "Identifier", "", {"mgl.parse.bad_repeat"}, {}, {}, "MGL 1\nHARMONY { [ C | G ] %s }\n", {"x2", "x4"},
         "x1..x64 after a repeat group (default x1)."});
    add({"harmony_item", "item",
         R"("VOICING" , voicing | "CADENCE" , cadence , [ "AT" , "BAR" , Integer ] | "MODULATE" , tonic_mode , "AT" , "BAR" , Integer | "LOCK" , bar_range)",
         "HarmonyStmt", {"mgl.parse.duplicate_item", "mgl.parse.bad_enum", "mgl.parse.bad_key", "mgl.parse.expected"},
         {"mgl.compile.no_effect", "mgl.sem.range"},
         {{"VOICING", kOnce}, {"CADENCE", kRepeatable}, {"MODULATE", kRepeatable}, {"LOCK", kRepeatable}},
         "MGL 1\nKEY C_MAJOR\nHARMONY { C | F | G | C; %s }\n",
         {"VOICING DROP2", "CADENCE AUTHENTIC AT BAR 4", "MODULATE G_MAJOR AT BAR 3", "LOCK BARS 1..2"},
         "Harmony bar numbers count the expanded progression from 1."});
    add({"voicing", "value", R"('CLOSE' | 'OPEN' | 'DROP2' | 'DROP3' | 'SPREAD')", "", {"mgl.parse.bad_enum"}, {"mgl.compile.no_effect"}, {},
         "MGL 1\nHARMONY { C; VOICING %s }\n", {"OPEN", "drop3"}, "Shapes the chords of engine tracks that play chords, counted from the top voice."});
    add({"cadence", "value", R"('AUTHENTIC' | 'HALF' | 'PLAGAL' | 'DECEPTIVE')", "CadenceGoal", {"mgl.parse.bad_enum"}, {"mgl.compile.no_effect"}, {},
         "MGL 1\nHARMONY { C | G; CADENCE %s }\n", {"HALF", "plagal"}, "Default goal bar: the last bar."});
    add({"tonic_mode", "value", "Identifier | Symbol", "KeySpec", {"mgl.parse.bad_key"}, {"mgl.sem.unknown_scale", "mgl.sem.unknown_pitch_class"},
         {}, "MGL 1\nKEY %s\n", {"D_MINOR", "F#_DORIAN", "Bb_MAJOR"}, "TONIC_MODE, e.g. D_MINOR, F#_HARMONIC_MINOR."});
    add({"bar_range", "operand", R"("BAR" , Integer | "BARS" , Integer , ".." , Integer)", "LockRange", {"mgl.parse.expected"},
         {"mgl.sem.range", "mgl.patch.region"}, {}, "MGL 1\nHARMONY { C | F | G | C; LOCK %s }\n", {"BAR 1", "BARS 2..4"},
         "One bar or an inclusive range (LOCK and PATCH)."});
    add({"position", "operand", R"("BAR" , Integer , [ "BEAT" , beat ])", "BeatPosition", {"mgl.parse.expected", "mgl.parse.bad_beat"},
         {"mgl.time.beat_out_of_bar", "mgl.time.beyond_end", "mgl.time.before_start"}, {}, "MGL 1\nTEMPO 90 AT %s\n",
         {"BAR 3", "BAR 2 BEAT 3"}, "1-based bar and beat."});
    add({"beat", "value", "Integer | Fraction", "", {"mgl.parse.bad_beat"}, {"mgl.time.beat_out_of_bar"}, {},
         "MGL 1\nTEMPO 90 AT BAR 2 BEAT %s\n", {"3", "5/2"}, "1-based; a fraction has no dots or tuplet."});
    add({"duration", "value", "Fraction", "Duration", {"mgl.parse.bad_duration"}, {"mgl.time.inexact"}, {}, "MGL 1\nPICKUP %s\n",
         {"1/4", "1/8.", "1/2..", "1/8t3:2"}, "N/D with a power-of-two D, optional dots and tuplet (1/8t, 1/8t3:2)."});
    add({"number", "value", "Integer | Decimal", "", {"mgl.parse.expected"}, {"mgl.sem.range"}, {}, "MGL 1\nTEMPO %s\n", {"120", "88.5"},
         "Integer or decimal."});
    add({"name", "value", "Identifier | Keyword", "", {"mgl.parse.bad_identifier", "mgl.parse.expected"}, {"mgl.sem.unknown_reference"}, {},
         "MGL 1\nSECTION %s 4 BARS\n", {"VERSE_1", "bridge"}, "1..64 ASCII letters, digits or '_'; a keyword may stand where a name is expected."});
    add({"word", "value", "Identifier | Keyword", "", {"mgl.parse.expected"}, {"mgl.sem.unknown_role"}, {},
         "MGL 1\nSECTION A 4 BARS { TYPE %s }\n", {"CHORUS", "verse"}, "Stored lowercase."});
    add({"pitch", "value", "Identifier | Symbol", "", {"mgl.parse.bad_pitch"}, {"mgl.sem.range"}, {}, "MGL 1\nTHEME T { MOTIF %s }\n",
         {"C4", "F#3", "Bb2"}, "Scientific pitch, C4 = MIDI 60."});

    // ---- themes and phrases ----
    add({"theme", "statement", R"("THEME" , name , [ "FROM" , name ] , "{" , { ";" | theme_item } , "}")", "ThemeStmt",
         {"mgl.parse.expected", "mgl.parse.unclosed_block", "mgl.parse.unexpected_token"},
         {"mgl.sem.duplicate_name", "mgl.sem.cycle", "mgl.sem.unknown_reference", "lint.theme.bar_sum"}, {{"THEME", kRepeatable}}, kStmt,
         {"THEME MAIN { MOTIF D5 F5 R A5; RHYTHM 1/4 1/8 1/8 1/2 }", "THEME VAR FROM MAIN { TRANSFORM TRANSPOSE -2 }"},
         "FROM derives a theme from another; TRANSFORM steps apply in order."});
    add({"theme_item", "item",
         R"("MOTIF" , motif_element , { motif_element } | "INTERVALS" , pitch , interval_step , { interval_step } | "RHYTHM" , duration , { duration } | "DEVELOPMENT" , development | "TRANSFORM" , transform | theme_meter | theme_pickup)",
         "ThemeStmt", {"mgl.parse.duplicate_item", "mgl.parse.bad_pitch", "mgl.parse.bad_interval", "mgl.parse.bad_duration", "mgl.parse.bad_enum"},
         {"lint.theme.bar_sum", "mgl.compile.no_effect"},
         {{"MOTIF", kOnce}, {"INTERVALS", kOnce}, {"RHYTHM", kOnce}, {"DEVELOPMENT", kOnce}, {"TRANSFORM", kRepeatable}},
         "MGL 1\nTHEME T { %s }\n",
         {"MOTIF D5 F5 R A5", "INTERVALS D5 3 R -4 2", "RHYTHM 1/4 1/8 1/8", "DEVELOPMENT SEQUENTIAL", "TRANSFORM INVERT D5", "METER 3/4", "PICKUP 1/4"},
         "RHYTHM gives one duration per motif item."});
    add({"theme_meter", "item", R"("METER" , Fraction)", "ThemeStmt", {"mgl.parse.duplicate_item", "mgl.parse.expected", "mgl.parse.bad_meter"},
         {"mgl.sem.range"}, {{"METER", kOnce}}, "MGL 1\nTHEME T { %s }\n", {"METER 3/4"},
         "The meter the theme is written in; its bars are regrouped in a section of another meter."});
    add({"theme_pickup", "item", R"("PICKUP" , duration)", "ThemeStmt", {"mgl.parse.duplicate_item", "mgl.parse.expected", "mgl.parse.bad_duration"},
         {"mgl.motif.upbeat", "mgl.compile.upbeat_silent"}, {{"PICKUP", kOnce}}, "MGL 1\nTHEME T { %s }\n", {"PICKUP 1/4"},
         "The theme's first notes and rests up to this length are its upbeat; the note after it is on beat 1."});
    add({"motif_element", "value", R"(pitch | 'R')", "", {"mgl.parse.bad_pitch"}, {}, {}, "MGL 1\nTHEME T { MOTIF %s }\n", {"R", "G4"},
         "'R' is a rest."});
    add({"interval_step", "value", R"(Integer | 'R')", "IntervalMotif", {"mgl.parse.bad_interval"}, {}, {}, "MGL 1\nTHEME T { INTERVALS C4 %s }\n",
         {"-5", "R"}, "Semitones -127..127 from the previous sounding pitch; 'R' is a rest."});
    add({"development", "value",
         R"('NONE' | 'SEQUENTIAL' | 'INVERSION' | 'RETROGRADE' | 'RETROGRADE_INVERSION' | 'AUGMENTATION' | 'DIMINUTION' | 'FRAGMENTATION')", "",
         {"mgl.parse.bad_enum"}, {"mgl.compile.no_effect"}, {}, "MGL 1\nTHEME T { MOTIF C4 D4; RHYTHM 1/4 1/4; DEVELOPMENT %s }\n",
         {"inversion", "FRAGMENTATION"}, "Develops every second statement of the theme."});
    add({"transform", "operand",
         R"('TRANSPOSE' , Integer | 'DIATONIC' , Integer | 'INVERT' , pitch | 'RETROGRADE' | 'AUGMENT' , ratio | 'DIMINISH' , ratio | 'FRAGMENT' , Integer , ".." , Integer)",
         "MotifTransform", {"mgl.parse.bad_enum", "mgl.parse.expected"}, {"mgl.sem.range"}, {}, "MGL 1\nTHEME T FROM S { TRANSFORM %s }\n",
         {"TRANSPOSE -2", "DIATONIC 2", "AUGMENT 3/2", "FRAGMENT 1..3", "RETROGRADE"}, "Transform words are identifier values, not keywords."});
    add({"ratio", "value", "Integer | Fraction", "", {"mgl.parse.bad_beat"}, {}, {}, "MGL 1\nTHEME T FROM S { TRANSFORM DIMINISH %s }\n",
         {"2", "3/2"}, "Positive; no dots or tuplet."});
    add({"phrase", "statement", R"("PHRASE" , name , "{" , { ";" } , phrase_item , { ";" , [ phrase_item ] } , "}")", "PhraseStmt",
         {"mgl.parse.expected", "mgl.parse.unclosed_block"}, {"mgl.sem.cycle", "mgl.sem.unknown_reference", "mgl.sem.duplicate_name"},
         {{"PHRASE", kRepeatable}}, kStmt, {"PHRASE LINE { MAIN; REST 1/4; CELL TRANSPOSE 5 RETROGRADE }"},
         "Concatenates themes and phrases with REST gaps; at least one item."});
    add({"phrase_item", "item", R"("REST" , duration | name , { transform })", "PhraseItem", {"mgl.parse.expected", "mgl.parse.bad_duration"},
         {"mgl.sem.unknown_reference"}, {{"REST", kRepeatable}}, "MGL 1\nPHRASE P { %s }\n", {"REST 1/2", "MAIN INVERT C5", "MAIN"},
         "Transform words follow the name without TRANSFORM."});

    // ---- tracks ----
    add({"track", "statement", R"("TRACK" , name , "{" , { ";" | track_item } , "}")", "TrackStmt",
         {"mgl.parse.expected", "mgl.parse.unclosed_block", "mgl.parse.unexpected_token"},
         {"mgl.sem.duplicate_name", "mgl.sem.unknown_engine", "mgl.compile.empty_track", "mgl.compile.locked_track", "lint.register.missing"},
         {{"TRACK", kRepeatable}}, kStmt, {"TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }"},
         "A track plays an ENGINE, a THEME (theme or phrase) or stays empty unless patched."});
    add({"track_item", "item",
         R"("ENGINE" , Identifier | "ROLE" , word | "FOLLOW" , follow | "REGISTER" , pitch , ".." , pitch | "THEME" , name | "VARIATION" , number | "PARAM" , param | "SECTIONS" , name , { "," , name } | "CHANNEL" , Integer | "PROGRAM" , Integer | "INSTRUMENT" , name | "DENSITY" , number | "IN" , name , "{" , { ";" | override_item } , "}" | track_drum_map | track_max_leap | track_key_change)",
         "TrackStmt", {"mgl.parse.duplicate_item", "mgl.parse.expected", "mgl.parse.bad_pitch"},
         {"mgl.sem.unknown_engine", "mgl.sem.unknown_role", "mgl.sem.role_mismatch", "mgl.sem.range", "mgl.sem.unknown_reference",
          "lint.range.role_gate", "lint.register.engine_minimum"},
         {{"ENGINE", kOnce}, {"ROLE", kOnce}, {"FOLLOW", kOnce}, {"REGISTER", kOnce}, {"THEME", kOnce}, {"VARIATION", kOnce},
          {"PARAM", kRepeatable}, {"SECTIONS", kOnce}, {"CHANNEL", kOnce}, {"PROGRAM", kOnce}, {"INSTRUMENT", kOnce},
          {"DENSITY", kOnce}, {"IN", kRepeatable}},
         "MGL 1\nSECTION A 4 BARS\nTRACK T { %s }\n",
         {"ENGINE pad_voice_led", "ROLE BASS", "FOLLOW HARMONY", "REGISTER C3..C5", "THEME MAIN", "VARIATION 0.3", "PARAM density = 2",
          "SECTIONS A, B", "CHANNEL 10", "PROGRAM 33", "DRUM_MAP 36 38 42", "MAX_LEAP 12", "INSTRUMENT electric_bass", "DENSITY 0.5", "IN A { MUTE }"},
         "CHANNEL 1..16, PROGRAM 0..127; IN <section> overrides one section; PARAM names appear once each."});
    add({"track_drum_map", "item", R"('DRUM_MAP' , Integer , { Integer })", "TrackStmt", {"mgl.parse.duplicate_item", "mgl.parse.expected"},
         {"mgl.sem.range", "mgl.sem.contradiction", "mgl.compile.drum_map"}, {{"DRUM_MAP", kOnce}},
         "MGL 1\nSECTION A 4 BARS\nTRACK T { %s }\n", {"DRUM_MAP 36 38 42"},
         "The notes 0..127 the kit of a drum track has; every other note of the finished track is named. Changes no note."});
    add({"track_max_leap", "item", R"('MAX_LEAP' , Integer)", "TrackStmt", {"mgl.parse.duplicate_item", "mgl.parse.expected"},
         {"mgl.sem.range", "mgl.compile.max_leap"}, {{"MAX_LEAP", kOnce}}, "MGL 1\nSECTION A 4 BARS\nTRACK T { %s }\n", {"MAX_LEAP 12"},
         "The largest step 1..127 of the highest notes in semitones; larger ones of the finished track are named. Changes no note."});
    add({"track_key_change", "item", R"('KEY_CHANGE' , ( "FOLLOW" | 'KEEP' ))", "TrackStmt", {"mgl.parse.duplicate_item", "mgl.parse.expected"},
         {"lint.theme.key_mismatch"}, {{"KEY_CHANGE", kOnce}}, "MGL 1\nSECTION A 4 BARS\nTRACK T { %s }\n", {"KEY_CHANGE KEEP", "KEY_CHANGE FOLLOW"},
         "How the track's THEME or PHRASE notes meet a modulation: FOLLOW (default) moves them by the tonic interval of the key in force; KEEP plays them as written (MG-3760)."});
    add({"follow", "operand", R"("HARMONY" , [ Identifier , [ follow_mode ] ] | "TRACK" , name)", "FollowSpec", {"mgl.parse.expected"},
         {"mgl.sem.unknown_reference", "mgl.compile.no_effect"}, {}, "MGL 1\nTRACK T { FOLLOW %s }\n",
         {"HARMONY", "HARMONY main SNAP", "TRACK BASS"},
         "FOLLOW TRACK, and FOLLOW HARMONY on an engine track that names another harmony or a mode, change no note and warn (MG-1401)."});
    add({"follow_mode", "value", R"('SNAP' | 'TRANSPOSE' | 'RELATIVE')", "", {"mgl.parse.expected"}, {}, {}, "MGL 1\nTRACK T { FOLLOW HARMONY main %s }\n",
         {"SNAP", "transpose", "RELATIVE"}, "Only after an explicit harmony name. RELATIVE (MG-2592) keeps each theme note's role in the chord."});
    add({"param", "operand", R"(Identifier , "=" , number)", "", {"mgl.parse.expected"},
         {"mgl.sem.unknown_param", "mgl.sem.param_range", "mgl.sem.param_integer", "mgl.sem.param_truncated", "mgl.sem.params_without_engine"},
         {}, "MGL 1\nTRACK T { ENGINE bass_octave; PARAM %s }\n", {"octave_jump = 0.5", "length = 4"}, "An engine parameter."});
    add({"override_item", "item",
         R"("ENGINE" , Identifier | "THEME" , name , { transform } | "DENSITY" , number | "VARIATION" , number | "PARAM" , param | "MUTE" | override_controller | override_anchor)",
         "SectionOverride", {"mgl.parse.duplicate_item", "mgl.parse.expected"}, {"mgl.sem.unknown_engine", "mgl.sem.unknown_reference"},
         {{"ENGINE", kOnce}, {"THEME", kOnce}, {"DENSITY", kOnce}, {"VARIATION", kOnce}, {"PARAM", kRepeatable}, {"MUTE", kOnce}},
         "MGL 1\nSECTION A 4 BARS\nTRACK T { IN A { %s } }\n",
         {"ENGINE arp_up", "THEME HOOK", "DENSITY 0.4", "VARIATION 0.2", "PARAM rate = 2", "CC 74 = 20 TO 110", "ANCHOR G4 AT BAR 1 LENGTH 1/4", "MUTE"},
         "MUTE silences the track in that section. Transform words may follow the THEME name, as in a phrase item (MG-2370)."});
    add({"override_controller", "item", R"("CC" , Integer , "=" , Integer , [ "TO" , Integer ])", "ControllerCurve", {"mgl.parse.expected"},
         {"mgl.sem.range", "mgl.arr.duplicate_override"}, {{"CC", kRepeatable}}, "MGL 1\nSECTION A 4 BARS\nTRACK T { IN A { %s } }\n",
         {"CC 74 = 20 TO 110", "CC 1 = 64"}, "Moves a controller (0..119) from a value to another over the section; each controller once."});
    add({"override_anchor", "item", R"('ANCHOR' , pitch , "AT" , position , "LENGTH" , duration , [ "VELOCITY" , Integer ])", "AnchorStmt",
         {"mgl.parse.expected", "mgl.parse.bad_pitch", "mgl.parse.bad_duration"},
         {"mgl.sem.range", "mgl.sem.contradiction", "mgl.time.inexact", "mgl.time.beat_out_of_bar"}, {{"ANCHOR", kRepeatable}},
         "MGL 1\nSECTION A 4 BARS\nTRACK T { IN A { %s } }\n", {"ANCHOR G4 AT BAR 1 LENGTH 1/4", "ANCHOR D5 AT BAR 3 BEAT 2 LENGTH 1/8 VELOCITY 110"},
         "A note the melody of that section keeps; bar 1 is the first bar of the section; 1 to 64 in a block, instead of ENGINE, THEME, PARAM, DENSITY, VARIATION and MUTE."});

    // ---- patches (second start symbol) ----
    add({"patch", "start", R"("PATCH" , "TRACK" , name , bar_range , "{" , { ";" } , patch_op , { ";" , [ patch_op ] } , "}")", "PatchStmt",
         {"mgl.parse.expected", "mgl.parse.unclosed_block"},
         {"mgl.patch.region", "mgl.patch.unknown_track", "mgl.patch.locked_track", "mgl.patch.locked_note", "mgl.patch.overlap"},
         {{"PATCH", kRepeatable}}, kStmt,
         {"PATCH TRACK LEAD BARS 1..2 { CLEAR NOTES; NOTE C5 AT BAR 1 LENGTH 1/4 }", "PATCH TRACK LEAD BAR 3 { CLEAR }"},
         "Exact events in a whole-bar region after generation; also a statement of document. At least one operation."});
    add({"patch_op", "item",
         R"("CLEAR" , [ clear_target ] | "NOTE" , pitch , "AT" , position , "LENGTH" , duration , [ "VELOCITY" , Integer ] , [ "ARTICULATION" , articulation ] | "VELOCITY" , Integer | "ARTICULATION" , articulation | "CC" , Integer , "=" , Integer , "AT" , position | "BEND" , Integer , "AT" , position | 'PRESSURE' , [ pitch ] , Integer , "AT" , position)",
         "PatchOp", {"mgl.parse.expected", "mgl.parse.bad_enum", "mgl.parse.bad_pitch", "mgl.parse.bad_duration"},
         {"mgl.patch.argument", "mgl.patch.outside_region", "mgl.patch.boundary_note", "mgl.sem.range"},
         {{"CLEAR", kRepeatable}, {"NOTE", kRepeatable}, {"VELOCITY", kRepeatable}, {"ARTICULATION", kRepeatable}, {"CC", kRepeatable},
          {"BEND", kRepeatable}},
         "MGL 1\nPATCH TRACK LEAD BARS 1..2 { %s }\n",
         {"CLEAR CONTROLS", "NOTE E5 AT BAR 1 BEAT 2 LENGTH 1/8t3:2 VELOCITY 96 ARTICULATION ACCENT", "VELOCITY 80",
          "ARTICULATION LEGATO", "CC 64 = 127 AT BAR 2", "BEND -512 AT BAR 2 BEAT 3", "PRESSURE 80 AT BAR 2", "PRESSURE E4 60 AT BAR 2 BEAT 3"},
         "VELOCITY 1..127; CC n = v with 0..127; BEND -8192..8191; PRESSURE 0..127 for the channel, or for one key."});
    add({"clear_target", "value", R"('NOTES' | 'CONTROLS' | 'ALL')", "", {"mgl.parse.bad_enum"}, {}, {}, "MGL 1\nPATCH TRACK L BAR 1 { CLEAR %s }\n",
         {"NOTES", "all"}, "Default ALL."});
    add({"articulation", "value", R"('NORMAL' | 'STACCATO' | 'LEGATO' | 'ACCENT' | 'TENUTO' | 'MARCATO')", "", {"mgl.parse.bad_enum"}, {}, {},
         "MGL 1\nPATCH TRACK L BAR 1 { ARTICULATION %s }\n", {"STACCATO", "tenuto"}, std::string("NORMAL is no mark; the others are ") + kMarkOnlyText});
    return v;
}

std::vector<GrammarTerminal> buildTerminals() {
    return {
        {"Integer", "-?[0-9]{1,18}", "at most 18 digits", {"mgl.lex.number_too_long", "mgl.lex.malformed_number"}, {"128", "-2"}},
        {"Decimal", "-?[0-9]{1,18}\\.[0-9]{1,18}", "at most 18 digits per part", {"mgl.lex.number_too_long", "mgl.lex.malformed_number"},
         {"0.35", "-1.5"}},
        {"Fraction", "[0-9]{1,18}/[0-9]{1,18}\\.*(t([0-9]{1,18}(:[0-9]{1,18})?)?)?", "not negative; the parser checks dots and tuplets per context",
         {"mgl.lex.malformed_number", "mgl.lex.number_too_long"}, {"1/4", "1/8.", "1/8t3:2", "6/8", "1/8t"}},
        {"String", "\"([^\"\\\\\\r\\n]|\\\\[ntr\"\\\\]|\\\\u\\{[0-9A-Fa-f]{1,6}\\})*\"", "one line, decoded at most 4096 bytes",
         {"mgl.lex.unterminated_string", "mgl.lex.invalid_escape", "mgl.lex.string_too_long", "mgl.lex.control_char"},
         {"\"Night Bus\"", "\"tab\\there\""}},
        {"Identifier", "[A-Za-z_][A-Za-z0-9_]{0,63}", "1..64 characters, not a keyword", {"mgl.lex.word_too_long", "mgl.lex.non_ascii"},
         {"VERSE_1", "bass_octave", "Dm7"}},
        {"Symbol", "(?=.*([#+()]|/[A-GIViv]|-[0-9]))[A-Za-z_#]([A-Za-z0-9_#+()]|/[A-GIViv]|-[0-9])*",
         "1..64 characters with at least one of # + ( ) /X -digit", {"mgl.lex.word_too_long"}, {"F#4", "Bb/D", "V7/V", "Bb-1", "#iv"}},
        {"Keyword", "[A-Z]+", "one of the reserved keywords (uppercase exactly)", {}, {"TRACK", "PATCH"}},
    };
}

const Strings kPunctuation = {"{", "}", "[", "]", ";", ",", "|", "=", ".."};

Json strings(const Strings& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(s);
    return a;
}

std::string safeComment(std::string s) {
    for (auto pos = s.find("*)"); pos != std::string::npos; pos = s.find("*)", pos + 2)) s.insert(pos + 1, " ");
    for (auto pos = s.find("(*"); pos != std::string::npos; pos = s.find("(*", pos + 2)) s.insert(pos + 1, " ");
    for (auto& c : s)
        if (c == '\n') c = ' ';
    return s;
}

std::string join(const Strings& v, const char* sep) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) out += (i ? sep : "") + v[i];
    return out;
}

Json grammarWithoutHash() {
    Json g = Json::object();
    g["grammar"] = kMglGrammarId;
    g["revision"] = kMglGrammarRevision;
    g["language"] = "MGL 1";
    g["start"] = strings({"document", "patch"});
    Json notation = Json::object();
    notation["standard"] = "ISO/IEC 14977";
    notation["concatenation"] = ",";
    notation["alternation"] = "|";
    notation["option"] = "[ ]";
    notation["repetition"] = "{ }";
    notation["grouping"] = "( )";
    notation["terminal"] = "\"KEYWORD\" or \"punctuation\" (reserved, exact case)";
    notation["identifier_value"] = "'WORD' (an Identifier token with that value, any case, stored lowercase)";
    notation["token_class"] = "Integer Decimal Fraction String Identifier Symbol Keyword";
    g["notation"] = notation;
    g["keywords"] = strings(grammarKeywords(grammarProductions()));
    g["punctuation"] = strings(kPunctuation);
    g["semantics"] = "docs/mgl/README.md";
    Json terms = Json::array();
    for (const auto& t : grammarTerminals()) {
        Json o = Json::object();
        o["name"] = t.name;
        o["pattern"] = t.pattern;
        o["limit"] = t.limit;
        o["codes"] = strings(t.codes);
        o["examples"] = strings(t.examples);
        terms.push(o);
    }
    g["terminals"] = terms;
    Json prods = Json::array();
    for (const auto& p : grammarProductions()) {
        Json o = Json::object();
        o["name"] = p.name;
        o["kind"] = p.kind;
        o["rhs"] = p.rhs;
        o["ast"] = p.ast.empty() ? Json() : Json(p.ast);
        o["codes"] = strings(p.codes);
        o["follow"] = strings(p.follow);
        Json lim = Json::object();
        for (const auto& [k, val] : p.limits) lim[k] = val;
        o["limits"] = lim;
        o["context"] = p.context;
        o["sentences"] = strings(p.sentences);
        o["note"] = p.note;
        prods.push(o);
    }
    g["productions"] = prods;
    return g;
}

Json obj(std::initializer_list<std::pair<const std::string, Json>> kv) { return Json(JsonObject(kv.begin(), kv.end())); }
Json stringArray(std::size_t minItems = 0, const char* pattern = nullptr) {
    Json items = pattern ? obj({{"type", "string"}, {"pattern", pattern}}) : obj({{"type", "string"}});
    Json a = obj({{"type", "array"}, {"items", items}});
    if (minItems) a["minItems"] = static_cast<int>(minItems);
    return a;
}
Json closed(std::initializer_list<std::pair<const std::string, Json>> props) {
    Json o = obj({{"type", "object"}, {"additionalProperties", false}, {"properties", obj(props)}});
    Json req = Json::array();
    for (const auto& [k, v] : props) req.push(k);
    o["required"] = req;
    return o;
}

}  // namespace

const std::vector<GrammarProduction>& grammarProductions() {
    static const std::vector<GrammarProduction> v = buildProductions();
    return v;
}

const std::vector<GrammarTerminal>& grammarTerminals() {
    static const std::vector<GrammarTerminal> v = buildTerminals();
    return v;
}

std::vector<GrammarTerm> grammarRhsTerms(const std::string& rhs) {
    std::vector<GrammarTerm> out;
    std::size_t i = 0;
    while (i < rhs.size()) {
        const char c = rhs[i];
        if (c == '"' || c == '\'') {
            const auto end = rhs.find(c, i + 1);
            if (end == std::string::npos) break;
            out.push_back({c, rhs.substr(i + 1, end - i - 1)});
            i = end + 1;
        } else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_') {
            std::size_t j = i;
            while (j < rhs.size() && ((rhs[j] >= 'A' && rhs[j] <= 'Z') || (rhs[j] >= 'a' && rhs[j] <= 'z') || (rhs[j] >= '0' && rhs[j] <= '9') || rhs[j] == '_')) ++j;
            out.push_back({0, rhs.substr(i, j - i)});
            i = j;
        } else {
            ++i;
        }
    }
    return out;
}

std::vector<std::string> grammarKeywords(const std::vector<GrammarProduction>& productions) {
    std::set<std::string> k;
    for (const auto& p : productions)
        for (const auto& t : grammarRhsTerms(p.rhs))
            if (t.quote == '"' && !t.text.empty() && t.text[0] >= 'A' && t.text[0] <= 'Z') k.insert(t.text);
    return {k.begin(), k.end()};
}

std::string grammarSentenceText(const GrammarProduction& p, const std::string& sentence) {
    std::string out = p.context;
    const auto pos = out.find("%s");
    if (pos == std::string::npos) return out;
    out.replace(pos, 2, sentence);
    return out;
}

std::string mglGrammarTableSha256() { return sha256Hex(grammarWithoutHash().dump()); }

Json mglGrammarJson() {
    Json g = grammarWithoutHash();
    g["table_sha256"] = sha256Hex(g.dump());
    return g;
}

std::string mglGrammarJsonText() { return mglGrammarJson().dump(2) + "\n"; }

std::string mglGrammarEbnf() {
    const auto& ps = grammarProductions();
    std::string o;
    o += "(* MGL 1 text grammar, generated by `midigenesis mgl grammar`; do not edit. *)\n";
    o += "(* grammar " + std::string(kMglGrammarId) + " revision " + std::to_string(kMglGrammarRevision) + " table_sha256 " +
         mglGrammarTableSha256() + " *)\n";
    o += "(* notation: ISO/IEC 14977; \"KEYWORD\" and punctuation are terminals, 'word' is an identifier value (any case), *)\n";
    o += "(* token classes: Integer Decimal Fraction String Identifier Symbol Keyword; semantics: docs/mgl/README.md *)\n";
    o += "(* start symbols: document (a plan) and patch (a PATCH statement, also a statement of document). *)\n";
    o += "(* Context rules (limits) and codes are listed per rule; a rule's sentences parse inside its context. *)\n";
    for (const auto& p : ps) {
        o += "\n(* " + p.name + ": " + p.kind;
        if (!p.ast.empty()) o += "; builds " + p.ast;
        o += ". " + safeComment(p.note) + " *)\n";
        if (!p.codes.empty()) o += "(*   codes: " + join(p.codes, ", ") + " *)\n";
        if (!p.follow.empty()) o += "(*   can follow: " + join(p.follow, ", ") + " *)\n";
        if (!p.limits.empty()) {
            Strings l;
            for (const auto& [k, v] : p.limits) l.push_back(k + " " + v);
            o += "(*   limits: " + join(l, ", ") + " *)\n";
        }
        for (const auto& s : p.sentences) o += "(*   e.g. " + safeComment(s) + " *)\n";
        o += p.name + " = " + p.rhs + " ;\n";
    }
    o += "\n(* Token classes (ECMAScript patterns of the whole lexeme). Punctuation: " + join(kPunctuation, " ") + " *)\n";
    for (const auto& t : grammarTerminals()) {
        o += "(* " + t.name + " = /" + safeComment(t.pattern) + "/ ; " + safeComment(t.limit);
        if (!t.codes.empty()) o += "; codes: " + join(t.codes, ", ");
        o += "; e.g. " + safeComment(join(t.examples, " ")) + " *)\n";
    }
    const auto kw = grammarKeywords(ps);
    o += "\n(* Keywords (" + std::to_string(kw.size()) + "): *)\n";
    std::string line;
    for (const auto& k : kw) {
        if (line.size() + k.size() + 1 > 100) {
            o += "(* " + line + " *)\n";
            line.clear();
        }
        line += (line.empty() ? "" : " ") + k;
    }
    if (!line.empty()) o += "(* " + line + " *)\n";
    return o;
}

Json mglGrammarJsonSchema() {
    Json terminal = closed({{"name", obj({{"enum", strings({"Integer", "Decimal", "Fraction", "String", "Identifier", "Symbol", "Keyword"})}})},
                            {"pattern", obj({{"type", "string"}, {"minLength", 1}})},
                            {"limit", obj({{"type", "string"}})},
                            {"codes", stringArray(0, "^mgl\\.lex\\.[a-z_]+$")},
                            {"examples", stringArray(1)}});
    Json production = closed({{"name", obj({{"type", "string"}, {"pattern", "^[a-z][a-z0-9_]*$"}})},
                              {"kind", obj({{"enum", strings({"start", "statement", "item", "operand", "value"})}})},
                              {"rhs", obj({{"type", "string"}, {"minLength", 1}})},
                              {"ast", obj({{"type", strings({"string", "null"})}})},
                              {"codes", stringArray(0, "^mgl\\.[a-z_]+\\.[a-z_]+$")},
                              {"follow", stringArray(0, "^(mgl|lint)\\.[a-z_]+\\.[a-z_]+$")},
                              {"limits", obj({{"type", "object"},
                                              {"propertyNames", obj({{"type", "string"}, {"pattern", "^[A-Z][A-Z_]*$"}})},  // words such as DRUM_MAP (MG-1404)
                                              {"additionalProperties", obj({{"enum", strings({kOnce, kOncePerDocument, kRepeatable})}})}})},
                              {"context", obj({{"type", "string"}, {"pattern", "%s"}})},
                              {"sentences", stringArray(1)},
                              {"note", obj({{"type", "string"}})}});
    Json root = closed({{"grammar", obj({{"type", "string"}, {"const", kMglGrammarId}})},
                        {"revision", obj({{"type", "integer"}, {"const", kMglGrammarRevision}})},
                        {"table_sha256", obj({{"type", "string"}, {"pattern", "^[0-9a-f]{64}$"}})},
                        {"language", obj({{"type", "string"}, {"const", "MGL 1"}})},
                        {"start", stringArray(1)},
                        {"notation", obj({{"type", "object"}, {"additionalProperties", obj({{"type", "string"}})}})},
                        {"keywords", stringArray(1, "^[A-Z]+$")},
                        {"punctuation", stringArray(1)},
                        {"semantics", obj({{"type", "string"}})},
                        {"terminals", obj({{"type", "array"}, {"minItems", 1}, {"items", obj({{"$ref", "#/$defs/terminal"}})}})},
                        {"productions", obj({{"type", "array"}, {"minItems", 1}, {"items", obj({{"$ref", "#/$defs/production"}})}})}});
    root["$schema"] = "https://json-schema.org/draft/2020-12/schema";
    root["$id"] = "urn:midigenesis:mgl:grammar:1";
    root["title"] = "MGL 1 text grammar (midigenesis.mgl.grammar.v1)";
    root["$defs"] = obj({{"terminal", terminal}, {"production", production}});
    return root;
}

std::string mglGrammarSchemaText() { return mglGrammarJsonSchema().dump(2) + "\n"; }

}  // namespace mg::mgl
