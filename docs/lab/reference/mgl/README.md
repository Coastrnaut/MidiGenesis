# MGL reference

MGL (MidiGenesis Language) is a small, deterministic plan language: a plan states the form, harmony, themes and
tracks of a piece, and the compiler turns it into notes with the product's own engines. Plans are what language
models and the MCP tools exchange with MidiGenesis; they never contain URLs, paths or code.

| Page | Contents | Produced by |
|---|---|---|
| [grammar.md](../../../mgl/grammar.md) | Complete text grammar: every keyword (including `BPM`, `CLEAR`, `LOCK`, `TENSION`) and statement form with a validated example | written by hand, checked by `docs.mgl_grammar_complete` |
| [model-reference.md](../../../../tests/resources/generated/reference/mgl/model-reference.md) | Rules and eight worked examples (the quick reference given to models) | `midigenesis mgl examples` |
| [coverage-matrix.md](../../../../tests/resources/generated/reference/mgl/coverage-matrix.md) | Every construct with its realization (compiled, validated or recorded) | `midigenesis mgl coverage` |
| [mgl-1.schema.json](../../../mgl/mgl-1.schema.json) | JSON Schema of the JSON form of MGL 1 | `midigenesis mgl schema` |

The last three pages are generated; the documentation checker regenerates them with the built tool and fails when a
committed copy is stale. MGL 1 has <!--count:mgl-constructs-->133 constructs (aliases not counted).

model-reference.md is the short quick reference given to models and is regenerated from the product, so it is
not edited by hand; it states the rules for `BPM`, `TENSION`, harmony `LOCK` and patch `CLEAR` in one line each.
[grammar.md](../../../mgl/grammar.md#keyword-index) lists every keyword with its full grammar.

## Commands

```text
midigenesis mgl validate PLAN [--lint] [--json] [--value-ranges]
midigenesis mgl format PLAN [--json] [--out FILE] [--check]
midigenesis mgl compile PLAN --out FILE.mid [--seed N] [--project FILE.mgproj] [--base FILE.mgproj] [--source-map FILE.json]
midigenesis mgl inspect PLAN [--base FILE.mgproj]
midigenesis mgl revision PLAN PROJECT.mgproj
midigenesis mgl patch PLAN PROJECT.mgproj PATCH.json (--dry-run | --out-plan FILE --out-project FILE.mgproj)
midigenesis mgl decompile FILE.mid|FILE.mgproj [--notes] [--out FILE] [--json]
midigenesis mgl import FILE.abc|FILE.json [--format abc|json] [--out PLAN] [--project FILE.mgproj]
midigenesis mgl schema|examples|coverage [--out FILE]
midigenesis mgl fuzz [--seed N] [--iterations N] PLAN...
midigenesis mgl registers PLAN [--seeds N[,N[,N]]] [--json] [--out FILE]
midigenesis mgl grammar [--json | --schema] [--out FILE]
```

`mgl grammar` (MG-724) prints the complete generated MGL 1 text grammar: ISO 14977 EBNF by default, the JSON grammar
(`midigenesis.mgl.grammar.v1`) with `--json` and its JSON Schema with `--schema`. The committed copies are
[grammar/mgl-1.ebnf](../../../mgl/grammar/mgl-1.ebnf), [grammar/mgl-1.grammar.json](../../../mgl/grammar/mgl-1.grammar.json) and
[grammar/mgl-1.grammar.schema.json](../../../mgl/grammar/mgl-1.grammar.schema.json); each production lists the diagnostic codes it
can raise and the semantic and lint codes that can follow (described on this page).

Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation or refusal, 6 generation or export.

`validate --lint` (MG-619) also runs the plan lint before any compile: role gate ranges and engine register minimums
against REGISTERs, one sustained harmony part per band per section, theme length against the harmony loop and the
section, bar sums and bar-line crossings, theme strong beats against the plan's chords, duplicate names and the MIDI
channel budget. Each finding prints its rule id, severity, line and a fix hint; `--json` prints the structured report.
Lint errors exit 5, warnings alone exit 0, and lint never changes the plan. Rules and severities:
`specs/619-mg-619-mgl-plan-lint/contracts/lint.md`.

`validate` and `compile` (MG-1982) print a line `flag: CODE: message` for a valid plan whose song has no notes
(`song.no_notes`), has a section without notes (`song.empty_section`) or repeats one pitch class on every pitched track
(`song.one_pitch_class`). Such a song is kept and the exit code stays 0, but it does not count as a success.
`song.pitched_drum_on_bass` is a hint: a tuned drum sounds on the bass note or one of its harmonics. No flag is no proof of a
good song. `validate --value-ranges` lists numbers of the plan whose neighbours give the same notes, so a change has no effect.

`import` (MG-1600) turns an ABC tune or a JSON note list (`mg.theory.notes/1`) into a plan of exact notes, checks and
compiles it like any other plan and writes the plan (`--out`, else standard output) and the song (`--project`). A value
MGL refuses is refused with the MGL code and the place in the input, and nothing is written. The ABC notation it reads,
leaves out (counted in a note) and refuses: `specs/1600-mg-1600-song-import-musician-create-cap-0220/contracts/import.md`.

`registers` (MG-638) plans registers for the whole mix: it suggests a REGISTER band per pitched engine track (bass
low, harmony in the middle, melody above, a high layer above the melody; one sustained harmony part per band among
parts that play together), flags overlapping parts with their colliding notes, and measures
`arrangement.register_collisions` by compiling the plan and each candidate layout over the seeds (default 1,2,3). A
changed layout is suggested only when its mean collision rate is strictly lower; otherwise the plan is kept. `--out`
writes the proposed plan to a new file (the input path is refused with `registers.same_path`); the plan itself is never
changed. The MCP tool `mgl.registers` returns the same report and proposed text, and the studio offers octave moves
for the song on screen under Tools > Register planner. Contract:
`specs/638-mg-638-whole-mix-register-planner/contracts/register-planner.md`.

## A plan from start to finish

The sample plan [morning_canon.mgl](../../../samples/morning_canon.mgl) (written for this repository) is used below; the
documentation checker runs these commands in a scratch folder that holds a copy of `docs/samples/` as `samples/`.

```console mg-verify
# Validate, then confirm the plan is already in canonical form.
$ midigenesis mgl validate samples/morning_canon.mgl
ok samples/morning_canon.mgl warnings=0 notes=0
$ midigenesis mgl format samples/morning_canon.mgl --check
canonical samples/morning_canon.mgl
# Compile with a seed; also write a project that remembers the plan.
$ midigenesis mgl compile samples/morning_canon.mgl --seed 303 --out canon.mid --project canon.mgproj
wrote canon.mid tracks=4 notes=144 bars=8 seed=303
# The revision identifies the plan and project pair that a patch must be based on.
$ midigenesis mgl revision samples/morning_canon.mgl canon.mgproj
r1-...
```

`inspect` previews what a compile would change, as JSON, without writing anything. `decompile` goes the other way:
it writes a plan that reproduces an existing MIDI file or project exactly (recorded engine notes are kept, not
re-run) and lists what the plan cannot carry:

```console mg-verify
$ midigenesis mgl compile samples/morning_canon.mgl --seed 303 --out canon.mid
wrote canon.mid ...
$ midigenesis mgl decompile canon.mid --out back.mgl
canon.mid: /tracks/0/engine: note mgl.decompile.engine: 4 recorded engine(s) are not re-run; their notes are kept exactly ...
$ midigenesis mgl validate back.mgl
ok back.mgl ...
```

A project written by `mgl compile --project` (or `mgl import --project`) also keeps the plan it comes from. As long as
the song has not been changed since, `decompile` returns that plan, with its engines, themes and harmonies, and
compiling it with the same seed gives the same file. `--notes` asks for the exact-note plan instead. A changed song, or
one compiled with `--follow-chords`, `--drum-feel`, `--engine-mode` or `--base` (a plan does not keep these options),
always gives the exact-note plan, with the note `mgl.decompile.plan_not_used`.

A file that is not a plan is refused with a located diagnostic and a non-zero exit code (5 here; see the exit codes
above):

```console mg-verify
$ midigenesis mgl validate samples/README.md
samples/README.md: 1:1: error mgl.lex.unexpected_char: unexpected character '#' ...
[exit 5]
```

## Section overrides and per-section themes

Inside a TRACK, `IN <SECTION> { ... }` changes the track for one section: `ENGINE`, `THEME`, `DENSITY`, `PARAM`,
`VARIATION` (recorded only) and `MUTE`. `THEME <name>` (MG-617) names a THEME or PHRASE, so one instrument can carry
both its verse and its chorus melody:

```text
TRACK VOX { ROLE LEAD; THEME VERSE_TUNE; IN CHORUS { THEME CHORUS_TUNE } }
TRACK KEYS { ENGINE gv_ghost_variation; ROLE PIANO; REGISTER F2..F4; IN OUTRO { THEME VERSE_TUNE } }
```

The section's theme is tiled from the section start and its notes are tagged with the theme name. An override THEME
replaces the track's ENGINE in that section; an override that sets both ENGINE and THEME uses the engine and the
compiler reports the theme as ignored (`mgl.compile.unrealized`). An unknown name is `mgl.sem.unknown_reference`.
The formatter writes override items in the order ENGINE, THEME, DENSITY, PARAM, VARIATION, MUTE; the JSON form uses
`"theme"` in `tracks[*].overrides[*]`. Editing a theme with the `replace_motif` transaction re-tiles every section
that plays it, including override sections.

Melody metrics (MG-617) read the whole melody: every Lead-role track merged (top note per onset), or, when a song has
no Lead-role track, every non-bass track that plays a theme, or as a last resort the highest track. `analyze` reports
the choice as `melodySource` and says "no Lead-role track" when there is none.

## Themes in another meter (MG-1400)

`THEME HOOK { METER 4/4; MOTIF C5 D5 E5 F5; RHYTHM 1/4 1/4 1/4 1/4 }` says that the theme is written in 4/4. In a 3/4
section each written bar is regrouped into one 3/4 bar, here 1/4 1/4 1/8 1/8, so the theme starts on beat 1 in every
statement. Without `METER` the theme keeps its durations and runs across the bar lines, as before.

## Genre (MG-1396)

`GENRE POP` at the top level says which genre the plan is meant to be; use an id from `midigenesis presets`. An unknown
id is `mgl.sem.unknown_genre`. The statement changes no note. A project saved by `mgl compile --project` keeps it, and
`midigenesis analyze song.mgproj --brief brief.json` reports the stated genre, the genre the brief asks for and whether
they match. `GENRE` is not a reserved word.

## More than 15 melodic tracks (MG-3546)

A MIDI file has 16 channels, and channel 10 is for drums. A plan with more than 15 melodic tracks is therefore refused
(`mgl.arr.too_many_tracks`), because one synthesizer could not give each track its own sound. In a DAW each track has its
own instrument, so the channel does not matter there. `CHANNELS REPEAT` above the tracks says that the file is for a DAW:
the free channels are used first, then the other tracks take channels 1 to 9 and 11 to 16 again in turn, and one warning
`mgl.arr.channel_conflict` says so. A written `CHANNEL` stays. The section plan of `midigenesis song-from-source` accepts
`"channels": "repeat"` for the same purpose. `CHANNELS` is not a reserved word.

## Pressure and MPE (MG-1393)

In a PATCH, `PRESSURE 80 AT BAR 2` writes one channel pressure event (how hard the keys of the channel are held) and
`PRESSURE E4 60 AT BAR 2` one poly pressure event for that key only. Values are 0..127. `PRESSURE` is not a reserved
word.

In an MPE part (MIDI Polyphonic Expression) each sounding note has its own channel. Announce the zone on channel 1 with
the three controllers below (`CC 6` is the number of voices), then write one track per voice on channels 2, 3 and so on:

```text
MGL 1
SECTION A 2 BARS
TRACK ZONE { CHANNEL 1 }
TRACK VOICE_1 { CHANNEL 2; PROGRAM 89 }
TRACK VOICE_2 { CHANNEL 3; PROGRAM 89 }
PATCH TRACK ZONE BAR 1 { CC 101 = 0 AT BAR 1; CC 100 = 6 AT BAR 1; CC 6 = 2 AT BAR 1 }
PATCH TRACK VOICE_1 BARS 1..2 { NOTE C4 AT BAR 1 LENGTH 2/1; PRESSURE 40 AT BAR 1; PRESSURE 90 AT BAR 2; BEND 300 AT BAR 2 }
PATCH TRACK VOICE_2 BARS 1..2 { NOTE E4 AT BAR 1 LENGTH 2/1; PRESSURE 20 AT BAR 1; CC 74 = 100 AT BAR 2; BEND -300 AT BAR 2 }
```

`midigenesis analyze` counts these events and lists each MPE zone under `expression`. A song without them has no such
entry.

## Engine parameters (MG-621)

- Whole-number parameters (`length`, `unit_bars`, `phrase_bars`, `chord_snap`, `span` and others) refuse fractions:
  `PARAM length = 4.5` fails with `mgl.sem.param_integer` and the hint "use 4 or 5". The contour engines' `density`
  (notes per beat, 1..4) still accepts older fractional values but plays them rounded down: `PARAM density = 2.5` plays
  as 2 and validation warns `mgl.sem.param_truncated` with the hint "write 2 or 3". Values outside 1..4 fail with
  `mgl.sem.param_range`.
- The drum engines' `energy` (0..1, engine version 2, MG-653) scales every hit velocity continuously (x0.65 at 0, x1.0
  at the default 0.7, x1.15 at 1), so every value acts. The pattern changes only above 0.5: every value from 0 to 0.5
  plays the same base pattern; above 0.5 a crash opens the first bar, and `drums_four_on_floor` (open hats above 0.6, sixteenth hats above
  0.8), `drums_breakbeat` and `drums_rock` (an extra kick above 0.6) and `drums_half_time` (an extra kick above 0.5) add
  hits. `drums_broken_beat` and `drums_ambient_pulse` only add the crash. The parameter description returned by the MCP
  `generator.describe` tool states the same. An opt-in `velocity` parameter (0.25..1.5, default 1) scales every hit.
  A section `ENERGY` passed to a drum track keeps the threshold-only response (the compiler sets `energy_velocity = 0`,
  so compiled plans stay pinned, and the full-song engine does the same because it applies its own section dynamics);
  `PARAM energy_velocity = 1` on the track opts in to the continuous velocity response.
- `PARAM chord_snap = 1` on a motif or phrase engine moves each strong-beat note that is not a chord tone to a nearby
  chord tone in the register; onsets, durations and other notes stay as they were. The default `0` keeps the
  earlier output.
- Leads written for you (owner decision 2026-12-03): when an AI plan (Claude, Qwen or the announced offline plan in the
  AI song flow) or the built-in planner gives a `LEAD` (or `MELODY`) track a motif or phrase engine, the studio adds
  `PARAM chord_snap = 1` to the plan it generates from. A `chord_snap` value already in the plan, `0` included, is kept;
  plans you write yourself are never changed, and the engine default stays `0`.
- `PARAM span = 7` on a `contour_*` engine draws the contour over eight scale pitches centred in the register, so the
  line moves by step more often (`0`, the default, uses the whole register).
- `PARAM density_mode = 1` on a track (or an `IN` block) with `DENSITY` below 1 keeps the same thinned notes but holds
  each one until the next kept note instead of leaving gaps; without `DENSITY` it warns `mgl.sem.density_mode_unused`.
  When `DENSITY` removes every strong-beat note of a pitched track in a section, the compiler reports the note
  `mgl.compile.density_strong_beats`.

## Section tension and cadences

- `TENSION t` on a section shapes its ENGINE notes. 0.5 is neutral; a section without `TENSION` plays the same notes as
  `TENSION 0.5`. Above 0.5 the notes get louder (up to +15 % velocity) and a seeded share of them (up to half) moves by
  a step to tones outside the chord and the tonic triad; below 0.5 they get softer (down to -15 %) and the share moves
  to chord tones of the tonic triad. Drums change only in loudness; bass notes on a chord change keep their pitch.
  Higher planned tension gives a higher measured tonal tension proxy (`tension.curve_correlation`, MG-262).
  The song-engine path (the compose request built from an MGL plan, and AI or planner plans whose sections give a
  `tension`) carries the value as the section's declared tension, and `composeSong` applies the same rule to the engine
  notes of that section (the recurring song theme is not changed); a section without one plays as before.
- `CADENCE` on a harmony shapes the cadence chord: the melody (LEAD, WINDS, BRASS) ends on the tonic (HALF: the
  dominant's root or fifth) and holds it to the chord's end, stepping in from the leading tone or scale degree 2 for
  AUTHENTIC and DECEPTIVE; the bass plays the chord roots; chord and pad parts put the target on top and the root at the
  bottom of the cadence chord's attack.
- Themes, phrases and PATCH notes are never changed by either. [grammar.md](../../../mgl/grammar.md#section) and
  [grammar.md](../../../mgl/grammar.md#harmony) give the exact rules.

## Where MGL is used

- The studio's MGL editor (MG-162) edits, validates and previews plans.
- The MCP server exposes `mgl.validate`, `mgl.lint`, `mgl.format`, `mgl.registers` and `mgl.compile_candidate` and the transactional edit tools ([API and MCP setup](../mcp/host-configuration.md#api-and-mcp-setup)).
- Model providers receive [model-reference.md](../../../../tests/resources/generated/reference/mgl/model-reference.md) as the language description.
- Locks are respected: `PATCH` and compile never change locked tracks, chords or notes.
