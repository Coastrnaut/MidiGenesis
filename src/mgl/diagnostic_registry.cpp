// MG-735 (R6-169): MGL diagnostic code registry (static table), source scan, structural check and JSON export.
// Core module: no Qt, no I/O.
#include "midigenesis/mgl/diagnostic_registry.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>

#include "midigenesis/mgl/grammar_export.h"

namespace mg::mgl {

namespace {

// Hand-written part of an entry: code, severity (e|w|n), hint flag (a|s|n), template (only for unseeded codes; seeded
// codes take the observed message of their first seed variant), unreachable note.
struct Row {
    const char* code;
    char severity;
    char hint;
    const char* templ;
    const char* unreachable;
};

constexpr const char* kLimit = "resource limit far above the census inputs; the MG-166 robustness tests exercise it";
constexpr const char* kBase = "needs a base composition (locks or another time map); the census compiles without a base";
constexpr const char* kTx = "needs a workspace project to apply the transaction against; the census only loads transaction JSON";
constexpr const char* kMidi = "needs a crafted MIDI file with that content; the census decompiles only malformed bytes";
constexpr const char* kValue = "internal value-parse result; every caller wraps it in a stage code (bad_beat, bad_duration, bad_pitch, schema.*)";
constexpr const char* kImport = "raised while reading ABC text or a JSON note list (MG-1600), which the census does not seed; note_import_check covers it";
constexpr const char* kClone = "raised by the clone-a-theme-for-one-cell call (MG-3577), not by plan input; protect_writes_check covers it";
constexpr const char* kSchemaAuthor = "raised only for a malformed schema; the published MGL JSON Schema has none";
constexpr const char* kFill = "raised by the fill-into-the-next-section call (MG-3758, `mgl fill`), not by plan input; mgl_arrange_group_check covers it";
constexpr const char* kTuning = "mgl.tuning_table.refused covers it (MG-1424); the recorded quality census keeps its sample";
constexpr const char* kBrief = "raised by the brief comparison (MG-1959, `mgl validate --brief`), not by plan input alone; mgl.genre_style_field covers it";
constexpr const char* kBriefValues = "raised by the brief value comparison (MG-1966, `mgl validate --brief`), not by plan input alone; ai.plan_brief_precheck covers it";
constexpr const char* kBriefChords = "raised by the brief chord comparison (MG-2269, `mgl validate --brief`), not by plan input alone; backlog.cap_0627.ac01_brief_progression_per_bar covers it";
constexpr const char* kBriefDuration = "plan length differs from the brief (MG-1978): raised by `mgl validate --brief` with a duration_seconds brief, not by plan input alone; cli.mgl_validate_brief_duration covers it";
constexpr const char* kNames = "the census plans have no invisible title character and no reserved entry name (MG-1970); mgl.name_validation covers it";
constexpr const char* kRegisterFit = "register cannot host engine (MG-1972): the census plans give every engine a register it plays; mgl.register_warning covers it";
constexpr const char* kEngineCells = "raised only when the lint is asked for engine cells (MG-3793: `mgl validate --lint`, MCP `mgl.lint`); the census lints with the default options; mgl_lint_engine_preconditions_check covers it";
constexpr const char* kCadenceCells = "raised only when the lint is asked for engine cells (`mgl validate --lint`, MCP `mgl.lint`); the census lints with the default options; mg4837_true_guides_check covers it";
constexpr const char* kFlatNumeral = "the recorded quality census keeps its sample (MG-5166); mgl.harm.flat_on_lowered covers it";
constexpr const char* kScaffold = "raised by the template skeleton call (MG-3761, `mgl scaffold`), not by plan input; mgl_arrange_group_check covers it";

// clang-format off
const Row kRows[] = {
    {"lint.band.sustained_overlap", 'w', 'a', "", ""},
    {"lint.channels.budget", 'e', 'a', "", ""},
    {"lint.directive.no_effect", 'w', 'a', "", ""},
    {"lint.engine.precondition", 'e', 'a', "before compile: engine {x} failed for track {x} in section {x} ([{x}] {x}); {x}", kEngineCells},
    {"lint.harmony.cadence_not_realised", 'w', 'a', "CADENCE {x} at score bar {n} is declared but not realised: {x}", kCadenceCells},  // MG-4837
    {"lint.names.duplicate", 'e', 'a', "", ""},
    {"lint.range.role_gate", 'e', 'a', "", ""},
    {"lint.register.engine_minimum", 'e', 'a', "", ""},
    {"lint.register.missing", 'w', 'a', "", ""},
    {"lint.theme.bar_sum", 'w', 'a', "", ""},
    {"lint.theme.barline_crossing", 'w', 'a', "", ""},
    {"lint.theme.key_mismatch", 'w', 'a', "", ""},
    {"lint.theme.loop_length", 'w', 'a', "", ""},
    {"lint.theme.section_length", 'w', 'a', "", ""},
    {"lint.theme.strong_beat_chord", 'w', 'a', "", ""},
    {"lint.too_many_findings", 'w', 'a', "{n} more findings were not reported", ""},
    {"mgl.arr.channel_conflict", 'w', 'a', "", ""},
    {"mgl.arr.duplicate_override", 'e', 'a', "", ""},
    {"mgl.arr.energy_to_without_energy", 'e', 'a', "", ""},
    {"mgl.arr.inactive_section", 'e', 'a', "", ""},
    {"mgl.arr.instrument_role", 'w', 'a', "", ""},
    {"mgl.arr.too_many_tracks", 'w', 'a', "", ""},
    {"mgl.arr.unknown_instrument", 'e', 'a', "", ""},
    {"mgl.beat", 'e', 'n', "invalid beat '{x}' (expected a positive N or N/D, beat 1 = downbeat)", kValue},
    {"mgl.clone.not_used", 'e', 'n', "track '{x}' does not play theme '{x}' in section '{x}'; nothing was changed", kClone},
    {"mgl.clone.unknown_section", 'e', 'n', "the plan has no section '{x}'", kClone},
    {"mgl.clone.unknown_theme", 'e', 'n', "the plan has no theme '{x}'", kClone},
    {"mgl.clone.unknown_track", 'e', 'n', "the plan has no track '{x}'", kClone},
    {"mgl.clone.via_phrase", 'e', 'n', "track '{x}' plays theme '{x}' in section '{x}' through phrase '{x}'; give that cell its own phrase first. Nothing was changed", kClone},
    {"mgl.compile.base_controllers_dropped", 'w', 's', "track '{x}' loses {n} controller event(s) of the base song: {x}", kBase},  // MG-3562
    {"mgl.compile.chord_tone_fit", 'n', 'n', "harmony.chord_tone_ratio {x} is above the upper edge {x} of the GENRE {x} band (advisory only: the band is engine-calibrated, not a quality target)",
     "raised only when a GENRE plan's compiled song lies above its calibrated chord-tone band (MG-1960), which the census plans do not; chord_tone_fit_check covers it"},  // MG-1960
    {"mgl.compile.clipped", 'w', 's', "{n} engine notes outside their section were dropped or shortened to the section end",
     "defensive: the engine registry already confines engine output to the requested bars (MG-051), so no shipped engine reaches it"},
    {"mgl.compile.density_strong_beats", 'n', 'a', "", ""},
    {"mgl.compile.development_fold", 'w', 'n', "theme {x} statement {n}: DEVELOPMENT {x} folded {n} pitch(es) by octaves into 0..127",
     "only with CompileOptions::developmentFoldDiagnostics (MG-1071); the census compiles with the default options"},
    {"mgl.compile.drum_map", 'w', 'a', "", ""},
    {"mgl.compile.empty_track", 'n', 'a', "", ""},
    {"mgl.compile.ending", 'n', 'n', "", ""},
    {"mgl.compile.energy_arranged", 'n', 'n', "", ""},
    {"mgl.compile.engine_failed", 'e', 's', "engine {x} failed for track {x} in section {x}: [{code}] {message}",
     "needs an engine that fails at run time; no shipped engine fails on a validated plan"},
    {"mgl.compile.engine_fallback", 'w', 'a', "", ""},
    {"mgl.compile.genre_default", 'n', 'n', "", ""},  // MG-3763
    {"mgl.compile.invalid_score", 'e', 's', "the compiled composition is not valid: {x}",
     "internal consistency guard after compile; a validated plan does not reach it"},
    {"mgl.compile.locked_chord", 'e', 's', "{lock message}", kBase},
    {"mgl.compile.locked_section", 'e', 's', "locked section '{x}' (score bar {x}, {x} bars) ...", kBase},
    {"mgl.compile.locked_track", 'e', 's', "track '{x}' of the base composition is locked or holds locked notes but the plan has no such track", kBase},
    {"mgl.compile.mark_only", 'n', 'n', "", ""},  // MG-4839
    {"mgl.compile.max_leap", 'w', 'a', "", ""},
    {"mgl.compile.no_effect", 'w', 'a', "", ""},  // MG-1401: emitted (directiveNoEffectDiagnostics, VOICING and CADENCE in compile)
    {"mgl.compile.no_sections", 'n', 'a', "", ""},
    {"mgl.compile.pickup_empty", 'w', 'a', "", ""},
    {"mgl.compile.request_lossy", 'n', 's', "{x} cannot be expressed in a compose request", "raised only by the compose-request projection, not by compile"},
    {"mgl.compile.setting_silences", 'n', 'a', "", ""},  // MG-4183
    {"mgl.compile.sound_rules", 'n', 'a', "", ""},  // MG-3487
    {"mgl.compile.theme_loop", 'w', 'a', "", ""},
    {"mgl.compile.timeline_mismatch", 'e', 's', "the plan's PPQ, tempo or meter map differs from the base composition's time map", kBase},
    {"mgl.compile.too_large", 'e', 's', "the plan would produce more than {n} notes", kLimit},
    {"mgl.compile.tuning_between", 'w', 's', "{n} note(s) lie between two degrees of TUNING {x} and are placed in proportion between them", kTuning},
    {"mgl.compile.tuning_channels", 'e', 's', "TUNING {x} needs {n} melodic channels, but a MIDI file has {n}", kTuning},
    {"mgl.compile.tuning_export_only", 'n', 'n', "TUNING {x} is played by the exported MIDI, on a synthesizer that follows pitch bend; the built-in sound plays the usual semitones", kTuning},
    {"mgl.compile.tuning_kept", 'n', 's', "the plan has no TUNING, so the song keeps its tuning {x}", kBase},  // MG-4818
    {"mgl.compile.unrealized", 'n', 'n', "", ""},
    {"mgl.compile.upbeat_silent", 'w', 'a', "", ""},
    {"mgl.compile.voicing_heard", 'n', 'n', "", ""},
    {"mgl.cue.unreachable", 'e', 'a', "", ""},  // MG-2339
    {"mgl.decompile.chord", 'w', 's', "{n} chord(s) could not be placed as per-bar harmony; the harmony was dropped", kMidi},
    {"mgl.decompile.chord_split", 'n', 's', "{n} chord(s) spanning bar lines were split per bar", kMidi},
    {"mgl.decompile.duplicate_control", 'w', 's', "{n} duplicate controller or pitch-bend event(s) at the same tick were dropped", kMidi},
    {"mgl.decompile.engine", 'n', 's', "{n} recorded engine(s) are not re-run; their notes are kept exactly", kMidi},
    {"mgl.decompile.import", 'w', 's', "MIDI import: [{code}] {message}", kMidi},
    {"mgl.decompile.key_change", 'n', 's', "{n} key change(s) are not carried by the plan", kMidi},
    {"mgl.decompile.lock", 'n', 's', "{n} lock(s) are not carried by the plan", kMidi},
    {"mgl.decompile.metadata", 'n', 's', "{n} metadata entr(ies) are not carried by the plan", kMidi},
    {"mgl.decompile.midi", 'e', 'a', "", ""},
    {"mgl.decompile.motif", 'n', 's', "{n} motif definition(s) or motif tag(s) are not carried by the plan", kMidi},
    {"mgl.decompile.mute_solo", 'n', 's', "{n} mute/solo flag(s) are not carried by the plan", kMidi},
    {"mgl.decompile.overlap", 'n', 's', "{n} same-pitch overlapping note(s) were moved to overflow lane track(s)", kMidi},
    {"mgl.decompile.overlap_merged", 'w', 's', "{n} note(s) starting with another note of the same pitch were left out", kMidi},
    {"mgl.decompile.overlap_trimmed", 'w', 's', "{n} same-pitch overlapping note(s) were shortened to end where the next note of that pitch starts", kMidi},
    {"mgl.decompile.plan_not_used", 'n', 's', "the project's own plan no longer gives this song; the plan below holds the exact notes instead",
     "mgl.decompile.plan_level_roundtrip covers it: it needs a project with an edited song, not a plan text"},
    {"mgl.decompile.pressure", 'w', 's', "{n} channel or polyphonic pressure event(s) are not carried by the plan and were dropped", kMidi},
    {"mgl.decompile.program_change", 'w', 's', "{n} program change(s) other than the track program at tick 0 were dropped", kMidi},
    {"mgl.decompile.rename", 'n', 's', "{n} name(s) were changed into valid, unique MGL identifiers", kMidi},
    {"mgl.decompile.section_fill", 'n', 's', "{n} filler section(s) were added for gaps, the tail or the whole piece", kMidi},
    {"mgl.decompile.sections", 'w', 's', "{n} overlapping or empty section(s); the plan uses one section ALL", kMidi},
    {"mgl.decompile.unrepresentable", 'w', 's', "{n} value(s) MGL cannot represent exactly were dropped", kMidi},
    {"mgl.duration", 'e', 'n', "invalid duration '{x}': {why}", kValue},
    {"mgl.fill.bars", 'e', 'n', "a fill is 1..4 bars, not {n}", kFill},
    {"mgl.fill.locked", 'e', 'n', "track '{x}' has a locked note in bar {n}; the fill was not applied", kFill},
    {"mgl.fill.no_bar_before", 'e', 'n', "section '{x}' is the first; there is no bar before it", kFill},
    {"mgl.fill.section_override", 'e', 'n', "track '{x}' uses engine '{x}' in section '{x}'", kFill},
    {"mgl.fill.unknown_section", 'e', 'n', "the plan has no section '{x}'", kFill},
    {"mgl.fill.unknown_track", 'e', 'n', "the plan has no track '{x}'", kFill},
    {"mgl.fmt.comments_dropped", 'n', 'a', "", ""},
    {"mgl.fmt.unrepresentable", 'e', 's', "the canonical text cannot express this value: {x}",
     "no plan that loads has a value the canonical text cannot express; kept as a defensive formatter guard"},
    {"mgl.harm.bar_range", 'e', 'a', "", ""},
    {"mgl.harm.cadence_mismatch", 'e', 'a', "", ""},
    {"mgl.harm.duplicate_modulation", 'e', 'a', "", ""},
    {"mgl.harm.flat_on_lowered", 'w', 'a', "{x} in {x} is {x}: the key's own {x} chord {x} is already {x}, and the b lowers it once more", kFlatNumeral},
    {"mgl.harm.inexact_split", 'e', 'a', "", ""},
    {"mgl.harm.lock_range", 'e', 'a', "", ""},
    {"mgl.harm.locked", 'e', 'n', "locked chord {x} at tick {n} would change; the harmony was not applied",
     "raised by the harmony apply API on a composition with locked chords, not by plan input"},
    {"mgl.harm.roman_without_key", 'e', 'a', "", ""},
    {"mgl.harm.too_long", 'e', 'a', "", ""},
    {"mgl.harm.transpose_range", 'e', 'n', "transposition {n} is outside -24..24 semitones", "raised by the harmony transpose API, not by plan input"},
    {"mgl.harm.unknown_roman", 'e', 'a', "", ""},
    {"mgl.import.abc", 'e', 'a', "line {n}, column {n}: {why}", kImport},
    {"mgl.import.left_out", 'n', 'n', "{n} {what} left out, first in line {n}", kImport},
    {"mgl.import.notes", 'e', 'a', "{path}: {why}", kImport},
    {"mgl.jsonschema.additional", 'e', 'n', "", ""},
    {"mgl.jsonschema.const", 'e', 'n', "", ""},
    {"mgl.jsonschema.enum", 'e', 'n', "", ""},
    {"mgl.jsonschema.length", 'e', 'n', "", ""},
    {"mgl.jsonschema.min_items", 'e', 'n', "", ""},
    {"mgl.jsonschema.one_of", 'e', 'n', "", ""},
    {"mgl.jsonschema.pattern", 'e', 'n', "", ""},
    {"mgl.jsonschema.pattern_bound", 'e', 'n', "value is longer than {n} bytes for a pattern check",
     "MG-1032 bound: raised only for a string over 4,096 bytes checked against a schema pattern; not seeded, so the quality census sample is unchanged"},
    {"mgl.jsonschema.range", 'e', 'n', "", ""},
    {"mgl.jsonschema.ref", 'e', 'n', "unresolvable reference '{x}'", kSchemaAuthor},
    {"mgl.jsonschema.required", 'e', 'n', "", ""},
    {"mgl.jsonschema.too_deep", 'e', 'n', "schema recursion deeper than {n}", kSchemaAuthor},
    {"mgl.jsonschema.type", 'e', 'n', "", ""},
    {"mgl.jsonschema.unsupported", 'e', 'n', "schema node is not an object", kSchemaAuthor},
    {"mgl.lex.control_char", 'e', 'a', "", ""},
    {"mgl.lex.invalid_escape", 'e', 'a', "", ""},
    {"mgl.lex.invalid_utf8", 'e', 'a', "", ""},
    {"mgl.lex.malformed_number", 'e', 'a', "", ""},
    {"mgl.lex.non_ascii", 'e', 'a', "", ""},
    {"mgl.lex.number_too_long", 'e', 'n', "", ""},
    {"mgl.lex.string_too_long", 'e', 'n', "", ""},
    {"mgl.lex.too_large", 'e', 's', "source is {n} bytes; limit is {n}", kLimit},
    {"mgl.lex.too_many_tokens", 'e', 's', "more than {n} tokens", kLimit},
    {"mgl.lex.unexpected_char", 'e', 'a', "", ""},
    {"mgl.lex.unterminated_comment", 'e', 'a', "", ""},
    {"mgl.lex.unterminated_string", 'e', 'a', "", ""},
    {"mgl.lex.word_too_long", 'e', 'n', "", ""},
    {"mgl.migrate.bad_version", 'e', 'a', "", ""},
    {"mgl.migrate.dropped_field", 'n', 's', "legacy field '{x}' has no MGL 1 equivalent and was dropped", "legacy (version 0) plan migration; no legacy plan seed in this census"},
    {"mgl.migrate.invalid_legacy", 'e', 's', "{why}", "legacy (version 0) plan migration; no legacy plan seed in this census"},
    {"mgl.migrate.newer_version", 'e', 'a', "", ""},
    {"mgl.migrate.no_path", 'e', 's', "no migration from version {n} to {n}", "needs a migration registry with a gap; the built-in registry has none"},
    {"mgl.migrate.step_failed", 'e', 's', "{message}", "needs a failing migration step; the built-in steps do not fail on objects"},
    {"mgl.migrate.unknown_format", 'e', 'a', "", ""},
    {"mgl.migrate.unsupported_version", 'e', 'a', "", ""},
    {"mgl.motif.argument", 'e', 'a', "", ""},
    {"mgl.motif.contradiction", 'e', 'a', "", ""},
    {"mgl.motif.cycle", 'e', 'a', "", ""},
    {"mgl.motif.duplicate_name", 'e', 'a', "", ""},
    {"mgl.motif.factor", 'e', 'a', "", ""},
    {"mgl.motif.fragment_range", 'e', 'a', "", ""},
    {"mgl.motif.out_of_key", 'w', 'a', "", ""},
    {"mgl.motif.range", 'e', 'a', "", ""},
    {"mgl.motif.too_deep", 'e', 'a', "", ""},
    {"mgl.motif.too_long", 'e', 's', "the plan's themes and phrases resolve to more than {n} items in total", kLimit},
    {"mgl.motif.upbeat", 'e', 'a', "", ""},
    {"mgl.name.invisible_code_point", 'w', 'a', "title has {x} {x} at column {x}", kNames},
    {"mgl.name.reserved", 'w', 'a', "{x} name {x} is a reserved MGL word", kNames},
    {"mgl.parse.bad_beat", 'e', 'a', "", ""},
    {"mgl.parse.bad_chord", 'e', 'a', "", ""},
    {"mgl.parse.bad_duration", 'e', 'a', "", ""},
    {"mgl.parse.bad_enum", 'e', 'a', "", ""},
    {"mgl.parse.bad_identifier", 'e', 'a', "", ""},
    {"mgl.parse.bad_interval", 'e', 'a', "", ""},
    {"mgl.parse.bad_key", 'e', 'a', "", ""},
    {"mgl.parse.bad_meter", 'e', 'a', "", ""},
    {"mgl.parse.bad_pitch", 'e', 'a', "", ""},
    {"mgl.parse.bad_repeat", 'e', 'a', "", ""},
    {"mgl.parse.duplicate_item", 'e', 'a', "", ""},
    {"mgl.parse.duplicate_statement", 'e', 'a', "", ""},
    {"mgl.parse.expected", 'e', 'a', "", ""},
    {"mgl.parse.missing_header", 'e', 'a', "", ""},
    {"mgl.parse.too_deep", 'e', 'a', "", ""},
    {"mgl.parse.unclosed_block", 'e', 'a', "", ""},
    {"mgl.parse.unexpected_token", 'e', 'a', "", ""},
    {"mgl.parse.unsupported_version", 'e', 'a', "", ""},
    {"mgl.patch.argument", 'e', 'a', "", ""},
    {"mgl.patch.beyond_song", 'e', 'a', "", ""},  // MG-1716
    {"mgl.patch.boundary_note", 'w', 'a', "", ""},
    {"mgl.patch.locked_chord", 'e', 's', "a locked chord overlaps the region; notes cannot be removed", kBase},
    {"mgl.patch.locked_note", 'e', 's', "locked note {n} at tick {n} would be removed", kBase},
    {"mgl.patch.locked_section", 'e', 's', "section '{x}' overlapping the patch region is locked", kBase},
    {"mgl.patch.locked_track", 'e', 's', "track '{x}' is locked", kBase},
    {"mgl.patch.outside_region", 'e', 'a', "", ""},
    {"mgl.patch.overlap", 'e', 'a', "", ""},
    {"mgl.patch.region", 'e', 'a', "", ""},
    {"mgl.patch.timeline_mismatch", 'e', 's', "the plan timeline and the composition time map disagree on bars {n}..{n}", kBase},
    {"mgl.patch.unknown_track", 'e', 'a', "", ""},
    {"mgl.pitch", 'e', 'n', "invalid pitch name '{x}'", kValue},
    {"mgl.preview.too_large", 'e', 's', "the plan may produce up to {n} notes, more than the limit of {n}", kLimit},
    {"mgl.scaffold.bad_key", 'e', 'n', "the skeleton with KEY {x} does not parse: {x}", kScaffold},
    {"mgl.scaffold.format", 'e', 'n', "the skeleton cannot be formatted", kScaffold},
    {"mgl.scaffold.unknown_template", 'e', 'n', "unknown template '{x}'; templates: {x}", kScaffold},
    {"mgl.schema.beat", 'e', 'a', "", ""},
    {"mgl.schema.chord", 'e', 'a', "", ""},
    {"mgl.schema.duration", 'e', 'n', "", ""},
    {"mgl.schema.empty", 'e', 'n', "", ""},
    {"mgl.schema.encoding", 'e', 's', "title is not valid UTF-8",
     "shadowed for text input: the JSON parser refuses invalid UTF-8 and unpaired surrogates first (mgl.schema.json_parse)"},
    {"mgl.schema.enum", 'e', 'a', "", ""},
    {"mgl.schema.identifier", 'e', 'a', "", ""},
    {"mgl.schema.json_parse", 'e', 'a', "", ""},  // MG-4674: readPlanJson always gives the hint
    {"mgl.schema.missing_field", 'e', 'n', "", ""},
    {"mgl.schema.missing_version", 'e', 'a', "", ""},
    {"mgl.schema.not_object", 'e', 'a', "", ""},
    {"mgl.schema.null_value", 'e', 'n', "", ""},
    {"mgl.schema.pitch", 'e', 'a', "", ""},
    {"mgl.schema.string_length", 'e', 'n', "", ""},
    {"mgl.schema.too_deep", 'e', 's', "harmony groups nested deeper than {n}", "the JSON reader's depth cap is reached first for deeper groups; the text form reports mgl.parse.too_deep"},
    {"mgl.schema.too_large", 'e', 's', "document is {n} bytes; limit is {n}", kLimit},
    {"mgl.schema.too_many_elements", 'e', 's', "too many JSON elements", kLimit},
    {"mgl.schema.type", 'e', 'n', "", ""},
    {"mgl.schema.unknown_field", 'e', 'a', "", ""},
    {"mgl.schema.unsupported_version", 'e', 'a', "", ""},
    {"mgl.sem.bad_style", 'e', 'a', "invalid style '{v}'", "mgl.genre_style_field covers it (MG-1959, a word over 32 characters); the parser refuses other bad words first"},
    {"mgl.sem.bad_tuning_name", 'e', 's', "invalid tuning name '{x}'", kTuning},
    {"mgl.sem.brief_duration_mismatch", 'w', 'a', "plan lasts {x}; the brief asks for {x} (allowed {x} to {x})", kBriefDuration},
    {"mgl.sem.brief_genre_mismatch", 'e', 'a', "GENRE {x} contradicts the brief genre '{x}'", kBrief},
    {"mgl.sem.brief_key_mismatch", 'e', 'a', "KEY {x} contradicts the brief key {x}", kBriefValues},
    {"mgl.sem.brief_metre_mismatch", 'e', 'a', "METER {x} contradicts the brief metre {x}", kBriefValues},
    {"mgl.sem.brief_no_genre", 'n', 'n', "the brief states no genre, so GENRE and STYLE were not compared", kBrief},
    {"mgl.sem.brief_no_key", 'n', 'n', "the brief states no key, so KEY {x} is the plan's choice", kBriefValues},
    {"mgl.sem.brief_no_metre", 'n', 'n', "the brief states no metre, so METER {x} is the plan's choice", kBriefValues},
    {"mgl.sem.brief_no_progression", 'n', 'n', "{x} not stated in the brief, so no chord was compared", kBriefChords},
    {"mgl.sem.brief_no_tempo", 'n', 'n', "the brief states no tempo, so TEMPO {x} is the plan's choice", kBriefValues},
    {"mgl.sem.brief_progression_bar", 'n', 'n', "bar {n}: the brief asks for {x} ({x}), the plan has {x}", kBriefChords},
    {"mgl.sem.brief_style_mismatch", 'e', 'a', "STYLE {x} contradicts the brief genre '{x}'", kBrief},
    {"mgl.sem.brief_tempo_mismatch", 'e', 'a', "TEMPO {x} contradicts the brief tempo {x} BPM (allowed 0.5 BPM)", kBriefValues},
    {"mgl.sem.brief_unstated", 'n', 'a', "the plan states neither GENRE nor STYLE, so nothing was compared with the brief genre '{x}'", kBrief},
    {"mgl.sem.contradiction", 'e', 'a', "", ""},
    {"mgl.sem.cycle", 'e', 'a', "", ""},
    {"mgl.sem.density_mode_unused", 'w', 'a', "", ""},
    {"mgl.sem.duplicate_name", 'e', 'a', "", ""},
    {"mgl.sem.ending_not_last", 'e', 'a', "", ""},
    {"mgl.sem.engine_disabled", 'e', 's', "engine '{x}' is disabled in the registry",
     "needs a generator registry with a disabled engine; plan input alone cannot disable one"},
    {"mgl.sem.param_integer", 'e', 'a', "", ""},
    {"mgl.sem.param_range", 'e', 'a', "", ""},
    {"mgl.sem.param_truncated", 'w', 'a', "", ""},
    {"mgl.sem.params_without_engine", 'e', 'a', "", ""},
    {"mgl.sem.range", 'e', 'a', "", ""},
    {"mgl.sem.register_engine_fit", 'w', 'a', "engine {x} cannot play track {x} in REGISTER {x} ({x} semitones); {x}", kRegisterFit},
    {"mgl.sem.role_mismatch", 'w', 'a', "", ""},
    {"mgl.sem.tuning_length", 'e', 's', "TUNING {x} has {n} values, but the scale {x} has {n} degrees", kTuning},
    {"mgl.sem.tuning_value", 'e', 's', "TUNING {x} value {n}, {n} cents, {why}", kTuning},
    {"mgl.sem.unknown_chord", 'e', 'a', "", ""},
    {"mgl.sem.unknown_engine", 'e', 'a', "", ""},
    {"mgl.sem.unknown_genre", 'e', 'a', "unknown genre '{v}'", "mgl.genre.kept_and_checked covers it; the recorded quality census keeps its sample"},
    {"mgl.sem.unknown_param", 'e', 'a', "", ""},
    {"mgl.sem.unknown_pitch_class", 'e', 's', "unknown key tonic {x}",
     "shadowed: the text parser (mgl.parse.bad_key) and the JSON loader (mgl.schema.pitch) refuse an unknown tonic first"},
    {"mgl.sem.unknown_reference", 'e', 'a', "", ""},
    {"mgl.sem.unknown_role", 'e', 'a', "", ""},
    {"mgl.sem.unknown_scale", 'e', 'a', "", ""},
    {"mgl.time.bar_range", 'e', 'a', "", ""},
    {"mgl.time.beat_out_of_bar", 'e', 'a', "", ""},
    {"mgl.time.before_start", 'e', 'a', "", ""},
    {"mgl.time.beyond_end", 'e', 'a', "", ""},
    {"mgl.time.inexact", 'e', 'a', "", ""},
    {"mgl.time.meter_bar", 'e', 's', "a meter cannot start at bar {n}",
     "shadowed: semantic checks report bar 0 as mgl.sem.range and a second meter at one bar as mgl.sem.contradiction first; only a direct timeline build reaches it"},
    {"mgl.time.meter_range", 'e', 's', "meter numerator {n} is outside 1..64",
     "shadowed: semantic checks report an out-of-range meter as mgl.sem.range first; only a direct timeline build reaches it"},
    {"mgl.time.negative_tick", 'e', 'n', "tick {n} is negative", "raised by the tick-to-position API; plan input carries no ticks"},
    {"mgl.time.pickup_too_long", 'e', 'a', "", ""},
    {"mgl.time.pickup_unrepresentable", 'e', 'a', "", ""},
    {"mgl.time.ppq", 'e', 's', "PPQ {n} is outside 24..9600",
     "shadowed: semantic checks report an out-of-range PPQ as mgl.sem.range first; only a direct timeline build reaches it"},
    {"mgl.time.ppq_indivisible", 'e', 'a', "", ""},
    {"mgl.time.tempo_range", 'e', 's', "tempo {n} BPM cannot be represented in MIDI",
     "the semantic check reports an out-of-range tempo as mgl.sem.range first (MG-726); only a direct timeline build reaches it"},
    {"mgl.too_many_diagnostics", 'e', 'a', "", ""},
    {"mgl.tx.argument", 'e', 's', "{x}", kTx},
    {"mgl.tx.bar_range", 'e', 's', "harmony bar {n} lies inside a repeat group", kTx},
    {"mgl.tx.compile_failed", 'e', 's', "the edited plan does not compile: {x}", kTx},
    {"mgl.tx.inactive_section", 'e', 's', "bar {n} lies outside the plan's sections", kTx},
    {"mgl.tx.invalid_plan", 'e', 's', "the edited plan is not valid: [{code}] {message}", kTx},
    {"mgl.tx.locked_chord", 'e', 's', "harmony '{x}' bar {n} is locked in the plan", kTx},
    {"mgl.tx.locked_section", 'e', 's', "section '{x}' overlapping the region is locked", kTx},
    {"mgl.tx.locked_track", 'e', 's', "track '{x}' is locked", kTx},
    {"mgl.tx.no_engine", 'e', 's', "track '{x}' has no engine in section '{x}'", kTx},
    {"mgl.tx.range", 'e', 's', "program {n} is outside 0..127", kTx},
    {"mgl.tx.schema.empty", 'e', 'n', "", ""},
    {"mgl.tx.schema.json_parse", 'e', 'n', "", ""},
    {"mgl.tx.schema.missing_field", 'e', 'n', "", ""},
    {"mgl.tx.schema.not_object", 'e', 'n', "", ""},
    {"mgl.tx.schema.too_many_ops", 'e', 'n', "", ""},
    {"mgl.tx.schema.type", 'e', 'n', "", ""},
    {"mgl.tx.schema.unknown_field", 'e', 'n', "", ""},
    {"mgl.tx.schema.version", 'e', 'n', "", ""},
    {"mgl.tx.stale_revision", 'e', 's', "the patch was prepared against {x} but the project is at {x}", kTx},
    {"mgl.tx.timeline_mismatch", 'e', 's', "the plan's PPQ, tempos or meters differ from the composition time map", kTx},
    {"mgl.tx.unknown_harmony", 'e', 's', "the plan has no harmony '{x}'", kTx},
    {"mgl.tx.unknown_section", 'e', 's', "the plan has no section '{x}'", kTx},
    {"mgl.tx.unknown_theme", 'e', 's', "the plan has no theme '{x}'", kTx},
    {"mgl.tx.unknown_track", 'e', 's', "the composition has no track '{x}'", kTx},
    {"mgl.tx.voicing_region", 'n', 'a', "VOICING now shapes the chords of the bars made again in track '{x}'; the rest of the song keeps its old chords", kTx},
};
// clang-format on

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }

std::string stageOf(const std::string& code) {
    static const std::vector<std::pair<std::string, std::string>> prefixes = {
        {"lint.too_many_findings", "limit"}, {"mgl.too_many_diagnostics", "limit"}, {"mgl.preview.", "limit"},
        {"lint.", "lint"}, {"mgl.lex.", "lex"}, {"mgl.parse.", "parse"}, {"mgl.schema.", "schema"},
        {"mgl.jsonschema.", "jsonschema"}, {"mgl.sem.", "semantic"}, {"mgl.time.", "time"}, {"mgl.motif.", "motif"},
        {"mgl.harm.", "harmony"}, {"mgl.clone.", "clone"}, {"mgl.arr.", "arrangement"}, {"mgl.compile.", "compile"}, {"mgl.patch.", "patch"},
        {"mgl.fmt.", "format"}, {"mgl.migrate.", "migrate"}, {"mgl.decompile.", "decompile"}, {"mgl.import.", "import"}, {"mgl.tx.", "transaction"},
    };
    for (const auto& [p, s] : prefixes)
        if (startsWith(code, p)) return s;
    return "value";
}

std::string ruleOf(const std::string& code, const std::string& stage) {
    // Many productions share this code; its recorded example is a HARMONY item (GENRE, MG-1396, only comes first in the table).
    if (code == "mgl.parse.bad_enum") return "harmony_item";
    // MG-2339: CUE (before SECTION in the table) lists this code too; its recorded example (TEMPO 10) keeps the rule it had.
    if (code == "mgl.sem.range") return "section";
    for (const auto& p : grammarProductions()) {
        if (std::find(p.codes.begin(), p.codes.end(), code) != p.codes.end()) return p.name;
        if (std::find(p.follow.begin(), p.follow.end(), code) != p.follow.end()) return p.name;
    }
    if (stage == "lint") return code;
    return stage + " checks";
}

std::string severityWord(char c) { return c == 'w' ? "warning" : c == 'n' ? "note" : "error"; }
std::string hintWord(char c) { return c == 'a' ? "always" : c == 'n' ? "never" : "sometimes"; }

}  // namespace

const std::vector<std::string>& diagnosticStages() {
    static const std::vector<std::string> s = {"lex", "parse", "schema", "jsonschema", "semantic", "time", "motif", "harmony", "arrangement",
                                               "lint", "compile", "patch", "format", "migrate", "decompile", "import", "transaction", "clone", "value", "limit"};
    return s;
}

const std::vector<DiagnosticCodeInfo>& diagnosticRegistry() {
    static const std::vector<DiagnosticCodeInfo> reg = [] {
        std::vector<DiagnosticCodeInfo> out;
        for (const auto& r : kRows) {
            DiagnosticCodeInfo e;
            e.code = r.code;
            e.stage = stageOf(e.code);
            e.severity = severityWord(r.severity);
            e.hint = hintWord(r.hint);
            e.rule = ruleOf(e.code, e.stage);
            e.templ = r.templ;
            e.unreachable = r.unreachable;
            out.push_back(std::move(e));
        }
        std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.code < b.code; });
        return out;
    }();
    return reg;
}

const DiagnosticCodeInfo* findDiagnosticCode(std::string_view code) {
    const auto& reg = diagnosticRegistry();
    auto it = std::lower_bound(reg.begin(), reg.end(), code, [](const DiagnosticCodeInfo& e, std::string_view c) { return e.code < c; });
    return it != reg.end() && it->code == code ? &*it : nullptr;
}

const std::vector<NonDiagnosticKey>& nonDiagnosticKeys() {
    static const std::vector<NonDiagnosticKey> k = {
        {"mgl.compiler", "composition metadata key written by compile (compiler id)"},
        {"mgl.genre", "composition metadata key written by compile (stated genre, MG-1396)"},
        {"mgl.style", "composition metadata key written by compile (stated style, MG-1959)"},
        {"mgl.tuning", "composition metadata key written by compile (name and pitch-class shifts of TUNING, MG-1424; only then)"},
        {"mgl.seed", "composition metadata key written by compile (seed)"},
        {"mgl.follow_chords", "composition metadata key written by compile (chord-following switch, MG-1539; only when on)"},
        {"mgl.theme_stream", "composition metadata key written by compile (song-level theme stream, MG-1474; only when on)"},
        {"mgl.sound_rules", "composition metadata key written by compile (\"2\" when a rule of sound rules 2 was at work, MG-3487, \"3\" when one of sound rules 3 was, MG-3833; only then)"},
        {"mgl.drum_feel", "composition metadata key written by compile (drum feel in percent, MG-2072; only when not 0)"},
        {"mgl.voicing", "composition metadata key written by compile (\"heard\" when a chord follows VOICING, MG-1518; only then)"},
        {"mgl.low_tuned", "composition metadata key written by compile (id of the low tuning that a track names, MG-3538; only then)"},
        {"mgl.engine_mode", "composition metadata key written by compile (engine mode, MG-760; only when not default)"},
        {"mgl.source_sha256", "composition metadata key written by compile (canonical source hash)"},
        {"mgl.ablate.bars", "studio mgl ablate plan-rewrite error (MG-918), not a compiler diagnostic"},
        {"mgl.ablate.energy", "studio mgl ablate plan-rewrite error (MG-918), not a compiler diagnostic"},
        {"mgl.ablate.zero_bars", "studio mgl ablate plan-rewrite error (MG-918), not a compiler diagnostic"},
    };
    return k;
}

std::vector<std::string> scanDiagnosticCodes(std::string_view s) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i + 1 < s.size(); ++i) {
        if (s[i] != '"') continue;
        const std::size_t b = i + 1;
        if (!(startsWith(s.substr(b), "mgl.") || startsWith(s.substr(b), "lint."))) continue;
        std::size_t e = b;
        while (e < s.size() && (std::islower(static_cast<unsigned char>(s[e])) || std::isdigit(static_cast<unsigned char>(s[e])) || s[e] == '_' || s[e] == '.')) ++e;
        if (e < s.size() && s[e] == '"') {
            const std::string lit(s.substr(b, e - b));
            if (lit.back() != '.') out.push_back(lit);
            i = e;
        }
    }
    return out;
}

std::vector<std::string> checkRegistry(const std::vector<DiagnosticCodeInfo>& registry, const std::vector<DiagnosticSeed>& seeds) {
    std::vector<std::string> defects;
    std::set<std::string> codes, seeded;
    for (const auto& s : seeds) seeded.insert(s.code);
    const auto& stages = diagnosticStages();
    for (const auto& e : registry) {
        if (!codes.insert(e.code).second) defects.push_back("duplicate code " + e.code);
        if (std::find(stages.begin(), stages.end(), e.stage) == stages.end()) defects.push_back(e.code + ": unknown stage '" + e.stage + "'");
        if (e.severity != "error" && e.severity != "warning" && e.severity != "note") defects.push_back(e.code + ": bad severity '" + e.severity + "'");
        if (e.hint != "always" && e.hint != "sometimes" && e.hint != "never") defects.push_back(e.code + ": bad hint flag '" + e.hint + "'");
        if (e.code.empty() || e.rule.empty()) defects.push_back(e.code + ": empty code or rule");
        const bool hasSeed = seeded.count(e.code) > 0;
        if (!hasSeed && e.unreachable.empty()) defects.push_back(e.code + ": neither a seed nor an unreachable note");
        if (hasSeed && !e.unreachable.empty()) defects.push_back(e.code + ": both a seed and an unreachable note");
        if (!hasSeed && e.templ.empty()) defects.push_back(e.code + ": unseeded code without a message template");
    }
    for (const auto& c : seeded)
        if (!codes.count(c)) defects.push_back("seed for unregistered code " + c);
    return defects;
}

Wilson wilsonInterval(std::size_t hits, std::size_t n, double z) {
    Wilson w;
    if (n == 0) return w;
    const double p = static_cast<double>(hits) / static_cast<double>(n);
    const double nn = static_cast<double>(n);
    const double den = 1 + z * z / nn;
    const double centre = (p + z * z / (2 * nn)) / den;
    const double half = z * std::sqrt(p * (1 - p) / nn + z * z / (4 * nn * nn)) / den;
    w.rate = p;
    // Clamp to [0, 1] and keep the observed rate inside the interval (rounding at p = 0 or p = 1).
    w.low = std::min(p, std::max(0.0, centre - half));
    w.high = std::max(p, std::min(1.0, centre + half));
    return w;
}

}  // namespace mg::mgl
