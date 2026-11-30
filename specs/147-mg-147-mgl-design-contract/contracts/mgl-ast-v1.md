# MGL AST contract, version 1

Status: authoritative for MG-147..MG-166. The JSON AST is the canonical interchange; the readable
text syntax is a projection that compiles to exactly the same AST (source locations are not part of
the canonical JSON). MGL is a plan/intent language, not a score format and not a learned tokenizer.

## 1. Relationship to the canonical score

- `mg::Composition` (include/midigenesis/core/score.h) is the only score of record (notes,
  controllers, tracks, tempo/meter map). MGL never stores rendered note or controller events.
- Compilation (MG-157) turns a validated MGL document into an existing `ComposeRequest` /
  `mg::Composition`; exact-note directives (MG-155) are patch operations applied to that composition.
- Time values are exact rationals (`mg::Rational`) converted to `mg::Tick` with an explicit PPQ and
  meter/tempo map (`mg::TimeMap`, MG-151).

## 2. Lexical value notations (shared by JSON strings and text tokens)

| Notation | Grammar | Canonical form | Example |
|---|---|---|---|
| identifier | `[A-Za-z_][A-Za-z0-9_]*`, 1..64 chars, case-sensitive | as written | `MAIN`, `bass_octave` |
| enum | lowercase identifier | lowercase | `sequential`, `harmony` |
| pitch | `[A-G](#|##|b|bb)?(-1|[0-9])` | as written (spelling preserved) | `D5`, `F#4`, `Bb-1` |
| rest (motif only) | `r` (text: `R`) | `"r"` | |
| chord symbol | `[A-G](#|b)?` + suffix chars `[A-Za-z0-9#+()]*` (max 24) + optional `/[A-G](#|b)?` | as written | `Dm`, `Bb`, `C/E`, `G7b9` |
| duration | `N/D` + `.`{0,2} + optional tuplet `t` [`A`[`:N`]] ; N,D in 1..65536, reduced D a power of two, tuplet A ≥ 2 and N ≥ 1 (both ≤ 65536) | reduced fraction, tuplet always `tA:N` | `1/4`, `3/8`, `1/4.`, `1/8t3:2` |
| rational beat | `N` or `N/D` (positive) | reduced; integer printed without `/1` | `1`, `5/2` |

Duration value (fraction of a whole note) = `N/D * (2 - 2^-dots) * (normal/actual)`.
Tuplet shorthands in text: `t` = `t3:2`; `tA` = `tA:P` where P is the largest power of two < A.

## 3. JSON document (closed schema)

All objects are closed: unknown fields are errors. Optional fields are omitted when unset; `null`
is never allowed. Arrays marked "≥1" must be non-empty.

| Path | Type | Req | Text form |
|---|---|---|---|
| `mgl_version` | int = 1 | yes | `MGL 1` (first statement) |
| `title` | string, UTF-8, 1..256 bytes | no | `COMPOSITION "Original Study"` |
| `ppq` | int | no | `PPQ 480` |
| `pickup` | duration | no | `PICKUP 1/4` |
| `key` | object `{tonic: pitch-class string [A-G](#|b)?, mode: enum}` | no | `KEY D_MINOR`, `KEY F#_HARMONIC_MINOR` |
| `tempos[]` | object `{bpm: number, at?: position}` | no | `TEMPO 128 [BPM] [AT BAR 17 [BEAT 5/2]]` |
| `meters[]` | object `{numerator: int, denominator: int, bar?: int}` | no | `METER 3/4 [AT BAR 9]` |
| `sections[]` | object `{name: id, bars: int, type?: enum, energy?: number, tension?: number, harmony?: id}` | no | `SECTION INTRO 16 BARS [{ TYPE intro; ENERGY 0.3; TENSION 0.2; HARMONY main }]` |
| `harmonies[]` | object `{name: id, bars: [bar ≥1]}` | no | `HARMONY [name] { Dm | Bb Gm | [ F | C ] x2 }` (default name `main`) |
| bar | array of chord symbol (≥1) **or** group object `{repeat: int, bars: [bar ≥1]}` | | `|` separates bars; spaces separate chords within a bar; `[ ... ] xN` repeats |
| `themes[]` | object `{name: id, from?: id, motif?: [pitch or "r"], rhythm?: [duration], development?: enum}` | no | `THEME MAIN [FROM BASE] { MOTIF D5 F5 R; RHYTHM 1/4 1/8 1/8; DEVELOPMENT SEQUENTIAL }` |
| `tracks[]` | object (below) | no | `TRACK LEAD { ... }` |
| position | object `{bar: int, beat?: rational beat}` (beat omitted = 1) | | `AT BAR 17 BEAT 5/2` |

Track object fields (all optional except `name`):

| Field | Type | Text form |
|---|---|---|
| `name` | id | `TRACK BASS { ... }` |
| `engine` | id (registered strategy ID, resolved in MG-150) | `ENGINE bass_octave` |
| `role` | enum (score `TrackRole` names) | `ROLE bass` |
| `follow` | object `{kind: "harmony"|"track", target: id}` | `FOLLOW HARMONY [name]` / `FOLLOW TRACK BASS` |
| `register` | object `{low: pitch, high: pitch}` | `REGISTER D2..D3` |
| `theme` | id | `THEME MAIN` |
| `variation` | number | `VARIATION 0.35` |
| `params` | object id → number | `PARAM density = 0.5` (repeatable) |
| `sections` | array of id (≥1) | `SECTIONS INTRO, BUILD` |
| `channel` | int (MIDI channel 1..16, human numbering) | `CHANNEL 2` |
| `program` | int (GM program 0..127) | `PROGRAM 33` |

Enumerations (JSON lowercase; text accepts the uppercase keyword or lowercase word):
- `development`: `none`, `sequential`, `inversion`, `retrograde`, `retrograde_inversion`, `augmentation`, `diminution`, `fragmentation`.
- `follow.kind`: `harmony`, `track`.
- `key.mode`, `section.type`, `track.role`: lowercase identifiers; membership is checked in MG-150
  against the theory scale catalog, section type list and `TrackRole` names.

Numeric ranges (tempo, PPQ, bars, channel, ...) are semantic rules (MG-150/MG-151), not schema rules.

## 4. Resource limits (defaults, `LoadLimits`)

Input ≤ 1 MiB; JSON depth ≤ 32; JSON elements ≤ 100000; diagnostics ≤ 100 (one extra
`mgl.too_many_diagnostics` then stop); identifiers ≤ 64 chars; title ≤ 256 bytes; chord ≤ 32 chars.

## 5. Diagnostics

`Diagnostic{severity, code, message, path, location, hint}`. `path` is a JSON pointer
(`/tracks/1/engine`) for JSON input; `location` (1-based line/column, code-point columns) for text.
Formatting: `<line>:<col>: error <code>: <message>` (text) or `<path>: error <code>: <message>`.

Schema codes (MG-147): `mgl.schema.json_parse`, `mgl.schema.too_large`, `mgl.schema.too_deep`,
`mgl.schema.too_many_elements`, `mgl.schema.not_object`, `mgl.schema.missing_version`,
`mgl.schema.unsupported_version`, `mgl.schema.unknown_field`, `mgl.schema.missing_field`,
`mgl.schema.null_value`, `mgl.schema.type`, `mgl.schema.empty`, `mgl.schema.identifier`,
`mgl.schema.string_length`, `mgl.schema.encoding` (title not valid UTF-8), `mgl.schema.enum`, `mgl.schema.pitch`, `mgl.schema.chord`,
`mgl.schema.duration`, `mgl.schema.beat`, `mgl.too_many_diagnostics`.
Later features add `mgl.lex.*` (MG-148), `mgl.parse.*` (MG-149), `mgl.sem.*` (MG-150), `mgl.time.*` (MG-151).

## 6. Exclusions (security)

No expressions, variables, macros, includes/imports, file paths, URLs, shell or network constructs.
Titles are inert data. Identifier alphabet excludes `/ \ : . $ ( ) ;` and whitespace.

Locks: MGL v1 plan nodes carry no lock flags; locked notes/chords/tracks/sections live in
`mg::Composition` and are enforced when MGL is compiled or patched (MG-152 locked harmony segments,
MG-155 bounded regions, MG-159 transactional patches). The MGL module performs no file, network or
process access; it only transforms in-memory strings and values.

## 7. Versioning

`mgl_version` is mandatory. Unsupported versions are refused (`mgl.schema.unsupported_version`).
Adding optional fields is backward compatible within version 1; incompatible changes require a new
version and a migration (MG-156). Text documents start with `MGL <version>`. Since MG-156, `loadJson`/`fromJson`
still refuse other versions directly; explicit, reported conversion of older formats goes through `migrateJson` (§9.5).

## 8. Canonical dump layout (added in lead review, 2026-11-30)

`dumpCanonical` output is the canonical JSON: object keys sorted by byte order, 2-space indentation,
one key or array element per line, LF line endings, exactly one trailing newline, optional fields
omitted when unset, numbers in shortest round-trip form. Fixture comparisons strip carriage returns so
CRLF checkouts compare equal; the byte sequence above is what the dump produces.

## 9. Versioned additions within version 1

Additions are optional fields or newly accepted values; every document valid before an addition keeps its
meaning, canonical JSON and diagnostics. Documents using an addition are refused by builds that predate it
(closed schema), which is the intended behaviour for a plan language.

### 9.1 MG-152 harmony language (2026-11-30)

Detailed contract: specs/152-mg-152-harmony-language/contracts/harmony-language.md.

- Harmony bar items may be roman numerals `[b|#](I..VII|i..vii)suffix[/numeral]` (`iv`, `V7/V`, `bVII`, `#iv`, `viio7`)
  besides chord symbols, in JSON strings and text words. Roman numerals resolve in the key in force (document
  `key`, or the latest modulation at or before the harmony bar) via the theory library.
- Harmony object optional fields: `voicing` (enum close|open|drop2|drop3|spread), `cadences[]`
  `{type: authentic|half|plagal|deceptive, bar?}`, `modulations[]` `{key: {tonic, mode}, bar}`, `locks[]` `{from, to}`.
  Bars are harmony-relative (1-based over the expanded progression). Text: after the bars,
  `; VOICING v; CADENCE t [AT BAR n]; MODULATE K AT BAR n; LOCK BARS a..b | LOCK BAR n`.
- Lexer: keywords `CADENCE`, `LOCK`, `MODULATE`, `VOICING` (36 keywords); a word may start with `#` followed by
  I/V/i/v and continue across `/` followed by I/V/i/v.
- Codes: `mgl.harm.roman_without_key`, `mgl.harm.unknown_roman`, `mgl.harm.bar_range`, `mgl.harm.lock_range`,
  `mgl.harm.duplicate_modulation`, `mgl.harm.cadence_mismatch`, `mgl.harm.inexact_split`, `mgl.harm.too_long`,
  `mgl.harm.transpose_range`, `mgl.harm.locked`.
- Locks: locked harmony segments become locked `mg::ChordEvent`s; `applyHarmony` refuses (whole write) any change
  to an existing locked chord and never removes an existing lock.

### 9.2 MG-153 motif language (2026-11-30)

Detailed contract: specs/153-mg-153-motif-language/contracts/motif-language.md.

- Theme optional fields: `intervals` `{start: pitch, steps: [int -127..127 | "r"] (≥1)}` (text `INTERVALS D5 3 R -4`;
  steps are relative to the previous sounding pitch) and `transforms[]` `{op, semitones?, axis?, factor?, from?, to?}`
  (text: repeatable `TRANSFORM TRANSPOSE n | INVERT <pitch> | RETROGRADE | AUGMENT r | DIMINISH r | FRAGMENT a..b`).
- Document optional field `phrases[]` `{name, items: [{ref, transforms?} | {rest: duration}] (≥1)}`
  (text `PHRASE A { MAIN; REST 1/4; MAIN TRANSPOSE 5 }`). Themes and phrases share one namespace.
- Lexer keywords `INTERVALS`, `PHRASE`, `REST`, `TRANSFORM` (40 keywords); transform operation names are plain words.
- Identity: `mot1-` + 16 hex of FNV-1a-64 over `mot1|` + items (`<midi>:<n>/<d>` or `r:<n>/<d>`) joined by `;`.
  Content-only (spelling, form and name excluded); changing the function requires a new tag.
- Codes: `mgl.motif.cycle`, `mgl.motif.contradiction`, `mgl.motif.argument`, `mgl.motif.factor`, `mgl.motif.fragment_range`,
  `mgl.motif.range`, `mgl.motif.duplicate_name`, `mgl.motif.too_deep` (64 levels), `mgl.motif.too_long` (10,000 items);
  `mgl.parse.bad_interval`. Motif resolution never edits the score, so it cannot affect locked material.

### 9.3 MG-154 arrangement language (2026-11-30)

Detailed contract: specs/154-mg-154-arrangement-language/contracts/arrangement-language.md.

- Track optional fields: `instrument` (instrument catalog name), `density` (arrangement density 0..1, distinct from engine
  parameters), `overrides[]` `{section, engine?, density?, params?, variation?, mute? (true only)}` (text: repeatable
  `IN <SECTION> { ENGINE id; DENSITY x; PARAM a = v; VARIATION v; MUTE }`). Section optional field `energy_to`
  (text `ENERGY a TO b`; requires `energy`).
- Lexer keywords `DENSITY`, `IN`, `INSTRUMENT`, `MUTE`, `TO` (45 keywords).
- Compilation (`compileArrangement`): sections from MGL bar 1 with exact tick boundaries (timeline bar starts) and seconds
  from the canonical score time map (tempos at MIDI microsecond resolution); channels: explicit, else drums/percussion
  10, else the lowest free 1..16 except 10; programs: explicit, else instrument, drums 0; per-bar linear energy.
  `arrangementSkeleton` builds a note-free `mg::Composition`.
- Codes: `mgl.arr.unknown_instrument`, `mgl.arr.instrument_role` (warning), `mgl.arr.inactive_section`,
  `mgl.arr.duplicate_override`, `mgl.arr.energy_to_without_energy`, `mgl.arr.too_many_tracks` (warning in validation so
  that earlier valid plans stay valid; error in `compileArrangement`),
  `mgl.arr.channel_conflict` (warning); override engines/parameters reuse the `mgl.sem.*` engine rules.

### 9.4 MG-155 exact note directives (2026-11-30)

Detailed contract: specs/155-mg-155-exact-note-directives/contracts/patch-directives.md.

- Document optional field `patches[]` `{track, from, to, ops: [{op: clear|note|velocity|articulation|cc|bend, target?,
  pitch?, at?, length?, velocity?, articulation?, controller?, value?}] (≥1)}`; text
  `PATCH TRACK <name> BARS a..b { CLEAR [NOTES|CONTROLS|ALL]; NOTE <pitch> AT BAR n [BEAT b] LENGTH <dur> [VELOCITY v]
  [ARTICULATION a]; VELOCITY v; ARTICULATION a; CC n = v AT ...; BEND v AT ... }` (text CLEAR defaults to `all`).
- Lexer keywords `ARTICULATION`, `BEND`, `CC`, `CLEAR`, `LENGTH`, `NOTE`, `PATCH`, `VELOCITY` (53 keywords).
- Patches are plan data; `applyPatches(composition, doc, timeline)` edits the score of record inside
  [bar start a, bar start b+1) only (notes wholly inside; boundary-crossing notes untouched, warning
  `mgl.patch.boundary_note`), refuses locked tracks/notes/sections and, for note-adding/removing operations, locked chords,
  refuses same-pitch overlaps (invalid MIDI), and is all-or-nothing across all patches of the document.
- Codes: `mgl.patch.region`, `mgl.patch.argument`, `mgl.patch.unknown_track`, `mgl.patch.timeline_mismatch`,
  `mgl.patch.outside_region`, `mgl.patch.overlap`, `mgl.patch.locked_track`, `mgl.patch.locked_note`,
  `mgl.patch.locked_section`, `mgl.patch.locked_chord`, `mgl.patch.boundary_note` (warning); ranges via `mgl.sem.range`.

### 9.5 MG-156 canonical formatter and versioning (2026-11-30)

Detailed contract: specs/156-mg-156-canonical-formatter/contracts/formatter.md.

- `formatText(doc)` prints the canonical text: `MGL 1`, then COMPOSITION, PPQ, PICKUP, KEY, TEMPO*, METER*, SECTION*,
  HARMONY*, THEME*, PHRASE*, TRACK*, PATCH*, one statement per line, block items in a fixed order joined by `; `,
  uppercase keywords and enum words, shortest exact decimals without exponent, escaped strings, LF line endings.
  `parseText(formatText(d))` is the same AST and formatting is idempotent; unrepresentable values are refused
  (`mgl.fmt.unrepresentable`). `formatSource` converts text or JSON (migrating old JSON) to canonical text or JSON.
- Comments are trivia: not part of the AST, dropped by the canonical form, counted (`LexResult::comments`) and reported
  as the note `mgl.fmt.comments_dropped`. The title is the only free-text metadata and is preserved exactly.
- Normalizations on load (same meaning, one form): a `clear` patch operation without `target` loads as `all`. The text
  grammar accepts a keyword as a harmony name when it is followed by `{`.
- Versioning (refines §7): `detectVersion` / `migrateJson` with a registry of single-step migrations. The only
  predecessor is the round-1 song-plan JSON (`ai::SongPlan`, no `mgl_version`), treated as version 0 and converted by
  `round1_song_plan_to_mgl1`; every dropped field is reported (`mgl.migrate.dropped_field`, note). Migration is explicit
  and reported, never silent. Refused: newer versions (`mgl.migrate.newer_version`), versions < 1 declared explicitly
  (`mgl.migrate.unsupported_version`), non-integer versions (`mgl.migrate.bad_version`), unknown documents
  (`mgl.migrate.unknown_format`), gaps in the step chain (`mgl.migrate.no_path`), invalid legacy content
  (`mgl.migrate.invalid_legacy`), failing steps (`mgl.migrate.step_failed`). Text documents declare `MGL 1`; any other
  number is refused by the parser (`mgl.parse.unsupported_version`).

### 9.6 MG-157 compiler (2026-11-30)

Detailed contract: specs/157-mg-157-mgl-compiler/contracts/compiler.md. No syntax change.

- `compile(doc, {seed, registry, base, limits})` returns the score of record (`mg::Composition`) plus diagnostics and a
  source map (stable ids, plan JSON pointers, text locations; never a copy of the notes). Stages: `validateSemantics`,
  `buildTimeline`, `compileArrangement` + `arrangementSkeleton`, `realizeHarmony` + `applyHarmony`, `resolveMotifs`, per active
  unmuted track x section cell the registered engine (stream `RandomStream(seed).substream("mgl/<track>/<section>")`, register
  else instrument range, plan params, section energy for engines with an `energy` parameter) or, for engine-less tracks with a
  THEME, the resolved theme tiled from the section start (velocity 90, cut at the section end), then `applyPatches` and
  `validateComposition`. Note ids follow track order then (start, pitch, duration, velocity). Metadata `mgl.compiler`
  (`mgl-compile-1`), `mgl.seed`, `mgl.source_sha256` (SHA-256 of `dumpCanonical`). Same canonical plan + seed => identical
  canonical MIDI.
- Base composition (recompile): equal time map required; locked sections, chords, tracks and notes are kept exactly or the
  compile is refused; the base is never modified.
- `toComposeRequest(doc, seed)` projects to the existing `gen::ComposeRequest` and reports every loss.
- Codes: `mgl.compile.engine_failed`, `mgl.compile.too_large`, `mgl.compile.invalid_score`, `mgl.compile.timeline_mismatch`,
  `mgl.compile.locked_section`, `mgl.compile.locked_chord`, `mgl.compile.locked_track`; notes `mgl.compile.unrealized`,
  `mgl.compile.empty_track`, `mgl.compile.clipped`, `mgl.compile.no_sections`, `mgl.compile.request_lossy`.

### 9.7 MG-158 decompiler (2026-11-30)

Detailed contract: specs/158-mg-158-mgl-decompiler/contracts/decompiler.md. No syntax change.

- `decompile(composition)` / `decompileMidi(bytes)` produce a valid plan: PPQ, TEMPO (exact microseconds per quarter or
  reported), METER, KEY, sections tiled from bar 1 (fillers `GAP_<n>`, `TAIL`, `ALL`), one harmony `<SECTION>_H` per section
  with chords (one harmony bar per bar, chords splitting it equally), engine-less tracks (ROLE, CHANNEL, PROGRAM) and one
  exact-note `PATCH TRACK <name> BARS 1..<last>` per track (NOTE with exact length, tuplets `A:N` for non-power-of-two
  denominators; CC; BEND). `compile(decompile(c))` reproduces the supported events (`roundtripProjection`).
- Reported once per kind with a count and the first score path: warnings `mgl.decompile.unrepresentable`, `sections`, `chord`,
  `pressure`, `program_change`, `overlap`, `duplicate_control`; notes `mgl.decompile.lock` (track/section/chord/note locks; chord
  locks stay out of the plan because MG-155 patches refuse note additions under locked chords), `motif`, `key_change`,
  `mute_solo`, `engine`, `metadata`, `chord_split`, `rename`, `section_fill`, `import`; error `mgl.decompile.midi`.
- Compiler refinement: `mgl.compile.empty_track` is no longer reported for a track that a PATCH fills.

### 9.8 MG-159 patch transactions (2026-11-30)

Detailed contract: specs/159-mg-159-mgl-patches/contracts/transaction.md. No MGL text syntax change; transactions have their
own JSON form `{"mgl_patch": 1, "base_revision", "ops": [...]}`.

- Project = plan + compiled composition; revision `r1-` + SHA-256 of the canonical plan JSON, a newline and the canonical
  composition JSON. `applyTransaction` refuses a stale `base_revision` (`mgl.tx.stale_revision`), runs the operations in order
  on a copy and replaces the project only if all succeed; receipts carry a diff (`diffProjects`) and an undo snapshot;
  `undoTransaction` requires the project to be at the receipt's after-revision.
- Operations: `replace_motif` (theme material; engine-less theme tracks re-tiled from a fresh compile), `revise_chord`
  (one expanded harmony bar outside repeat groups; chords rewritten through `applyHarmony`), `regenerate_phrase` (engine
  cell(s) of a section or bar range with an explicit seed, through the MG-157 compiler), `adjust_track` (program, channel,
  engine label, mute, transpose, velocity offset on unlocked notes).
- Locks: locked tracks are never touched (`mgl.tx.locked_track`); locked sections block region replacement
  (`mgl.tx.locked_section`); locked chords must be reproduced (`mgl.tx.locked_chord`); locked notes are kept exactly.
- Codes: `mgl.tx.stale_revision`, `unknown_theme`, `unknown_harmony`, `unknown_track`, `unknown_section`, `bar_range`,
  `no_engine`, `inactive_section`, `range`, `locked_track`, `locked_section`, `locked_chord`, `invalid_plan`, `compile_failed`,
  `timeline_mismatch`, `argument`, `mgl.tx.schema.*` (json_parse, not_object, version, unknown_field, missing_field, type,
  empty, too_many_ops).

### 9.9 MG-160 preview and dry run (2026-11-30)

Detailed contract: specs/160-mg-160-mgl-preview-and-dry-run/contracts/preview.md. No syntax change.

- `previewCompile(doc, {registry, base, limits})` runs only generator-free stages (semantic, timeline, arrangement, harmony,
  motifs) and reports the compile's error codes, a `ResourceEstimate` (bars, ticks, seconds, cells, chords, patch and NOTE
  operations, exact theme notes, `engineNoteUpperBound` = 32 x notated beats per engine cell, a documented heuristic) and planned
  changes (`regenerate`, `retile`; with a base: `section`, `track`, `chords`, `retain`). With a base it reports the compile's
  refusals (`mgl.compile.timeline_mismatch`, `locked_section`, `locked_chord`, `locked_track`). `mgl.preview.too_large` (error)
  when the bound exceeds the note limit. Inputs are const and unchanged; no generator runs.
- `previewTransaction(project, tx)` runs the MG-159 operation code in dry-run mode (generation replaced by `regenerate`/`retile`
  region records) on a copy and reports the same verdict, error code and `/ops/i` as `applyTransaction` (except failures only
  a generator could reveal), plus plan JSON pointers, chord, track and note changes.

### 9.10 MG-161 command line (2026-11-30)

Detailed contract: specs/161-mg-161-mgl-cli/contracts/cli.md. No syntax change.

- `midigenesis mgl validate|format|compile|inspect|revision|patch|decompile` (src/cli/mgl_cli.cpp) uses only the core MGL API;
  the executable links only `mg_core` (ADR 0006). Plans are MGL text or JSON (JSON migrated, §9.5).
- Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation or refusal, 6 generation or export. MGL diagnostics are classified in
  core by `cliExitCode` (`include/midigenesis/mgl/exit_codes.h`): `mgl.lex/parse/schema/migrate.*`, `mgl.tx.schema.*`,
  `mgl.decompile.midi` → 4; `mgl.compile.engine_failed/invalid_score/too_large`, `mgl.fmt.unrepresentable` → 6; other errors → 5.
- Outputs are written atomically; refused patches and dry runs write nothing; diagnostics go to stderr as `<file>: <diagnostic>`.

### 9.11 MG-162 studio editor (2026-11-30)

Detailed contract: specs/162-mg-162-mgl-studio-editor/contracts/editor.md. No syntax change.

- Core editor services (`include/midigenesis/mgl/editor.h`, Qt-free): `highlightLine` (spans from the core lexer and its comment
  rules, block-comment state carried between lines), `completeAt` (context from the preceding tokens: keywords, registered
  engines, roles, instruments, declared sections/tracks/themes/phrases/harmonies; works on incomplete text; ≤ 200 items),
  `loadPlanSource` / `checkPlan` (the `midigenesis mgl` loading rules plus `previewCompile`, optional base) and
  `compositionHasLocks`.
- Studio "MGL plan" dock (`mg::gui::MglEditorPanel`): Check, Format (valid plans only), Preview (records the MG-159 revision of
  plan + composition), Apply (one `StudioDocument` undo step; compiles over the open composition when it holds any lock, so the
  MG-157 compiler keeps locks exactly or refuses). GUI-level refusal codes: `mgl.editor.invalid_plan`,
  `mgl.editor.stale_preview` (no preview, or plan/composition changed since it), `mgl.editor.compile_refused`. Refusals change
  nothing.

### 9.12 MG-163 schema tooling (2026-11-30)

Detailed contract: specs/163-mg-163-mgl-schema-tooling/contracts/schema-tooling.md. No syntax change.

- `mglJsonSchema()` / `mglSchemaText()` (`include/midigenesis/mgl/schema.h`): JSON Schema draft 2020-12 of MGL 1 JSON plans,
  `$id` `urn:midigenesis:mgl:1`, `x-mgl-schema-revision` 1, generated from one field table mirroring the closed loader; canonical
  text (sorted keys, LF) pinned by `kMglSchemaSha256`. The schema accepts every loadable plan and rejects schema-level errors; it is
  necessary, not sufficient (ranges, duration term bounds and power-of-two denominators, title bytes, references and theory
  checks stay loader/semantic rules, listed in its `description`). `$schema`/`$id` are identifiers; nothing is fetched.
- `validateJsonSchema` validates the keyword subset the schema uses (codes `mgl.jsonschema.*`, JSON-pointer paths, bounded
  diagnostics and recursion; unsupported keywords are reported).
- `modelExamples()` (8 original canonical plans, each loaded, previewed, compiled twice identically, formatted to itself and
  schema-checked by tests) and `modelReference()` (concise rules + examples + schema pin, pinned by `kModelReferenceSha256`).
- CLI `midigenesis mgl schema|examples [--out FILE]`; checked-in copies docs/mgl/mgl-1.schema.json and
  docs/mgl/model-reference.md are drift-checked by CTest (line endings ignored). A schema change bumps the revision and both
  pinned hashes and regenerates the copies.

### 9.13 MG-164 coverage (2026-11-30)

Detailed contract: specs/164-mg-164-mgl-coverage/contracts/coverage.md. No syntax change; schema unchanged.

- Construct catalog (`include/midigenesis/mgl/coverage.h`): one entry per construct identity (JSON pointer pattern, `=value` for
  enumerated values and notation variants), kind, text form, semantics, realization (compiled | validated | recorded), introducing
  feature and aliases (listed, never counted). Enumerated fields count their values (incl. the 13 track roles). Counted =
  compiled + validated (110 of 126 at MG-164); recorded-only constructs (VARIATION, DEVELOPMENT, VOICING, ENERGY..TO) are
  documented and reported by the compiler as `mgl.compile.unrealized`. Matrix: `midigenesis mgl coverage`,
  docs/mgl/coverage-matrix.md (drift-checked). One conformance case per entry in tests/unit/test_mgl_coverage.cpp.
- Phrases on tracks: an engine-less track's `THEME` may name a phrase (one namespace with themes); the resolved phrase is tiled
  like a theme (origin `phrase:<name>`); phrases played by a track get no "not placed" note; `replace_motif` re-tiles tracks whose
  phrase references the replaced theme; preview counts phrase notes.
- DENSITY (track and `IN <section>` override) is realized: each engine cell keeps the notes with index i (start, pitch, duration,
  velocity order) where `floor((i+1)d) > floor(id)`; theme/phrase tiling, patches, locked and retained base notes are unaffected.
  Behaviour change: plans that set DENSITY compile to fewer engine notes than under MG-157..MG-163 (no historical oracle pins such a
  plan); the DENSITY `mgl.compile.unrealized` notes are gone.

### 9.14 MG-165 corpus (2026-11-30)

Detailed contract: specs/165-mg-165-mgl-corpus/contracts/corpus.md. No syntax change.

- tests/fixtures/mgl/corpus/: 9 original five-minute song plans (pop, rock, house, lo-fi hip-hop, jazz, ambient, folk, cinematic,
  latin; 285..315 s) and 12 short technique exercises (≤ 8 bars), canonical, zero errors and warnings, no recorded-only constructs.
  corpus.json records kind, family, purpose, seed and the SHA-256 of the SMF bytes of `compile(plan, seed)`; tests reproduce every
  pin and the CLI compiles one song twice byte-identically. Originality guards: unique titles outside a deny list of well-known
  works, the title as the only string, no URLs/paths, theme identities unique within the corpus and distinct from other fixtures.
  Provenance: original material written for MidiGenesis; guards are not proof of non-infringement. Engine or compiler changes
  that alter output must re-record the affected pins with the reason.

### 9.15 MG-166 robustness (2026-11-30)

Detailed contract: specs/166-mg-166-mgl-robustness/contracts/robustness.md. No syntax change.

- Harness (`include/midigenesis/mgl/robustness.h`): seeded, deterministic mutation of MGL text/JSON and SMF bytes, 37 adversarial
  plans, `checkInput` driving lex, load, format round trip, schema, preview, compile (note budget) and transaction load with
  bounds checks (no escaped exception, per-input time budget, ≤ 101 diagnostics per stage, sanitized text, canonical round trip).
  CLI `midigenesis mgl fuzz [--seed N] [--iterations N] PLAN...` (exit 5 on findings). Pinned campaigns: 600 + 400 text/JSON
  mutants, 400 SMF mutants; zero findings.
- Sanitization: `sanitizeText` escapes C0/DEL (`\xNN`), invalid UTF-8 bytes and bidirectional controls (`\u{XXXX}`) and clips
  to 1 KiB; applied in `DiagnosticSink::report`, `formatDiagnostic` and (via `boundDiagnostics`, which also caps results at 100 +
  `mgl.too_many_diagnostics`) at the public entry points compile, previewCompile, previewTransaction, applyTransaction,
  undoTransaction, loadTransactionJson, decompile, decompileMidi, formatText, formatSource and checkPlan.
- Defects fixed (found by the harness): result diagnostics of preview/compile were unbounded (141 and 334 seen) when stages
  concatenated their lists; `mgl.compile.invalid_score` carried a multi-line message (now one line); JSON-key-derived text reached
  diagnostics raw (escape sequences, bidi overrides, 5000-character keys); theme `FROM` and phrase chains declared in dependency
  order bypassed the documented 64-level limit (memoized resolution) and grew quadratically (3000-level chains took 139 s in
  Debug) — levels are now tracked per theme/phrase and `mgl.motif.too_deep` is reported; many references to one large phrase
  multiplied memory — a total budget of 1,000,000 resolved motif items per plan reports `mgl.motif.too_long`.
- Behaviour changes: plans with in-order theme/phrase chains deeper than 64 levels or more than 1,000,000 resolved motif items are
  now refused (previously accepted); diagnostics containing control characters or longer than 1 KiB are escaped/clipped. Valid
  plans compile exactly as before (MG-157 oracle and MG-165 corpus pins unchanged).
