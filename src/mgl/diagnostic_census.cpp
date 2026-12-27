// MG-735 (R6-169): seed table, stage pipelines and the diagnostic-quality census (Q1..Q4 with Wilson intervals), plus
// the generated registry JSON. Core module: no Qt, no I/O, no threads.
#include <algorithm>
#include <cstdio>
#include <exception>
#include <map>
#include <set>

#include "midigenesis/core/text.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/diagnostic_registry.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/grammar_fuzz.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/schema.h"
#include "midigenesis/mgl/transaction.h"

namespace mg::mgl {

namespace {

constexpr const char* kOpen = "<<";
constexpr const char* kClose = ">>";

std::string repeat(const std::string& s, int n) {
    std::string out;
    for (int i = 0; i < n; ++i) out += s;
    return out;
}

// MG-1023: shared helper (every caller passes a non-empty needle, so the shared empty-needle rule never applies).
std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    return mg::text::replaceAll(std::move(s), from, to);
}

// A small, valid song used as context by several seeds (sections, harmony, theme and two tracks).
const char* kSong =
    "KEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 4 BARS { HARMONY h }\nHARMONY h { C | Am | F | G }\n"
    "THEME T { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 }\n";

// The lint rule fixture song (tests/fixtures/mgl/lint/rules): sections, harmony and theme can be swapped per seed.
std::string lintSong(const std::string& sections, const std::string& harmony, const std::string& theme, const std::string& tracks) {
    return "COMPOSITION \"Lint seed\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\n" + sections + harmony + theme +
           "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER E1..G2; PROGRAM 33 }\n" + tracks;
}
const char* kLintSections = "SECTION VERSE 8 BARS { TYPE VERSE; HARMONY loop }\nSECTION CHORUS 8 BARS { TYPE CHORUS; HARMONY loop }\n";
const char* kLintHarmony = "HARMONY loop { C | Am | F | G }\n";
const char* kLintTheme = "THEME HOOK { MOTIF C5 E5 A4 C5 F4 A4 G4 B4; RHYTHM 1/2 1/2 1/2 1/2 1/2 1/2 1/2 1/2 }\n";
const char* kLintPad = "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4; PROGRAM 89 }\nTRACK LEAD { ROLE LEAD; THEME HOOK; PROGRAM 81 }\n";

const std::vector<std::string> kNames = {"LEAD", "BASS2", "KEYS", "PADS", "HOOK2", "ARP", "STRINGS", "BRASS", "CHOIR", "VOX"};

std::vector<DiagnosticSeed> buildSeeds() {
    std::vector<DiagnosticSeed> v;
    auto S = [&](const char* code, const char* kind, std::string templ, std::vector<std::string> values = {""}, std::string pointer = {},
                 std::string offending = {}) { v.push_back({code, kind, std::move(templ), std::move(values), std::move(pointer), std::move(offending)}); };
    const std::string song = kSong;

    // ---- lex ----
    S("mgl.lex.control_char", "plan", "COMPOSITION \"a<<{v}>>b\"", {"\x01", "\x02", "\x07", "\x0b", "\x1b"}, {}, "-");
    S("mgl.lex.invalid_escape", "plan", "COMPOSITION \"a<<\\u{{v}}>>b\"", {"0", "110000", "D800", "1234567", "zz"});
    S("mgl.lex.invalid_utf8", "plan", "TRACK T { }\n<<{v}>>", {"\xff", "\xfe", "\xc0", "\x80", "\xe0\x80"}, {}, "-");
    S("mgl.lex.malformed_number", "plan", "TEMPO <<{v}>>", {"12abc", "1/4x", "90bpm", "7q", "3x3"});
    S("mgl.lex.non_ascii", "plan", "TRACK <<{v}>> { }", {"\xc3\xa9", "\xc3\xbc", "\xe2\x82\xac", "\xc3\xb1", "\xce\xb1"});
    S("mgl.lex.number_too_long", "plan", "TEMPO <<{v}>>", {"1234567890123456789", "99999999999999999999", "100000000000000000000", "5555555555555555555555"});
    S("mgl.lex.string_too_long", "plan", "COMPOSITION \"<<{v}>>\"", {repeat("a", 4100), repeat("b", 5000), repeat("x", 4097)}, {}, "-");
    S("mgl.lex.unexpected_char", "plan", "TRACK T <<{v}>> { }", {"@", "$", "`", "&", "!", "?", "~", "%"});
    S("mgl.lex.unterminated_comment", "plan", "TRACK T { }\n<</*>> {v}", {"open", "no end", "x"}, {}, "-");
    S("mgl.lex.unterminated_string", "plan", "COMPOSITION <<\"{v}>>", {"abc", "Night", "open title", "x"});
    S("mgl.lex.word_too_long", "plan", "TRACK <<{v}>> { }", {repeat("A", 65), repeat("B", 70), repeat("C", 100), repeat("D", 200)});

    // ---- parse ----
    S("mgl.parse.bad_beat", "plan", "THEME T { MOTIF C4; TRANSFORM AUGMENT <<{v}>> }", {"1/4.", "1/8.", "1/2.", "1/4t3"});
    S("mgl.parse.bad_chord", "plan", "KEY C_MAJOR\nHARMONY { <<{v}>> }", {"Q7", "H", "X9", "Cxyz", "Zm"});
    S("mgl.parse.bad_duration", "plan", "THEME T { MOTIF C4; RHYTHM <<{v}>> }", {"1/3", "1/6", "2/5", "1/12", "3/7"});
    S("mgl.parse.bad_enum", "plan", "HARMONY { C ; VOICING <<{v}>> }", {"WIDE", "TIGHT", "WIDER", "narrow"});
    S("mgl.parse.bad_identifier", "plan", "TRACK T { ENGINE <<{v}>> }", {"arp#up", "bass(x)", "a+b", "pad#2"});
    S("mgl.parse.bad_interval", "plan", "THEME T { INTERVALS C4 <<{v}>> }", {"200", "-300", "128", "-128"});
    S("mgl.parse.bad_key", "plan", "HARMONY { C ; MODULATE <<{v}>> AT BAR 1 }", {"H_MINOR", "J_MAJOR", "X_DORIAN", "Q_MINOR"});
    S("mgl.parse.bad_meter", "plan", "METER <<{v}>>", {"4/4.", "3/8.", "6/8t3", "4/4t3"});
    S("mgl.parse.bad_pitch", "plan", "THEME T { MOTIF <<{v}>> }", {"H4", "X2", "C99", "Bbb"});
    S("mgl.parse.bad_repeat", "plan", "HARMONY { [ C ] <<{v}>> }", {"x0", "x1000000", "x9999999"});
    S("mgl.parse.duplicate_item", "plan", "HARMONY { C ; VOICING CLOSE; <<VOICING>> {v} }", {"OPEN", "CLOSE"}, {}, "VOICING");
    S("mgl.parse.duplicate_statement", "plan", "PPQ 480\n<<PPQ>> {v}", {"960", "480", "96"}, {}, "PPQ");
    S("mgl.parse.expected", "plan", "SECTION A 4 BARS\nTRACK T { IN A <<{v}>> }", {"MUTE", "SOLO", "PROGRAM"});
    S("mgl.parse.missing_header", "plan", "!<<{v}>> T { }", {"TRACK", "THEME", "SECTION"}, {}, "MGL 1");
    S("mgl.parse.too_deep", "plan", "HARMONY { " + repeat("[ ", 9) + "<<C>> " + repeat("] ", 9) + "}", {""}, {}, "-");
    S("mgl.parse.unclosed_block", "plan", "TRACK {v} <<{>> ROLE bass", {"T", "BASS", "LEAD"}, {}, "-");
    S("mgl.parse.unexpected_token", "plan", "<<{v}>> A", {"ROLE", "BAR", "LENGTH", "BEAT"});
    S("mgl.parse.unsupported_version", "plan", "!MGL <<{v}>>\nTRACK T { }", {"2", "3", "9", "0"});

    // ---- MGL JSON schema ----
    S("mgl.schema.beat", "plan", "{\"mgl_version\":1,\"themes\":[{\"name\":\"T\",\"motif\":[\"C4\"],\"transforms\":[{\"op\":\"augment\",\"factor\":\"{v}\"}]}]}",
      {"0", "x", "-1", "1/0"}, "/themes/0/transforms/0/factor");
    S("mgl.schema.chord", "plan", "{\"mgl_version\":1,\"key\":{\"tonic\":\"C\",\"mode\":\"major\"},\"harmonies\":[{\"name\":\"main\",\"bars\":[[\"{v}\"]]}]}",
      {"V/X", "Q7", "H", "Zm9"}, "/harmonies/0/bars/0/0");
    S("mgl.schema.duration", "plan", "{\"mgl_version\":1,\"themes\":[{\"name\":\"T\",\"motif\":[\"C4\"],\"rhythm\":[\"{v}\"]}]}", {"1/3", "1/6", "x", "2/5"},
      "/themes/0/rhythm/0");
    S("mgl.schema.empty", "plan",
      "{\"mgl_version\":1,\"sections\":[{\"name\":\"A\",\"bars\":2}],\"tracks\":[{\"name\":\"{v}\",\"role\":\"lead\"}],"
      "\"patches\":[{\"track\":\"{v}\",\"from\":1,\"to\":1,\"ops\":[]}]}",
      {"T", "LEAD", "BASS"}, "/patches/0/ops", "ops");
    S("mgl.schema.enum", "plan", "{\"mgl_version\":1,\"harmonies\":[{\"name\":\"main\",\"bars\":[[\"C\"]],\"voicing\":\"{v}\"}]}", {"wide", "tight", "x"},
      "/harmonies/0/voicing");
    S("mgl.schema.identifier", "plan", "{\"mgl_version\":1,\"tracks\":[{\"name\":\"T\",\"instrument\":\"{v}\"}]}", {"grand piano", "a-b", "x y", "!"},
      "/tracks/0/instrument");
    S("mgl.schema.json_parse", "plan", "{\"mgl_version\":1,{v}", {"", "\"a\":", "\"tracks\":[", "]"}, "-", "-");
    S("mgl.schema.missing_field", "plan", "{\"mgl_version\":1,\"tracks\":[{\"{v}\":\"bass\"}]}", {"role", "engine", "instrument"}, "/tracks/0/name", "name");
    S("mgl.schema.missing_version", "ast", "{\"{v}\":\"x\"}", {"title", "tempo_name", "x"}, "/mgl_version", "mgl_version");
    S("mgl.schema.not_object", "ast", "{v}", {"[1]", "[]", "\"x\"", "7"}, "", "-");
    S("mgl.schema.null_value", "plan", "{\"mgl_version\":1,\"{v}\":null}", {"title", "ppq", "key", "tracks"}, "/{v}");
    S("mgl.schema.pitch", "plan", "{\"mgl_version\":1,\"themes\":[{\"name\":\"T\",\"motif\":[\"{v}\"]}]}", {"H4", "X2", "C", "4C"}, "/themes/0/motif/0");
    S("mgl.schema.string_length", "plan", "{\"mgl_version\":1,\"title\":\"{v}\"}", {"", repeat("t", 257), repeat("u", 300)}, "/title", "-");
    S("mgl.schema.type", "plan", "{\"mgl_version\":1,\"{v}\":\"480\"}", {"ppq", "tracks", "sections", "themes"}, "/{v}", "-");
    S("mgl.schema.unknown_field", "plan", "{\"mgl_version\":1,\"{v}\":1}", {"foo", "tempo_bpm", "bars", "colour"}, "/{v}");
    S("mgl.schema.unsupported_version", "ast", "{\"mgl_version\":{v}}", {"2", "3", "7", "99"}, "/mgl_version");

    // ---- JSON Schema validator over the published MGL schema ----
    S("mgl.jsonschema.additional", "jsonschema", "{\"mgl_version\":1,\"{v}\":1}", {"foo", "tempo_bpm", "bars", "colour"}, "/{v}");
    S("mgl.jsonschema.const", "jsonschema", "{\"mgl_version\":{v}}", {"2", "3", "0"}, "/mgl_version");
    S("mgl.jsonschema.enum", "jsonschema", "{\"mgl_version\":1,\"harmonies\":[{\"name\":\"main\",\"bars\":[[\"C\"]],\"voicing\":\"{v}\"}]}", {"wide", "tight"},
      "/harmonies/0/voicing");
    S("mgl.jsonschema.length", "jsonschema", "{\"mgl_version\":1,\"title\":\"{v}\"}", {"", repeat("t", 300)}, "/title", "-");
    S("mgl.jsonschema.min_items", "jsonschema", "{\"mgl_version\":1,\"phrases\":[{\"name\":\"{v}\",\"items\":[]}]}", {"P", "VERSE", "P2"},
      "/phrases/0/items", "-");
    S("mgl.jsonschema.one_of", "jsonschema", "{\"mgl_version\":1,\"phrases\":[{\"name\":\"A\",\"items\":[{\"ref\":\"X\",\"rest\":\"{v}\"}]}]}", {"1/4", "1/8"},
      "/phrases/0/items/0", "-");
    S("mgl.jsonschema.pattern", "jsonschema", "{\"mgl_version\":1,\"tracks\":[{\"name\":\"{v}\"}]}", {"a b", "x-y", "!", "9 lives"}, "/tracks/0/name");
    S("mgl.jsonschema.range", "jsonschema", "{\"mgl_version\":1,\"sections\":[{\"name\":\"A\",\"bars\":{v}}]}",
      {"3000000000", "-3000000000", "9999999999"}, "/sections/0/bars", "-");
    S("mgl.jsonschema.required", "jsonschema", "{\"{v}\":1}", {"ppq", "title_x"}, "/mgl_version", "mgl_version");
    S("mgl.jsonschema.type", "jsonschema", "{\"mgl_version\":1,\"ppq\":\"{v}\"}", {"480", "x", "fast"}, "/ppq", "-");

    // ---- semantic ----
    S("mgl.sem.contradiction", "plan", "TEMPO 100\n<<TEMPO>> {v}", {"120", "90", "100", "140"}, {}, "-");
    S("mgl.sem.cycle", "plan", "TRACK {v} { FOLLOW TRACK <<{v}>> }", {"A", "B", "LEAD", "PAD"});
    S("mgl.sem.density_mode_unused", "plan", "TRACK T { ENGINE bass_octave; <<PARAM>> density_mode = {v} }", {"1", "2"}, {}, "-");
    S("mgl.sem.duplicate_name", "plan", "SECTION {v} 4 BARS\nSECTION <<{v}>> 8 BARS", {"A", "VERSE", "CHORUS", "BRIDGE"});
    S("mgl.sem.param_integer", "plan", "SECTION A 4 BARS\nTRACK T { ENGINE contour_arch; ROLE lead; PARAM span = <<{v}>> }", {"1.5", "0.5", "2.25"});
    S("mgl.sem.param_range", "plan", "SECTION A 4 BARS\nTRACK T { ENGINE contour_arch; IN A { PARAM <<density>> = {v} } }", {"9", "-3", "50", "12"});
    S("mgl.sem.param_truncated", "plan", "SECTION A 4 BARS\nTRACK T { ENGINE contour_arch; ROLE lead; PARAM density = <<{v}>> }", {"2.5", "1.5", "3.25"});
    S("mgl.sem.params_without_engine", "plan", "SECTION A 4 BARS\nTRACK T { IN A { <<PARAM>> density = {v} } }", {"2", "1", "3"}, {}, "-");
    S("mgl.sem.ending_not_last", "plan", "SECTION A 2 BARS { ENDING <<{v}>> }\nSECTION B 2 BARS", {"HIT", "FADE", "HIT AT BEAT 2"}, {}, "-");  // MG-3759
    S("mgl.sem.range", "plan", "TEMPO <<{v}>>", {"10", "1", "5", "1000", "999"});
    S("mgl.sem.role_mismatch", "plan", "TRACK T { ROLE <<{v}>>; ENGINE bass_octave }", {"drums", "pad", "lead"});
    S("mgl.sem.unknown_chord", "plan", "HARMONY { Dm | <<{v}>> }", {"Dzz", "Cqq", "Ezz7", "Fxx"});
    S("mgl.sem.unknown_engine", "plan", "TRACK T { ENGINE <<{v}>> }", {"bass_octav", "drums_rok", "no_such_engine", "pad_voice"});
    S("mgl.sem.unknown_param", "plan", "TRACK T { ENGINE bass_octave; PARAM <<{v}>> = 1 }", {"zz_not_a_param", "wobble", "colour", "speed_x"});
    S("mgl.sem.unknown_reference", "plan", "THEME MAIN { MOTIF D4 }\nTRACK LEAD { THEME <<{v}>> }", {"MIAN", "HOOK", "MAIN2", "X"});
    S("mgl.sem.unknown_role", "plan", "TRACK T { ROLE <<{v}>> }", {"kazoo", "banjo_x", "singer", "noise"});
    S("mgl.sem.unknown_scale", "plan", "KEY <<D_{v}>>", {"LYDIAN_SHARP9", "NOSUCHMODE", "WEIRD", "MAJORX"});

    // ---- time ----
    S("mgl.time.bar_range", "plan", "TEMPO 100 AT BAR <<{v}>>", {"1000001", "2000000", "5000000"});
    S("mgl.time.beat_out_of_bar", "plan", "TEMPO 100 AT BAR 3 BEAT <<{v}>>", {"5", "6", "9", "17/2"});
    S("mgl.time.before_start", "plan", "PICKUP 1/4\nTEMPO 90 AT BAR 0 BEAT <<{v}>>", {"3", "2", "5/2"});
    S("mgl.time.beyond_end", "plan", "SECTION A 4 BARS\nTEMPO 100 AT BAR <<{v}>>", {"5", "6", "9", "20"});
    S("mgl.time.inexact", "plan", "PPQ 24\nTEMPO 90 AT BAR 2 BEAT <<{v}>>", {"8/7", "9/7", "10/7", "12/11"});
    S("mgl.time.pickup_too_long", "plan", "PICKUP <<{v}>>", {"1/1", "2/1", "1/1."});
    S("mgl.time.pickup_unrepresentable", "plan", "PICKUP <<{v}>>", {"1/8t", "1/4t3:2", "1/16t"});
    S("mgl.cue.unreachable", "plan", "TEMPO 120\nCUE <<{v}>> SECONDS\nSECTION A 4 BARS", {"60", "90", "120"});  // MG-2339
    S("mgl.time.ppq_indivisible", "plan", "PPQ 25\nMETER <<{v}>>", {"3/8", "7/8", "5/16"});

    // ---- motif ----
    S("mgl.motif.argument", "plan", "{\"mgl_version\":1,\"themes\":[{\"name\":\"T\",\"motif\":[\"C4\"],\"transforms\":[{\"op\":\"{v}\"}]}]}",
      {"invert", "transpose", "augment"}, "/themes/0/transforms/0", "-");
    S("mgl.motif.contradiction", "plan", "THEME {v} { MOTIF C4; <<INTERVALS>> C4 2 }", {"T", "HOOK", "M"}, {}, "-");
    S("mgl.motif.cycle", "plan", "THEME M { MOTIF C4 }\nPHRASE {v} { M; <<{v}>> }", {"A", "B", "P"});
    S("mgl.motif.duplicate_name", "plan", "THEME {v} { MOTIF C4 }\nPHRASE <<{v}>> { REST 1/4 }", {"M", "HOOK", "T"});
    S("mgl.motif.factor", "plan", "THEME T { MOTIF C4; TRANSFORM AUGMENT <<{v}>> }", {"65", "100", "1/65", "1/100"});
    S("mgl.motif.fragment_range", "plan", "THEME T { MOTIF C4 D4; TRANSFORM FRAGMENT <<{v}>> }", {"2..3", "3..4", "1..9", "5..6"});
    S("mgl.motif.out_of_key", "plan", "KEY C_MAJOR\nTHEME {v} { MOTIF C5 E5 G5; TRANSFORM <<TRANSPOSE>> 2 }", {"T", "HOOK", "M"}, {}, "-");
    S("mgl.motif.upbeat", "plan", "THEME T { MOTIF G4 C5 E5 G5; PICKUP <<{v}>> }", {"1/8", "3/8", "1/1", "2/1"});
    S("mgl.motif.range", "plan", "THEME T { MOTIF G9; TRANSFORM TRANSPOSE <<{v}>> }", {"1", "2", "5", "12"});
    {
        std::string chain = "THEME M { MOTIF C4 }\n";
        for (int i = 0; i < 70; ++i) chain += "PHRASE P" + std::to_string(i) + " { " + (i == 0 ? std::string("M") : "P" + std::to_string(i - 1)) + " }\n";
        S("mgl.motif.too_deep", "plan", chain + "TRACK T { THEME <<{v}>> }", {"P69", "P68", "P67"}, {}, "-");
    }

    // ---- harmony ----
    S("mgl.harm.bar_range", "plan", "KEY C_MAJOR\nHARMONY { C | F ; MODULATE A_MINOR AT BAR <<{v}>> }", {"9", "3", "12", "100"});
    S("mgl.harm.cadence_mismatch", "plan", "KEY D_MINOR\nHARMONY { i | iv | iv | {v} ; CADENCE <<AUTHENTIC>> }", {"i", "iv"}, {}, "AUTHENTIC");
    S("mgl.harm.duplicate_modulation", "plan", "KEY C_MAJOR\nHARMONY { C | F ; MODULATE A_MINOR AT BAR {v}; <<MODULATE>> E_MINOR AT BAR {v} }", {"2", "1"}, {}, "-");
    S("mgl.harm.inexact_split", "plan", "PPQ 24\nMETER 7/8\nHARMONY { <<{v}>> }", {"C F G Am Dm", "C D E F G", "Am Dm G C F"}, {}, "-");
    S("mgl.harm.lock_range", "plan", "HARMONY { C | F | G | C ; LOCK BARS <<{v}>> }", {"3..9", "1..5", "4..12", "2..7"});
    S("mgl.harm.roman_without_key", "plan", "HARMONY { <<{v}>> | V }", {"I", "ii", "IV", "vi"});
    S("mgl.harm.too_long", "plan", "HARMONY { <<[ [ [ C ] x64 ] x64 ] x{v}>> }", {"17", "20", "64"}, {}, "-");
    S("mgl.harm.unknown_roman", "plan", "KEY C_MAJOR\nHARMONY { <<{v}>> }", {"V13x", "IIx", "viiq", "Iz"});

    // ---- arrangement ----
    S("mgl.arr.channel_conflict", "plan", "SECTION A 4 BARS\nTRACK A { ROLE pad; CHANNEL {v}; PROGRAM 1 }\nTRACK <<B>> { ROLE pad; CHANNEL {v}; PROGRAM 5 }",
      {"1", "2", "5", "9"}, {}, "-");
    S("mgl.arr.duplicate_override", "plan", "SECTION {v} 4 BARS\nTRACK T { IN {v} { MUTE }; <<IN>> {v} { DENSITY 0.2 } }", {"A", "VERSE", "B"}, {}, "-");
    S("mgl.arr.energy_to_without_energy", "plan", "{\"mgl_version\":1,\"sections\":[{\"name\":\"A\",\"bars\":4,\"energy_to\":{v}}]}", {"0.5", "0.2", "1"},
      "/sections/0/energy_to", "-");
    S("mgl.arr.inactive_section", "plan", "SECTION A 4 BARS\nSECTION {v} 4 BARS\nTRACK T { SECTIONS A; IN <<{v}>> { MUTE } }", {"B", "C", "OUTRO"});
    S("mgl.arr.instrument_role", "plan", "TRACK B { ROLE bass; INSTRUMENT <<{v}>> }", {"flute", "violin", "trumpet"});
    {
        std::string tracks;
        for (int i = 0; i < 16; ++i) tracks += "TRACK M" + std::to_string(i) + " { ROLE lead }\n";
        S("mgl.arr.too_many_tracks", "plan", tracks + "TRACK <<{v}>> { ROLE lead }", {"X1", "X2", "EXTRA"});
    }
    S("mgl.arr.unknown_instrument", "plan", "TRACK B { ROLE bass; INSTRUMENT <<{v}>> }", {"electrik_bass", "pianoo", "kazooo", "synth_x"});

    // ---- lint ----
    S("lint.band.sustained_overlap", "plan",
      lintSong(kLintSections, kLintHarmony, kLintTheme, std::string(kLintPad) + "TRACK <<{v}>> { ENGINE comp_comping; ROLE PIANO; REGISTER C3..G4; PROGRAM 0 }"),
      {"KEYS", "PIANO", "EP"}, {}, "-");
    {
        std::string leads;
        for (int i = 1; i <= 13; ++i) leads += "TRACK LEAD" + std::to_string(i) + " { ROLE LEAD; THEME HOOK; PROGRAM 81 }\n";
        S("lint.channels.budget", "plan",
          lintSong(kLintSections, kLintHarmony, kLintTheme, "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4; PROGRAM 89 }\n" + leads +
                                                               "TRACK <<{v}>> { ROLE LEAD; THEME HOOK; PROGRAM 81 }"),
          {"LEADX", "SOLO", "TOP"}, {}, "-");
    }
    S("lint.directive.no_effect", "plan",
      lintSong(kLintSections, "HARMONY loop { C | Am | F | G; <<VOICING>> {v} }\n", kLintTheme, "TRACK LEAD { ROLE LEAD; THEME HOOK; PROGRAM 81 }\n"), {"OPEN", "CLOSE"}, {}, "-");
    S("lint.names.duplicate", "plan", lintSong(std::string(kLintSections) + "SECTION <<{v}>> 8 BARS { TYPE VERSE; HARMONY loop }\n", kLintHarmony, kLintTheme, kLintPad),
      {"VERSE", "CHORUS"});
    S("lint.range.role_gate", "plan", lintSong(kLintSections, kLintHarmony, kLintTheme, std::string(kLintPad) + "TRACK <<{v}>> { ENGINE bass_octave; ROLE BASS; REGISTER C1..E2; PROGRAM 33 }"),
      {"LOWB", "SUB", "BASS2"});
    S("lint.register.engine_minimum", "plan",
      lintSong(kLintSections, kLintHarmony, kLintTheme, std::string(kLintPad) + "TRACK <<{v}>> { ENGINE gv_ghost_variation; ROLE PIANO; REGISTER F1..C3; PROGRAM 4 }"),
      {"KEYS", "PIANO", "GHOST"});
    S("lint.register.missing", "plan",
      lintSong(kLintSections, kLintHarmony, kLintTheme, "TRACK <<{v}>> { ENGINE pad_voice_led; ROLE PAD; PROGRAM 89 }\nTRACK LEAD { ROLE LEAD; THEME HOOK; PROGRAM 81 }"),
      {"PAD", "WASH", "PADS"});
    S("lint.theme.bar_sum", "plan",
      lintSong(kLintSections, kLintHarmony, "THEME <<{v}>> { MOTIF C5 E5 A4 C5 F4 A4 G4 B4 C5; RHYTHM 1/2 1/2 1/2 1/2 1/2 1/2 1/2 1/2 1/4 }\n",
               "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4; PROGRAM 89 }\nTRACK LEAD { ROLE LEAD; THEME {v}; PROGRAM 81 }"),
      {"HOOK", "RIFF", "LINE"});
    S("lint.theme.barline_crossing", "plan",
      lintSong(kLintSections, kLintHarmony, "THEME <<{v}>> { MOTIF C5 E5 G4 A4 C5 F4 A4 G4 B4; RHYTHM 1/2 1/4 1/2 1/4 1/2 1/2 1/2 1/2 1/2 }\n",
               "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4; PROGRAM 89 }\nTRACK LEAD { ROLE LEAD; THEME {v}; PROGRAM 81 }"),
      {"HOOK", "RIFF", "LINE"});
    S("lint.theme.loop_length", "plan",
      lintSong("SECTION VERSE 6 BARS { TYPE VERSE; HARMONY loop }\nSECTION CHORUS 6 BARS { TYPE CHORUS; HARMONY loop }\n", kLintHarmony,
               "THEME <<{v}>> { MOTIF C5 E5 A4 C5 F4 A4; RHYTHM 1/2 1/2 1/2 1/2 1/2 1/2 }\n",
               "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4; PROGRAM 89 }\nTRACK LEAD { ROLE LEAD; THEME {v}; PROGRAM 81 }"),
      {"HOOK", "RIFF", "LINE"}, {}, "-");
    S("lint.theme.key_mismatch", "plan",
      "KEY E_DORIAN\nSECTION C1 1 BAR\nSECTION C2 1 BAR { HARMONY lift }\nHARMONY main { i }\nHARMONY lift { i; MODULATE F#_DORIAN AT BAR 1 }\n"
      "THEME {v} { MOTIF E5 G5 B5 E6 }\nTRACK LEAD { ROLE LEAD; THEME {v}; <<KEY_CHANGE>> KEEP }",
      {"HOOK", "RIFF", "LINE"}, {}, "-");  // MG-3760
    S("lint.theme.section_length", "plan",
      lintSong("SECTION <<{v}>> 6 BARS { TYPE VERSE; HARMONY loop }\nSECTION CHORUS 8 BARS { TYPE CHORUS; HARMONY loop }\n", kLintHarmony, kLintTheme, kLintPad),
      {"VERSE", "INTRO", "PART"}, {}, "-");
    S("lint.theme.strong_beat_chord", "plan",
      lintSong(kLintSections, kLintHarmony, "THEME <<{v}>> { MOTIF D5 E5 A4 C5 F4 A4 G4 B4; RHYTHM 1/2 1/2 1/2 1/2 1/2 1/2 1/2 1/2 }\n",
               "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4; PROGRAM 89 }\nTRACK LEAD { ROLE LEAD; THEME {v}; PROGRAM 81 }"),
      {"HOOK", "RIFF", "LINE"}, {}, "-");
    {
        std::string tracks;
        for (int i = 0; i < 110; ++i) tracks += "TRACK P" + std::to_string(i) + " { ENGINE pad_voice_led; ROLE PAD }\n";
        S("lint.too_many_findings", "plan", tracks + "TRACK {v} { ROLE PAD }", {"Z1", "Z2"}, "-", "-");
    }

    // ---- compile ----
    S("mgl.compile.empty_track", "plan", song + "TRACK <<{v}>> { ROLE pad }", {"EMPTY", "PAD", "SPARE"});
    S("mgl.compile.energy_arranged", "plan", "<<ARRANGE>> ENERGY\n" + song + "TRACK P { ENGINE pad_voice_led; ROLE PAD; CHANNEL {v} }", {"1", "2", "3"}, {},
      "-");  // MG-3756
    S("mgl.compile.ending", "plan", "KEY C_MAJOR\nSECTION A 2 BARS { <<ENDING>> {v} }\nHARMONY main { C | G }\nTRACK P { ENGINE pad_voice_led; ROLE PAD }",
      {"HIT", "FADE", "FADE 1 BAR", "HIT AT BEAT 3"}, {}, "-");  // MG-3759
    S("mgl.compile.no_sections", "plan", "TRACK <<{v}>> { ROLE pad }", {"T", "LEAD", "PAD"}, "-", "-");
    S("mgl.compile.drum_map", "plan", "SECTION A 1 BARS\nTRACK D { ROLE drums; DRUM_MAP <<36>> 38 }\nPATCH TRACK D BAR 1 { NOTE {v} AT BAR 1 LENGTH 1/4 }",
      {"C#3", "D3", "F3"}, {}, "-");
    S("mgl.compile.mark_only", "plan",
      "SECTION A 1 BARS\nTRACK L { ROLE lead }\nPATCH TRACK L BAR 1 { <<NOTE>> C5 AT BAR 1 LENGTH 1/4 ARTICULATION {v} }",
      {"STACCATO", "ACCENT", "TENUTO"}, {}, "-");  // MG-4839
    S("mgl.compile.max_leap", "plan", "SECTION A 1 BARS\nTHEME T { MOTIF C4 {v}; RHYTHM 1/2 1/2 }\nTRACK L { ROLE lead; THEME T; MAX_LEAP <<5>> }",
      {"C5", "G4", "A4"}, {}, "-");
    S("mgl.compile.upbeat_silent", "plan",
      "SECTION A 4 BARS\nTHEME T { MOTIF G4 C5 E5 G5; PICKUP <<1/4>> }\nTRACK L { ROLE lead; THEME T; CHANNEL {v} }", {"1", "2", "3"}, {}, "-");
    S("mgl.compile.pickup_empty", "plan", "PICKUP <<1/4>>\n" + song + "TRACK L { ROLE lead; THEME T; CHANNEL {v} }", {"1", "2", "3"}, {}, "-");
    S("mgl.compile.genre_default", "plan", "GENRE FUNK\n" + song + "TRACK <<{v}>> { ROLE bass }", {"BASS", "LOW", "B2"});  // MG-3763
    // MG-1401: GENRE is the one construct left on mgl.compile.unrealized; a FOLLOW TRACK is a no-op construct (mgl.compile.no_effect).
    S("mgl.compile.unrealized", "plan", "GENRE <<{v}>>\n" + song + "TRACK BASS { ENGINE bass_octave }", {"FUNK", "ROCK", "JAZZ"}, {}, "-");
    S("mgl.compile.no_effect", "plan", song + "TRACK BASS { ENGINE bass_octave }\nTRACK <<{v}>> { ENGINE arp_up; FOLLOW TRACK BASS }", {"ARP", "LINE", "B2"}, {}, "-");
    S("mgl.compile.voicing_heard", "plan",
      "KEY C_MAJOR\nSECTION A 4 BARS\n<<HARMONY>> { C | Am | F | G; VOICING {v} }\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C2..C7 }",
      {"CLOSE", "OPEN", "DROP2"}, {}, "-");
    S("mgl.compile.sound_rules", "plan", "KEY A_MINOR\nSECTION A 2 BARS\nTRACK <<{v}>> { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6 }", {"ARP", "A2", "RIFF"}, {}, "-");
    S("mgl.compile.setting_silences", "plan", song + "TRACK <<{v}>> { ENGINE bass_octave; ROLE bass; REGISTER A1..A2; DENSITY 0 }", {"BASS", "LOW", "B2"}, {}, "-");  // MG-4183
    S("mgl.compile.theme_loop", "plan",
      "KEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 4 BARS { HARMONY h }\nHARMONY h { C | Am | F | G }\n"
      "THEME T { MOTIF C5 E5 G5; RHYTHM 1/1 1/1 1/1 }\nTRACK <<{v}>> { ROLE lead; THEME T; FOLLOW HARMONY h }",
      {"L", "LEAD", "MEL"}, {}, "-");
    S("mgl.compile.density_strong_beats", "plan", song + "TRACK <<{v}>> { ENGINE arp_up; ROLE lead; REGISTER C4..C6; DENSITY 0.5 }", {"ARP", "A2", "RIFF"});
    S("mgl.compile.engine_fallback", "plan", song + "TRACK <<{v}>> { ENGINE bass_octave; ROLE lead; REGISTER C4..F4 }", {"B", "LOW", "B2"});

    // ---- patch (applied by compile) ----
    S("mgl.patch.argument", "plan",
      "{\"mgl_version\":1,\"sections\":[{\"name\":\"A\",\"bars\":2}],\"tracks\":[{\"name\":\"T\",\"role\":\"lead\"}],"
      "\"patches\":[{\"track\":\"T\",\"from\":1,\"to\":1,\"ops\":[{\"op\":\"{v}\"}]}]}",
      {"velocity", "note", "cc", "bend"}, "/patches/0/ops/0", "{v}");
    S("mgl.patch.region", "plan", "SECTION A 4 BARS\nTRACK T { ROLE lead }\nPATCH TRACK T BARS <<{v}>> { CLEAR }", {"3..1", "4..2", "0..1"});
    S("mgl.patch.beyond_song", "plan", "SECTION A 4 BARS\nTRACK T { ROLE lead }\nPATCH TRACK T BARS <<{v}>> { CLEAR }", {"5..5", "9..9", "12..14"});  // MG-1716
    S("mgl.patch.unknown_track", "plan", "SECTION A 4 BARS\nTRACK T { ROLE lead }\nPATCH TRACK <<{v}>> BARS 1..1 { CLEAR }", {"X", "MEL", "LEAD"});
    S("mgl.patch.outside_region", "plan", "SECTION A 4 BARS\nTRACK T { ROLE lead }\nPATCH TRACK T BARS 1..1 { <<NOTE>> G4 AT BAR {v} BEAT 1 LENGTH 1/4 }", {"2", "3", "4"}, {}, "-");
    S("mgl.patch.overlap", "plan",
      "SECTION A 4 BARS\nTRACK T { ROLE lead }\nPATCH TRACK T BARS 1..1 { NOTE {v} AT BAR 1 BEAT 1 LENGTH 1/2; <<NOTE>> {v} AT BAR 1 BEAT 2 LENGTH 1/4 }",
      {"G4", "C5", "E4"}, {}, "-");
    S("mgl.patch.boundary_note", "plan",
      "SECTION A 4 BARS\nTHEME T { MOTIF C5; RHYTHM 1/1. }\nTRACK L { ROLE lead; THEME T }\nPATCH TRACK L BARS 1..1 { <<VELOCITY>> {v} }", {"90", "100"}, {}, "-");

    // ---- format, migrate, transaction, decompile ----
    S("mgl.fmt.comments_dropped", "format", "<<// {v}>>\nTRACK T { }", {"note", "keep me", "todo"}, "-", "-");
    S("mgl.migrate.bad_version", "migrate", "{\"mgl_version\":\"{v}\"}", {"1", "x", "1.0"}, "/mgl_version", "-");
    S("mgl.migrate.newer_version", "migrate", "{\"mgl_version\":{v}}", {"99", "50", "7"}, "/mgl_version");
    S("mgl.migrate.unknown_format", "migrate", "{v}", {"[1]", "\"x\"", "3"}, "", "-");
    S("mgl.migrate.unsupported_version", "migrate", "{\"mgl_version\":{v}}", {"-1", "-5"}, "/mgl_version");
    S("mgl.tx.schema.json_parse", "tx", "{\"mgl_patch\":1,{v}", {"", "\"ops\":[", "]"}, "", "-");
    S("mgl.tx.schema.not_object", "tx", "{v}", {"[]", "[1]", "\"x\""}, "", "-");
    S("mgl.tx.schema.version", "tx", "{\"mgl_patch\":{v},\"base_revision\":\"r\",\"ops\":[{\"op\":\"adjust_track\",\"track\":\"T\"}]}", {"2", "0", "9"}, "/mgl_patch");
    S("mgl.tx.schema.empty", "tx", "{\"mgl_patch\":1,\"base_revision\":\"{v}\",\"ops\":[]}", {"r1", "r2"}, "/ops", "-");
    S("mgl.tx.schema.missing_field", "tx", "{\"mgl_patch\":1,\"base_revision\":\"r\",\"ops\":[{\"op\":\"{v}\"}]}", {"adjust_track", "replace_motif"}, "/ops/0", "-");
    S("mgl.tx.schema.type", "tx", "{\"mgl_patch\":1,\"base_revision\":\"r\",\"ops\":[{\"op\":\"adjust_track\",\"track\":{v}}]}", {"1", "true", "[]"}, "/ops/0/track", "-");
    S("mgl.tx.schema.unknown_field", "tx", "{\"mgl_patch\":1,\"base_revision\":\"r\",\"{v}\":1,\"ops\":[{\"op\":\"adjust_track\",\"track\":\"T\"}]}",
      {"foo", "extra", "colour"}, "/{v}");
    {
        std::string ops;
        for (int i = 0; i < 260; ++i) ops += std::string(i ? "," : "") + "{\"op\":\"adjust_track\",\"track\":\"T\"}";
        S("mgl.tx.schema.too_many_ops", "tx", "{\"mgl_patch\":1,\"base_revision\":\"{v}\",\"ops\":[" + ops + "]}", {"r1", "r2"}, "/ops", "-");
    }
    S("mgl.decompile.midi", "midi", "{v}", {"00", "4d546864", "ffffffff", "4d54686400000006"}, "-", "-");

    // ---- bounded collector ----
    S("mgl.too_many_diagnostics", "plan", repeat("@ ", 120) + "{v}", {"", "@", "$"}, "-", "-");
    return v;
}

// ---------------- instances ----------------
int codePointColumn(const std::string& line, std::size_t byteOffset) {
    int col = 1;
    for (std::size_t i = 0; i < byteOffset && i < line.size(); ++i)
        if ((static_cast<unsigned char>(line[i]) & 0xC0) != 0x80) ++col;
    return col;
}

bool isJsonKind(const std::string& kind) { return kind == "jsonschema" || kind == "migrate" || kind == "tx" || kind == "ast"; }

}  // namespace

const std::vector<DiagnosticSeed>& diagnosticSeeds() {
    static const std::vector<DiagnosticSeed> s = buildSeeds();
    return s;
}

SeedInstance seedInstance(const DiagnosticSeed& seed, int variant) {
    SeedInstance in;
    in.code = seed.code;
    in.kind = seed.kind;
    const std::size_t n = std::max<std::size_t>(1, seed.values.size());
    const std::string value = seed.values.empty() ? std::string() : seed.values[static_cast<std::size_t>(variant) % n];
    const int extraLines = variant / static_cast<int>(n);
    std::string t = replaceAll(seed.templ, "{v}", value);
    const bool json = isJsonKind(seed.kind) || (seed.kind == "plan" && !t.empty() && (t[0] == '{' || t[0] == '['));
    if (!json && seed.kind != "midi") {
        std::string head;
        if (!t.empty() && t[0] == '!') {
            t.erase(0, 1);
        } else if (seed.kind == "plan" || seed.kind == "format") {
            head = "MGL 1\n";
        }
        for (int i = 0; i < extraLines; ++i) head += "// variant line " + std::to_string(i + 1) + "\n";
        if (!head.empty() && t.rfind("MGL ", 0) == 0) {
            // header lines go after an explicit MGL header
            const auto nl = t.find('\n');
            t = t.substr(0, nl + 1) + head.substr(head.find('\n') == std::string::npos ? 0 : 0) + t.substr(nl + 1);
        } else {
            t = head + t;
        }
    }
    const auto open = t.find(kOpen);
    const auto close = open == std::string::npos ? std::string::npos : t.find(kClose, open + 2);
    std::string spanText;
    if (open != std::string::npos && close != std::string::npos) {
        spanText = t.substr(open + 2, close - open - 2);
        const std::size_t lineStart = t.rfind('\n', open) == std::string::npos ? 0 : t.rfind('\n', open) + 1;
        in.line = 1 + static_cast<int>(std::count(t.begin(), t.begin() + static_cast<std::ptrdiff_t>(open), '\n'));
        t.erase(close, 2);
        t.erase(open, 2);
        const std::size_t lineEnd = t.find('\n', lineStart);
        const std::string line = t.substr(lineStart, lineEnd == std::string::npos ? std::string::npos : lineEnd - lineStart);
        in.colFrom = codePointColumn(line, open - lineStart);
        in.colTo = codePointColumn(line, open - lineStart + spanText.size());  // one past the last code point
    }
    in.text = t;
    if (json) in.pointer = replaceAll(seed.pointer, "{v}", value);
    else if (seed.pointer == "-") in.pointer = "-";
    in.offending = seed.offending == "-" ? std::string() : seed.offending.empty() ? (json ? value : spanText) : replaceAll(seed.offending, "{v}", value);
    return in;
}

namespace {

// ---------------- pipelines ----------------
std::vector<Diagnostic> lintAsDiagnostics(const LintReport& lr) {
    std::vector<Diagnostic> out;
    for (const auto& f : lr.findings) out.push_back(Diagnostic{f.severity, f.rule, f.message, f.path, f.location, f.hint});
    return out;
}

std::vector<std::uint8_t> fromHex(const std::string& h) {
    std::vector<std::uint8_t> b;
    for (std::size_t i = 0; i + 1 < h.size(); i += 2) b.push_back(static_cast<std::uint8_t>(std::stoi(h.substr(i, 2), nullptr, 16)));
    return b;
}

std::vector<Diagnostic> runPlan(const std::string& text) {
    std::vector<Diagnostic> out;
    auto add = [&](const std::vector<Diagnostic>& ds) { out.insert(out.end(), ds.begin(), ds.end()); };
    PlanLoad loaded = loadPlanSource(text);
    add(loaded.diagnostics);
    if (!loaded.document) return out;
    const Document& doc = *loaded.document;
    PreviewOptions po;
    po.limits.maxNotes = 20000;
    const PreviewReport pv = previewCompile(doc, po);
    add(pv.diagnostics);
    add(lintAsDiagnostics(lintPlan(doc)));
    if (pv.ok && pv.estimate.noteUpperBound <= 80000) {
        CompileOptions co;
        co.seed = 1;
        co.limits.maxNotes = 20000;
        add(compile(doc, co).diagnostics);
    }
    return out;
}

std::vector<Diagnostic> runInstance(const SeedInstance& in) {
    try {
        if (in.kind == "plan") return runPlan(in.text);
        if (in.kind == "format") return formatSource(in.text, OutputForm::Text).diagnostics;
        if (in.kind == "tx") return loadTransactionJson(in.text).diagnostics;
        if (in.kind == "midi") return decompileMidi(fromHex(in.text)).diagnostics;
        auto parsed = Json::parse(in.text);
        if (!parsed.ok()) return {};
        if (in.kind == "jsonschema") return validateJsonSchema(mglJsonSchema(), parsed.value());
        if (in.kind == "ast") return fromJson(parsed.value()).diagnostics;
        if (in.kind == "migrate") {
            std::vector<Diagnostic> out;
            const auto info = detectVersion(parsed.value());
            if (info.error) out.push_back(*info.error);
            const auto m = migrateJson(parsed.value());
            out.insert(out.end(), m.diagnostics.begin(), m.diagnostics.end());
            return out;
        }
    } catch (const std::exception& e) {
        return {Diagnostic{Severity::Error, "census.exception", e.what(), {}, {}, {}}};
    }
    return {};
}

}  // namespace

std::vector<Diagnostic> runSeedInstance(const SeedInstance& instance) { return runInstance(instance); }

namespace {

bool pointerPrefix(const std::string& path, const std::string& pointer) {
    if (path == pointer) return true;
    if (path.empty()) return false;
    return pointer.size() > path.size() && pointer.compare(0, path.size(), path) == 0 && pointer[path.size()] == '/';
}

// Column window: from the start of the token before the span to the end of the token after it (whitespace tokens).
std::pair<int, int> window(const std::string& text, int line, int colFrom, int colTo) {
    std::size_t pos = 0;
    for (int l = 1; l < line && pos != std::string::npos; ++l) {
        pos = text.find('\n', pos);
        if (pos != std::string::npos) ++pos;
    }
    if (pos == std::string::npos) return {colFrom, colTo};
    const std::size_t end = text.find('\n', pos);
    const std::string ln = text.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
    struct Tok { int from, to; };
    std::vector<Tok> toks;
    for (std::size_t i = 0; i < ln.size();) {
        while (i < ln.size() && (ln[i] == ' ' || ln[i] == '\t' || ln[i] == '\r')) ++i;
        if (i >= ln.size()) break;
        const std::size_t b = i;
        while (i < ln.size() && ln[i] != ' ' && ln[i] != '\t' && ln[i] != '\r') ++i;
        toks.push_back({codePointColumn(ln, b), codePointColumn(ln, i)});
    }
    int lo = colFrom, hi = std::max(colTo, colFrom + 1);
    for (std::size_t k = 0; k < toks.size(); ++k) {
        const bool overlaps = toks[k].from < std::max(colTo, colFrom + 1) && toks[k].to > colFrom;
        if (!overlaps) continue;
        lo = std::min(lo, k > 0 ? toks[k - 1].from : toks[k].from);
        hi = std::max(hi, k + 1 < toks.size() ? toks[k + 1].to : toks[k].to);
    }
    return {lo, hi};
}

struct Scored {
    bool reached = false;
    Severity severity = Severity::Error;
    bool hint = false;
    std::array<int, 4> q{-1, -1, -1, -1};  // -1 not scored, 0 miss, 1 hit
};

Scored score(const SeedInstance& in, const std::vector<Diagnostic>& ds, int lineFrom = 0, int lineTo = 0) {
    Scored s;
    const Diagnostic* d = nullptr;
    for (const auto& x : ds)
        if (x.code == in.code) {
            d = &x;
            break;
        }
    if (!d) return s;
    s.reached = true;
    s.severity = d->severity;
    s.hint = !d->hint.empty();
    s.q[0] = findDiagnosticCode(d->code) ? 1 : 0;
    if (lineFrom > 0) {
        s.q[1] = d->location.line >= lineFrom && d->location.line <= lineTo ? 1 : 0;
    } else if (in.pointer == "-") {
        // no locator by design: Q2 not scored
    } else if (!in.pointer.empty() || isJsonKind(in.kind) || (!in.text.empty() && (in.text[0] == '{' || in.text[0] == '['))) {
        s.q[1] = pointerPrefix(d->path, in.pointer) ? 1 : 0;
    } else if (in.line > 0) {
        const auto [lo, hi] = window(in.text, in.line, in.colFrom, in.colTo);
        s.q[1] = d->location.line == in.line && d->location.column >= lo && d->location.column < hi ? 1 : 0;
    }
    if (!in.offending.empty()) s.q[2] = d->message.find(in.offending) != std::string::npos ? 1 : 0;
    s.q[3] = d->hint.empty() ? 0 : 1;
    return s;
}

std::string fmtRate(std::size_t hits, std::size_t n) {
    if (n == 0) return "-";
    const auto w = wilsonInterval(hits, n);
    char buf[96];
    std::snprintf(buf, sizeof buf, "%.3f [%.3f, %.3f] (%zu/%zu)", w.rate, w.low, w.high, hits, n);
    return buf;
}

Json rowJson(const CensusRow& r) {
    Json j = Json::object();
    j["key"] = r.key;
    j["stage"] = r.stage;
    j["severity"] = r.severity;
    j["seeded"] = static_cast<std::int64_t>(r.seeded);
    j["reached"] = static_cast<std::int64_t>(r.reached);
    Json q = Json::array();
    for (int k = 0; k < 4; ++k) {
        Json e = Json::object();
        const auto w = wilsonInterval(r.hits[k], r.scored[k]);
        e["hits"] = static_cast<std::int64_t>(r.hits[k]);
        e["scored"] = static_cast<std::int64_t>(r.scored[k]);
        char buf[32];
        std::snprintf(buf, sizeof buf, "%.3f", w.rate);
        e["rate"] = std::string(buf);
        std::snprintf(buf, sizeof buf, "%.3f", w.low);
        e["low"] = std::string(buf);
        std::snprintf(buf, sizeof buf, "%.3f", w.high);
        e["high"] = std::string(buf);
        q.push(e);
    }
    j["q"] = q;
    return j;
}

void addTo(CensusRow& r, const Scored& s) {
    ++r.seeded;
    if (!s.reached) return;
    ++r.reached;
    if (s.hint) ++r.withHint;
    for (int k = 0; k < 4; ++k)
        if (s.q[k] >= 0) {
            ++r.scored[k];
            r.hits[k] += static_cast<std::size_t>(s.q[k]);
        }
}

}  // namespace

CensusReport runDiagnosticCensus(const CensusOptions& options) {
    CensusReport rep;
    const auto& seeds = options.seeds ? *options.seeds : diagnosticSeeds();
    std::map<std::string, CensusRow> errors, warnings;
    std::map<std::string, std::set<std::string>> observedSeverity;
    std::set<std::string> unregistered;
    auto rowFor = [&](std::map<std::string, CensusRow>& m, const std::string& code) -> CensusRow& {
        CensusRow& r = m[code];
        if (r.key.empty()) {
            r.key = code;
            const auto* e = findDiagnosticCode(code);
            r.stage = e ? e->stage : "unregistered";
            r.severity = e ? e->severity : "error";
        }
        return r;
    };
    auto observe = [&](const std::vector<Diagnostic>& ds) {
        for (const auto& d : ds)
            if (!findDiagnosticCode(d.code)) unregistered.insert(d.code);
    };
    auto account = [&](const std::string& code, const Scored& s) {
        const auto* e = findDiagnosticCode(code);
        const bool isError = s.reached ? s.severity == Severity::Error : (!e || e->severity == "error");
        CensusRow& r = rowFor(isError ? errors : warnings, code);
        addTo(r, s);
        if (s.reached) observedSeverity[code].insert(severityName(s.severity));
    };
    std::map<std::string, std::size_t> perSeedIndex;
    for (const auto& seed : seeds) {
        const std::size_t seedNo = perSeedIndex[seed.code]++;
        for (int i = 0; i < options.variants; ++i) {
            const SeedInstance in = seedInstance(seed, i);
            if (in.line == 0 && in.pointer.empty() && !isJsonKind(in.kind) && !(in.text.size() && (in.text[0] == '{' || in.text[0] == '[')) &&
                in.kind != "midi") {
                if (i == 0) rep.malformed.push_back(seed.code + " #" + std::to_string(seedNo) + ": no marked span and no '-' locator opt-out");
            }
            const auto ds = runInstance(in);
            observe(ds);
            account(seed.code, score(in, ds));
            ++rep.instances;
        }
    }
    if (options.fuzzPerClass > 0) {
        GrammarFuzzOptions fo;
        fo.k = options.fuzzPerClass;
        fo.valid = false;
        fo.stability = false;
        const auto fr = runGrammarFuzz(fo);
        for (const auto& c : fr.cases) {
            if (c.mode != "invalid" || c.expectedCode.empty() || c.expectedCode.back() == '.') continue;
            SeedInstance in;
            in.code = c.expectedCode;
            in.kind = "plan";
            in.text = c.text;
            const auto ds = runPlan(c.text);
            observe(ds);
            account(c.expectedCode, score(in, ds, c.expectedLineFrom, c.expectedLineTo));
            ++rep.fuzzInstances;
        }
    }
    std::map<std::string, CensusRow> stages;
    for (auto& [code, r] : errors) {
        rep.codes.push_back(r);
        CensusRow& s = stages[r.stage];
        s.key = r.stage;
        s.stage = r.stage;
        s.severity = "error";
        s.seeded += r.seeded;
        s.reached += r.reached;
        s.withHint += r.withHint;
        for (int k = 0; k < 4; ++k) {
            s.hits[k] += r.hits[k];
            s.scored[k] += r.scored[k];
            rep.totalHits[k] += r.hits[k];
            rep.totalScored[k] += r.scored[k];
        }
    }
    for (auto& [k, s] : stages) rep.stages.push_back(s);
    for (auto& [k, r] : warnings) rep.warnings.push_back(r);
    // Reached counts per code over both blocks.
    std::map<std::string, std::size_t> reached, withHint;
    for (const auto& r : rep.codes) reached[r.key] += r.reached, withHint[r.key] += r.withHint;
    for (const auto& r : rep.warnings) reached[r.key] += r.reached, withHint[r.key] += r.withHint;
    std::set<std::string> seededCodes;
    for (const auto& s : seeds) seededCodes.insert(s.code);
    for (const auto& c : seededCodes)
        if (reached[c] < static_cast<std::size_t>(kCensusMinInstances)) rep.unreached.push_back(c + " " + std::to_string(reached[c]));
    for (const auto& [code, sev] : observedSeverity) {
        const auto* e = findDiagnosticCode(code);
        if (!e) continue;
        if (sev.size() != 1 || *sev.begin() != e->severity) {
            std::string seen;
            for (const auto& x : sev) seen += (seen.empty() ? "" : "+") + x;
            rep.disagreements.push_back(code + ": registry severity " + e->severity + ", observed " + seen);
        }
        const auto n = reached[code], h = withHint[code];
        if (e->hint == "always" && h < n) rep.disagreements.push_back(code + ": registry hint always, observed " + std::to_string(h) + "/" + std::to_string(n));
        if (e->hint == "never" && h > 0) rep.disagreements.push_back(code + ": registry hint never, observed " + std::to_string(h) + "/" + std::to_string(n));
        if (e->hint == "sometimes" && n > 0 && (h == 0 || h == n))
            rep.disagreements.push_back(code + ": registry hint sometimes, observed " + std::to_string(h) + "/" + std::to_string(n));
    }
    rep.unregistered.assign(unregistered.begin(), unregistered.end());
    return rep;
}

Json CensusReport::json() const {
    Json j = Json::object();
    j["schema"] = "midigenesis.mgl.diagnostic_census.v1";
    j["instances"] = static_cast<std::int64_t>(instances);
    j["fuzz_instances"] = static_cast<std::int64_t>(fuzzInstances);
    auto arr = [](const std::vector<CensusRow>& rows) {
        Json a = Json::array();
        for (const auto& r : rows) a.push(rowJson(r));
        return a;
    };
    auto list = [](const std::vector<std::string>& xs) {
        Json a = Json::array();
        for (const auto& x : xs) a.push(Json(x));
        return a;
    };
    j["codes"] = arr(codes);
    j["stages"] = arr(stages);
    j["warnings"] = arr(warnings);
    j["unreached"] = list(unreached);
    j["malformed"] = list(malformed);
    j["disagreements"] = list(disagreements);
    j["unregistered"] = list(unregistered);
    return j;
}

std::string CensusReport::markdown() const {
    std::string o;
    o += "# MGL diagnostic-quality census (MG-735, R6-169)\n\n";
    o += "Generated by `mg_core_tests r6_mgl_diag_quality <repo> --write` from the registry and seed table in `src/mgl/diagnostic_registry.cpp` and\n"
         "`src/mgl/diagnostic_census.cpp`; do not edit by hand. Offline, deterministic; no listening or participant data.\n\n";
    o += "Each seeded instance scores the first diagnostic of its seeded code: Q1 registered code, Q2 locator inside or next to the seeded span\n"
         "(text: same line, column from the token before to the token after; JSON: pointer equal or a prefix), Q3 message contains the\n"
         "offending text, Q4 non-empty hint. Rates are `rate [Wilson 95% low, high] (hits/scored)`; `-` = not scored. Errors only in the\n"
         "primary tables; warnings and notes are listed apart.\n\n";
    o += "Instances: " + std::to_string(instances) + " hand-written seed variants, " + std::to_string(fuzzInstances) + " MG-726 invalid-mode cases.\n\n";
    o += "## All errors\n\n| Q1 code | Q2 locator | Q3 names offending text | Q4 hint |\n|---|---|---|---|\n";
    o += "| " + fmtRate(totalHits[0], totalScored[0]) + " | " + fmtRate(totalHits[1], totalScored[1]) + " | " + fmtRate(totalHits[2], totalScored[2]) + " | " +
         fmtRate(totalHits[3], totalScored[3]) + " |\n\n";
    auto table = [&](const std::string& title, const std::vector<CensusRow>& rows, bool stageCol) {
        o += "## " + title + "\n\n| " + std::string(stageCol ? "code | stage" : "stage") + " | seeded | reached | Q1 | Q2 | Q3 | Q4 |\n|---|" +
             (stageCol ? "---|" : "") + "---|---|---|---|---|---|\n";
        for (const auto& r : rows) {
            o += "| " + (stageCol ? "`" + r.key + "` | " + r.stage : r.key) + " | " + std::to_string(r.seeded) + " | " + std::to_string(r.reached) + " | ";
            for (int k = 0; k < 4; ++k) o += fmtRate(r.hits[k], r.scored[k]) + " | ";
            o.pop_back();
            o += "\n";
        }
        o += "\n";
    };
    table("Errors per stage", stages, false);
    table("Errors per code", codes, true);
    table("Warnings and notes per code", warnings, true);
    o += "## Registered codes without a seed\n\n| code | stage | note |\n|---|---|---|\n";
    for (const auto& e : diagnosticRegistry())
        if (!e.unreachable.empty()) o += "| `" + e.code + "` | " + e.stage + " | " + e.unreachable + " |\n";
    o += "\n";
    auto list = [&](const std::string& title, const std::vector<std::string>& xs) {
        o += "## " + title + "\n\n";
        if (xs.empty()) o += "None.\n\n";
        for (const auto& x : xs) o += "- " + x + "\n";
        if (!xs.empty()) o += "\n";
    };
    list("Seeded codes reached fewer than 25 times", unreached);
    list("Malformed seeds", malformed);
    list("Registry disagreements", disagreements);
    list("Unregistered codes observed", unregistered);
    return o;
}

Json diagnosticRegistryJson() {
    std::map<std::string, const DiagnosticSeed*> firstSeed;
    for (const auto& s : diagnosticSeeds())
        if (!firstSeed.count(s.code)) firstSeed[s.code] = &s;
    Json codes = Json::array();
    for (const auto& e : diagnosticRegistry()) {
        Json j = Json::object();
        j["code"] = e.code;
        j["stage"] = e.stage;
        j["severity"] = e.severity;
        j["hint"] = e.hint;
        j["rule"] = e.rule;
        std::string templ = e.templ;
        auto it = firstSeed.find(e.code);
        if (it != firstSeed.end()) {
            const SeedInstance in = seedInstance(*it->second, 0);
            std::string example = sanitizeText(in.text, 2048);
            j["example"] = example;
            j["example_kind"] = in.kind;
            if (templ.empty()) {
                for (const auto& d : runInstance(in))
                    if (d.code == e.code) {
                        templ = d.message;
                        if (!in.offending.empty()) templ = replaceAll(templ, in.offending, "{x}");
                        break;
                    }
            }
        } else {
            j["unreachable"] = e.unreachable;
        }
        j["template"] = templ.empty() ? std::string("(not observed)") : templ;
        codes.push(j);
    }
    Json root = Json::object();
    root["schema"] = kDiagnosticRegistrySchema;
    root["count"] = static_cast<std::int64_t>(diagnosticRegistry().size());
    root["codes"] = codes;
    return root;
}

std::string diagnosticRegistryJsonText() { return diagnosticRegistryJson().dump(2) + "\n"; }

}  // namespace mg::mgl
