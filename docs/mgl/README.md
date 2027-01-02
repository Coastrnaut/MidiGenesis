# MGL reference

What this is: the reference for MGL, the plain text plan language that describes a piece's form, harmony, themes and
tracks.
How to run it: write a plan in a `.mgl` file and check or compile it with the `midigenesis` command line, as shown
below.

MGL (MidiGenesis Language) is a small, deterministic plan language: a plan states the form, harmony, themes and
tracks of a piece, and the compiler turns it into notes with the product's own engines. Plans are what language
models and the MCP tools exchange with MidiGenesis; they never contain URLs, paths or code. MGL 1 has
<!--count:mgl-constructs-->162 constructs (aliases not counted).

## A minimal plan

```mgl
MGL 1
KEY A_MINOR
TEMPO 100
SECTION VERSE 4 BARS { TYPE VERSE }
HARMONY main { Am | F | C | G }
THEME TUNE { MOTIF E4 G4 A4 G4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }
TRACK LEAD { ROLE LEAD; THEME TUNE; FOLLOW HARMONY main SNAP }
```

Every plan starts with the header `MGL 1`. Sections run in order from bar 1, a `HARMONY` gives the chords, a
`THEME` is written melody, and each `TRACK` either names an `ENGINE` that writes its notes or plays a theme.
`PATCH` writes exact notes into a bar region after generation. Locks are respected: `PATCH` and compile never
change locked tracks, chords or notes.

## A plan from start to finish

The sample plan [morning_canon.mgl](../../examples/morning_canon.mgl) (written for this repository) is used below; the
documentation checker runs these commands in a scratch folder that holds a copy of `examples/`.

```console mg-verify
# Validate, then confirm the plan is already in canonical form.
$ midigenesis mgl validate examples/morning_canon.mgl
ok examples/morning_canon.mgl warnings=0 notes=0
$ midigenesis mgl format examples/morning_canon.mgl --check
canonical examples/morning_canon.mgl
# Compile with a seed; also write a project that remembers the plan.
$ midigenesis mgl compile examples/morning_canon.mgl --seed 303 --out canon.mid --project canon.mgproj
wrote canon.mid tracks=4 notes=144 bars=8 seed=303
# The revision identifies the plan and project pair that a patch must be based on.
$ midigenesis mgl revision examples/morning_canon.mgl canon.mgproj
r1-...
```

Other `midigenesis mgl` commands: `validate --lint` checks a plan for common problems (register limits, bar sums,
duplicate names, the MIDI channel budget) before any compile, without changing it; `inspect` previews what a compile
would change; `decompile` writes a plan that reproduces an existing MIDI file or project; `registers` suggests a
register band for each track of the mix; `grammar`, `schema`, `examples` and `coverage` print the generated
references. A file that is not a plan is refused with a located diagnostic and exit code 5. The full command list
is in the [CLI reference](../cli/README.md).

## Pages

| Page | Contents |
|---|---|
| [grammar.md](grammar.md) | Complete text grammar: every keyword (see the [keyword index](grammar.md#keyword-index)) and statement form, each with a validated example |
| [mgl-1.schema.json](mgl-1.schema.json) | JSON Schema of the JSON form of MGL 1 (`midigenesis mgl schema`) |
| [grammar/](grammar/mgl-1.ebnf) | Machine-readable grammar: [mgl-1.ebnf](grammar/mgl-1.ebnf), [mgl-1.grammar.json](grammar/mgl-1.grammar.json) and [mgl-1.grammar.schema.json](grammar/mgl-1.grammar.schema.json) (`midigenesis mgl grammar`) |
| [model-reference.md](../../tests/resources/generated/reference/mgl/model-reference.md) | Rules and eight worked examples, each clean under `midigenesis mgl validate --lint`: the quick reference for people, MCP clients and models (`midigenesis mgl examples`) |
| [coverage-matrix.md](../../tests/resources/generated/reference/mgl/coverage-matrix.md) | Every construct with its realization: compiled, validated or recorded (`midigenesis mgl coverage`) |
| [chart.md](chart.md) | MGChart, the song factory's chart format (not MGL): every directive of both dialects and CHART 1 to 3, with syntax, units, precedence and refusal codes |

More detail on section overrides, engine parameters, section tension and cadences:
[full MGL reference](#reference-mgl-reference).

## Grammar bundle

[grammar/](grammar/mgl-1.ebnf) holds the machine-readable grammar bundle: the grammar as EBNF and JSON and its schema.
The diagnostic registry ([diagnostics.json](../../resources/mgl/diagnostics.json), every code with stage, severity,
message template, hint and an example) lives with the other product resources under resources/mgl. Agents and experiment scripts reach the same bundle through the studio CLI, with JSON
in and out and the usual studio exit codes:

```
midigenesis_ws studio mgl grammar --format ebnf|json --json      # byte-identical to the committed files
midigenesis_ws studio mgl diagnostics --list --json               # every registered code
midigenesis_ws studio mgl diagnostics --explain CODE --json       # one code's entry, and whether a fix is offered
midigenesis_ws studio mgl fuzz --mode grammar|uniform|bytes ...   # grammar campaign or the byte fuzzer
midigenesis_ws studio mgl roundtrip --mgl FILE --json             # the five round-trip properties
midigenesis_ws studio mgl validate --mgl FILE [--fixes] --json    # diagnostics, with machine-applicable fixes
midigenesis_ws studio mgl repair --provider mock --info code|locator|hint|fix [--counterexamples] --mgl FILE --json
```

`mgl repair` runs one offline repair turn on the mock provider only; any other provider is refused. With `--counterexamples` it also
sends every problem with its type (the stage of the check), whether it is hard (an error) or soft (a warning or lint finding), its
statement, what was found and what is required, and it lists the statements to keep. The result then names the kept statements that
the repair changed. The song planner has the same block as an option that is off; whether it helps a model is not measured. The MCP server
offers the read-only tool `mgl.grammar` (clients see `mgl_grammar`): the grammar JSON, or the registry entry of one code.

## Where MGL is used

- The studio's MGL editor edits, validates and previews plans.
- The MCP server exposes `mgl.validate`, `mgl.lint`, `mgl.format`, `mgl.registers`, `mgl.grammar` and `mgl.compile_candidate` and
  the transactional edit tools ([API and MCP setup](../mcp/README.md)).
- Model providers receive [model-reference.md](../../tests/resources/generated/reference/mgl/model-reference.md) as the language description.

## Reference: MGL reference

MGL (MidiGenesis Language) is a small, deterministic plan language: a plan states the form, harmony, themes and
tracks of a piece, and the compiler turns it into notes with the product's own engines. Plans are what language
models and the MCP tools exchange with MidiGenesis; they never contain URLs, paths or code.

| Page | Contents | Produced by |
|---|---|---|
| [grammar.md](grammar.md) | Complete text grammar: every keyword (including `BPM`, `CLEAR`, `LOCK`, `TENSION`) and statement form with a validated example | written by hand, checked by `docs.mgl_grammar_complete` |
| [model-reference.md](../../tests/resources/generated/reference/mgl/model-reference.md) | Rules and eight worked examples (the quick reference for people, MCP clients and models) | `midigenesis mgl examples` |
| [coverage-matrix.md](../../tests/resources/generated/reference/mgl/coverage-matrix.md) | Every construct with its realization (compiled, validated or recorded) | `midigenesis mgl coverage` |
| [mgl-1.schema.json](mgl-1.schema.json) | JSON Schema of the JSON form of MGL 1 | `midigenesis mgl schema` |

The last three pages are generated; the documentation checker regenerates them with the built tool and fails when a
committed copy is stale. MGL 1 has <!--count:mgl-constructs-->162 constructs (aliases not counted).

model-reference.md is the short quick reference. It is regenerated from the product, so it is not edited by hand; it states
the rules for `BPM`, `TENSION`, harmony `LOCK` and patch `CLEAR` in one line each. The MCP guide
`midigenesis://guide/mgl/v1` and plan prompt versions 4 and 7 carry the same text. Plan prompt versions 1 to 3, 5 and 6
keep an older text with the same rules, whose examples have known lint warnings, so that old requests can be rebuilt byte
for byte.
[grammar.md](grammar.md#keyword-index) lists every keyword with its full grammar.

### Commands

The file options of these commands (`--out`, `--project`, `--source-map`, `--out-plan`, `--out-project`) replace an existing
file without asking. A command refuses an output that is a file it reads, and two outputs that are one file (exit 2, nothing
written; MG-4755). Three commands may edit in place: `patch` and `fill` over the plan and the project they read, and
`compile` over its base song (`--project` naming the `--base` file). A note then names the backup of the project (`.bak`).
`patch` and `fill` keep the plan that they replace, too, for example as `song.mgl.bak`, and name it (MG-5326). They write the changed plan in
the standard form, without your comments; the backup still has them. There is one backup of each file: the next change replaces
it, so copy a plan with comments that you want to keep. If the text of the plan stays the same, its backup stays, too.
`compile`, `import`, `patch` and `fill` write their files together: if one cannot be written, all stay as they were (MG-4759).

`mgl patch` and `mgl fill` save the plan and the project together. If one of them can't be saved, both files are as before, unless the
message says which one is new. If the program is stopped between the two (a power cut, a closed window), a file with the rest of the
save lies beside the project: for `song.mgproj` that is `.song.mgproj.unfinished-save`. The next `mgl patch` or `mgl fill` with the
same two files then finishes the save and says so; `mgl revision` and `--dry-run` work with the finished state and write nothing. A
file that you changed in the meantime is never overwritten; the project of the stopped save is then kept as `song.stopped-save.mgproj`
(or `song.stopped-save-2.mgproj` and so on). As long as one of the files can't be read, these commands stop and change nothing. The
plan can't be the project, its `.bak` or that file, and the project can't be the plan's `.bak`. After a failed save older `.bak` files are as before, too.

**Before you delete `.song.mgproj.unfinished-save`:** it holds the rest of a stopped save. If you delete it before the next `mgl patch`
or `mgl fill` has finished that save, what the save changed in the project can be lost, and the plan and the project may not belong
together any more. Never delete it while a save is running. It holds a whole copy of the song, so delete it, too, when you don't need
the song any more.

```text
midigenesis mgl validate PLAN [--lint] [--json] [--value-ranges] [--brief BRIEF.json]
    --value-ranges lists numbers of the plan that can be changed without changing a note
    validate and compile print 'flag:' lines for a song without notes and the like; no flag is no proof of a good song
midigenesis mgl format PLAN [--json] [--out FILE] [--check]
midigenesis mgl diff A B
    compares the canonical forms of two plans: 'same' (0) or the changed lines (5); layout and comments do not count
midigenesis mgl compile PLAN --out FILE.mid [--seed N] [--project FILE.mgproj] [--base FILE.mgproj] [--source-map FILE.json]
    [--engine-mode default|boundary-aware] [--follow-chords] [--drum-feel PERCENT] [--song-theme] [--sound-rules 1|2|3]
    [--guard-pad-bass | --no-guard-pad-bass] [--one-note-riff ROLE[,ROLE]]
    --out names the MIDI file to write. --project also saves the song as a project; --base compiles over a saved song and
    keeps its locks
    --seed chooses one of the possible results (default 1); the same plan, options and seed give the same notes
    --source-map writes which line of the plan each note came from
    --engine-mode boundary-aware ends each section of a lead track on a held closing tone; default leaves the line as the
    engine wrote it
    --follow-chords moves the strong-beat notes of a lead engine to the chord; without it the engine plays as before
    --guard-pad-bass repairs a pad or bass line that stays on one pitch or one held note. It is on for a new song;
    with --base the setting of the base holds. --one-note-riff names the roles whose one-note line is intended
    --no-guard-pad-bass keeps the notes as the engine wrote them
    [--seed-keys name|position] --seed-keys position keeps the notes when a part is renamed, not when parts are added
    in front, removed or moved (default name)
    --sound-rules 1 gives the notes of earlier builds: an arpeggio without a chord plays a major third in a minor key too;
    --sound-rules 3 lets TENSION change no loudness in a section with an ENERGY (default 2)
    --song-theme draws every section of a lead track from one stream for the song and prints its phrase structure
    --drum-feel (0..100, default 0) moves each drum a little and changes its loudness, by its place in the bar;
    the same seed gives the same feel. Its values are a convention, not measured
midigenesis mgl inspect PLAN [--base FILE.mgproj]
midigenesis mgl revision PLAN PROJECT.mgproj
midigenesis mgl patch PLAN PROJECT.mgproj PATCH.json (--dry-run | --out-plan FILE --out-project FILE.mgproj)
midigenesis mgl decompile FILE.mid|FILE.mgproj [--notes] [--overlap-lanes] [--out FILE] [--json]
    same-pitch overlaps stay on their track (the earlier note is shortened, counted); --overlap-lanes moves
    them to <track>_overlap tracks instead (MG-665)
midigenesis mgl import FILE.abc|FILE.json [--format abc|json] [--out PLAN] [--project FILE.mgproj]
midigenesis mgl schema [--out FILE]
midigenesis mgl examples [--out FILE]
midigenesis mgl coverage [--out FILE]
midigenesis mgl grammar [--json | --schema] [--out FILE]
midigenesis mgl fuzz [--seed N] [--iterations N] PLAN...
midigenesis mgl registers PLAN [--seeds N[,N[,N]]] [--json] [--out FILE]
midigenesis mgl contrast PLAN [--seed N] [--json]
    lists, for each pair of neighbouring sections, what each track plays; a report, never a score
midigenesis mgl effects PLAN [--seed N] [--sound-rules 1|2|3] [--json]
    compiles PLAN without each ENERGY, TENSION, VOICING, CADENCE, PARAM and so on, and says what it changes in the notes
midigenesis mgl spec SPEC.json [--plan PLAN] [--prompt plan] [--prompt-version 1|2] [--json]
midigenesis mgl spec --prompt spec --brief TEXT [--json]
    checks a song spec (form, harmony, parts, engine limits) and a plan against it, or prints the prompt texts; sends nothing
    --prompt-version 2: the prompt and the check allow FOLLOW HARMONY, VARIATION, DEVELOPMENT and ENERGY a TO b (default 1)
midigenesis mgl phrase-ends PLAN [--json]
    says for each planned phrase end whether a long note and a harmonic arrival meet it; a report, never a score
midigenesis mgl transitions PLAN|FOLDER... [--json] [--out FILE]
    says which section changes of each plan carry a transition; information only
midigenesis mgl fill PLAN PROJECT.mgproj --track T --before SECTION --seed N [--bars 1..4] [--strategy S]
    (--dry-run | --out-plan FILE --out-project FILE.mgproj)
    the fill goes into the project only; the plan file stays the plan without it
midigenesis mgl fix-preview PLAN [--problem N] [--bars A..B] [--base FILE.mgproj] [--seed N] [--json]
    shows what an offered fix would change (lines, metre, locked music, notes) and writes nothing;
    N counts the problems as validate lists them (default: the first with a fix); 0 = safe to apply, 5 = not
midigenesis mgl scaffold --template ID [--key KEY] [--out FILE]
```

**The length with `--base`.** The sections of the plan set the length of the song, not those of the base: a `PATCH` after the last bar of the
plan is refused (`mgl.patch.beyond_song`), even when the base has that bar.

Each command takes the options of its own lines. Any other option is refused (exit 2) and nothing is written:
`mgl compile --dry-run` and `mgl compile --lint` replace no file. Only `patch` and `fill` have a practice run (`--dry-run`).

**The pad and bass guard.** `mgl compile` of a new song repairs a pad or bass line of an engine that stays on one pitch for more
than four bars, and prints one line for each repair. Engines made for long held notes, such as `bass_pedal`, are left alone.
`THEME`, `PATCH` and locked notes are not changed. So a plan that was compiled
before 21 December 2026 can give other notes now, with the same seed. In detail:

- `--no-guard-pad-bass` keeps the notes as the engine wrote them.
- `--guard-pad-bass` switches the guard on together with `--base`; without it the setting stored in the base song counts.
- `--one-note-riff ROLE,...` leaves the named parts alone, for a riff that is meant to stay on one note. Write the roles in
  small letters: `--one-note-riff bass`.

`mgl diff A B` (MG-2341) compares the canonical forms of two plans: it prints `same: A B` (exit 0) when only layout, spacing,
comments or line endings differ, and otherwise the changed lines (`- ` only in A, `+ ` only in B) and `differ: N removed, M added` (exit 5).

`mgl validate` and `mgl compile` (MG-2238) print the text that caused a problem beside its line and column, for example
`7:15 "pianno": error mgl.arr.unknown_instrument: ...`. `validate --lint --json` gives the same text as `quote`; the plain
`validate --json` result has no `quote`, because it equals the result of the MCP tool `mgl.validate`.

`mgl validate --brief` also compares the key, tempo and metre (MG-1966) and the length (MG-1978) of the plan with what the
brief states. A length outside the tolerance is a warning; the exit code stays the same.

A brief file can also say which chords it wants (MG-2269): `"progression": ["i", "VI", "III", "VII"]`, one roman numeral for each bar
from bar 1, at most 64. `mgl validate --brief` reads them in the key that the brief's text names and compares them once with the
first chord of each bar of the plan. Each bar with another chord gets a note, for example `bar 4: the brief asks for A (VII), the plan
has E`. Only the root and the kind of triad count, so `G/B` and `Gmaj7` both match `G`. The exit code stays the same. The chords are
only compared: no song is made from them, and they are not sent to an AI model.

`mgl fix-preview` (MG-2708) shows what an offered fix would do and writes nothing: the changed lines, the metre, whether locked music
stays, the notes before and after, and the problems that are left. `N` counts the problems as `mgl validate` lists them; without it
the first problem with a fix is taken. The notes before come from the song given with `--base`, else from the plan when it can be
played. `--bars 3..4` lists only the notes of these bars and counts the changes outside them. Exit 0 means safe to apply. Exit 5
means that no fix is offered or that it is not safe: the problem stays, an error appears that was not reported before, the metre
changes, or locked music changes. "Preview fix" in the plan editor shows the same text over the open song.

`mgl grammar` (MG-724) prints the complete generated MGL 1 text grammar: ISO 14977 EBNF by default, the JSON grammar
(`midigenesis.mgl.grammar.v1`) with `--json` and its JSON Schema with `--schema`. The committed copies are
[grammar/mgl-1.ebnf](grammar/mgl-1.ebnf), [grammar/mgl-1.grammar.json](grammar/mgl-1.grammar.json) and
[grammar/mgl-1.grammar.schema.json](grammar/mgl-1.grammar.schema.json); each production lists the diagnostic codes it
can raise and the semantic and lint codes that can follow (described on this page).

Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation or refusal, 6 generation or export. An `mgl compile` that ends without writing says
"no file was written", and that a file already under the `--out` name is the older one (MG-4570).

`validate --lint` (MG-619) also runs the plan lint before any compile: role gate ranges and engine register minimums
against REGISTERs, one sustained harmony part per band per section, theme length against the harmony loop and the
section, bar sums and bar-line crossings, theme strong beats against the plan's chords, duplicate names and the MIDI
channel budget. It also compiles the plan once with seed 1 and names each `CADENCE` that no track realises
(`lint.harmony.cadence_not_realised`, MG-4837). Each finding prints its rule id, severity, line and a fix hint; each problem is listed once (MG-1723), and the run
ends with one line `lint PLAN errors=E warnings=W notes=N` counting the validation and lint lines above it; `--json`
prints the structured report. Its `ok` covers both the lint and the check of the plan: it is false for every plan that `mgl validate`
refuses, and each error of that check stands in `findings` too (MG-5331).
Lint errors exit 5, warnings alone exit 0, and lint never changes the plan. Rules and severities:
`specs/619-mg-619-mgl-plan-lint/contracts/lint.md`.

`validate` and `compile` (MG-1982) print a line `flag: CODE: message` for a valid plan whose song has no notes
(`song.no_notes`), has a section without notes (`song.empty_section`) or repeats one pitch class on every pitched track
(`song.one_pitch_class`). Such a song is kept and the exit code stays 0, but it does not count as a success.
`song.pitched_drum_on_bass` is a hint: a tuned drum sounds on the bass note or one of its harmonics. No flag is no proof of a
good song. `validate --value-ranges` lists numbers of the plan whose neighbours give the same notes, so a change has no effect.
It also moves each track's `REGISTER` by every semitone from -6 to +6, and its last line, `not tried:`, names the settings
it never tries.

`import` (MG-1600) turns an ABC notation tune or a JSON note list (`mg.theory.notes/1`) into a plan of exact notes, checks and
compiles it like any other plan and writes the plan (`--out`, else standard output) and the song (`--project`). A value
MGL refuses is refused with the MGL code and the place in the input, and nothing is written. The ABC notation it reads,
leaves out (counted in a note) and refuses: `specs/1600-mg-1600-song-import-musician-create-cap-0220/contracts/import.md`.
An ABC tune ends at the first empty line after `K:`; text after it is left out with a note naming its first line, and a
second `X:` is refused (MG-4063, `specs/4063-mg-4063-abc-text-after-tune/contracts/abc-tune-end.md`).
A `V:` clef that sounds an octave away (`treble-8`, `clef=treble-8`, `bass+8`) is refused in both spellings with its
line; a refused header value names its line (ABC) or its place (`/meter` in a note list); a file above 1 MiB is refused
from its size before it is read (MG-4064, `specs/4064-mg-4064-abc-voice-clef-octave/contracts/abc-clef-header-size.md`).

`registers` (MG-638) plans registers for the whole mix: it suggests a REGISTER band per pitched engine track (bass
low, harmony in the middle, melody above, a high layer above the melody; one sustained harmony part per band among
parts that play together), flags overlapping parts with their colliding notes, and measures
`arrangement.register_collisions` by compiling the plan and each candidate layout over the seeds (default 1,2,3). A
changed layout is suggested only when its mean collision rate is strictly lower; otherwise the plan is kept. `--out`
writes the proposed plan to that file and replaces a file that is already there (only the input path is refused, with
`registers.same_path`); the plan itself is never
changed. The MCP tool `mgl.registers` returns the same report and proposed text, and the studio offers octave moves
for the song on screen under Tools > Register planner. Contract:
`specs/638-mg-638-whole-mix-register-planner/contracts/register-planner.md`.

### A plan from start to finish

The sample plan [morning_canon.mgl](../../examples/morning_canon.mgl) (written for this repository) is used below; the
documentation checker runs these commands in a scratch folder that holds a copy of `examples/`.

```console mg-verify
# Validate, then confirm the plan is already in canonical form.
$ midigenesis mgl validate examples/morning_canon.mgl
ok examples/morning_canon.mgl warnings=0 notes=0
$ midigenesis mgl format examples/morning_canon.mgl --check
canonical examples/morning_canon.mgl
# Compile with a seed; also write a project that remembers the plan.
$ midigenesis mgl compile examples/morning_canon.mgl --seed 303 --out canon.mid --project canon.mgproj
wrote canon.mid tracks=4 notes=144 bars=8 seed=303
# The revision identifies the plan and project pair that a patch must be based on.
$ midigenesis mgl revision examples/morning_canon.mgl canon.mgproj
r1-...
```

`inspect` previews what a compile would change, as JSON, without writing anything. `decompile` goes the other way:
it writes a plan that reproduces an existing MIDI file or project exactly (recorded engine notes are kept, not
re-run) and lists what the plan cannot carry:

```console mg-verify
$ midigenesis mgl compile examples/morning_canon.mgl --seed 303 --out canon.mid
wrote canon.mid ...
$ midigenesis mgl decompile canon.mid --out back.mgl
canon.mid: /tracks/0/engine: note mgl.decompile.engine: 4 recorded engine(s) are not re-run; their notes are kept exactly ...
$ midigenesis mgl validate back.mgl
ok back.mgl ...
```

A project written by `mgl compile --project` (or `mgl import --project`) also keeps the plan it comes from. As long as
the song has not been changed since, `decompile` returns that plan, with its engines, themes and harmonies, and
compiling it with the same seed gives the same file. If the song was compiled with `--no-guard-pad-bass`, give that option
again. `--notes` asks for the exact-note plan instead. A changed song, or one compiled with `--follow-chords`,
`--drum-feel`, `--engine-mode`, `--song-theme` or `--base` (a plan does not keep these options), gives the exact-note
plan, with the note `mgl.decompile.plan_not_used`. So does a song in which `--sound-rules 1` or `3` changed something.

Same-pitch notes that overlap on one track stay on that track (MG-3764): a note is shortened to end where the next
note of that pitch starts (`mgl.decompile.overlap_trimmed`), and a note that starts together with another of the same
pitch is left out (`mgl.decompile.overlap_merged`). `--overlap-lanes` keeps them all on separate `<track>_overlap`
tracks instead, as before.

A file that is not a plan is refused with a located diagnostic and a non-zero exit code (5 here; see the exit codes
above):

```console mg-verify
$ midigenesis mgl validate examples/README.md
examples/README.md: 1:1 "#": error mgl.lex.unexpected_char: unexpected character '#' ...
[exit 5]
```

### Section overrides and per-section themes

Inside a TRACK, `IN <SECTION> { ... }` changes the track for one section: `ENGINE`, `THEME`, `DENSITY`, `PARAM`,
`VARIATION` (moves a share of the engine notes to neighbouring chord tones; on drums it varies the loudness), `MUTE`, `CC` (a
controller value or a line from one value to another, such as `CC 74 = 20 TO 110`) and `ANCHOR` (see
[Anchor notes](#anchor-notes-mg-3812)). `THEME <name>` (MG-617) names a THEME or PHRASE, so one instrument can carry
both its verse and its chorus melody:

```text
TRACK VOX { ROLE LEAD; THEME VERSE_TUNE; IN CHORUS { THEME CHORUS_TUNE } }
TRACK KEYS { ENGINE gv_ghost_variation; ROLE PIANO; REGISTER F2..F4; IN OUTRO { THEME VERSE_TUNE } }
```

The section's theme is tiled from the section start and its notes are tagged with the theme name. An override THEME
replaces the track's ENGINE in that section; an override that sets both ENGINE and THEME uses the engine and the
compiler warns that the theme has no effect (`mgl.compile.no_effect`, MG-1401). An unknown name is `mgl.sem.unknown_reference`.
The formatter writes override items in the order ENGINE, THEME, DENSITY, PARAM, VARIATION, MUTE; the JSON form uses
`"theme"` in `tracks[*].overrides[*]`. Editing a theme with the `replace_motif` transaction re-tiles every section
that plays it, including override sections.

Melody metrics (MG-617) read the whole melody: every Lead-role track merged (top note per onset), or, when a song has
no Lead-role track, every non-bass track that plays a theme, or as a last resort the highest track. `analyze` reports
the choice as `melodySource` and says "no Lead-role track" when there is none.

### Themes in another meter (MG-1400)

`THEME HOOK { METER 4/4; MOTIF C5 D5 E5 F5; RHYTHM 1/4 1/4 1/4 1/4 }` says that the theme is written in 4/4. In a 3/4
section each written bar is regrouped into one 3/4 bar, here 1/4 1/4 1/8 1/8, so the theme starts on beat 1 in every
statement. Without `METER` the theme keeps its durations and runs across the bar lines, as before.

### One meter at a time (MG-2120)

Polymeter, where tracks play in different meters at the same time, is a known limit: one meter applies to all tracks at
a time, and neither MGL nor the MIDI export can write tracks in different meters at once. A theme with its own `METER`
is regrouped into the section's meter (above). `midigenesis midi-export` and `studio export` print this as the
`polymeter` notice, beside `midi_no_timbre` (a MIDI file holds notes and controllers but no sound).

### Genre (MG-1396)

`GENRE POP` at the top level says which genre the plan is meant to be; use an id from `midigenesis presets`. An unknown
id is `mgl.sem.unknown_genre`. A track that states no `ENGINE`, `THEME` or `PATCH` takes the engine that the preset has for its role, and
a track without `INSTRUMENT` or `PROGRAM` the preset's instrument; the note `mgl.compile.genre_default` names each one (MG-3763). What
the plan states itself stays as it is. A project saved by `mgl compile --project` keeps the genre, and
`midigenesis analyze song.mgproj --brief brief.json` reports the stated genre, the genre the brief asks for and whether
they match. `GENRE` is not a reserved word.

`STYLE LOFI` (MG-1959) states a free style word (1 to 32 letters, digits or underscores; a longer word is
`mgl.sem.bad_style`). It changes no note; a compiled song keeps it as `mgl.style`. `STYLE` is not a reserved word.
`midigenesis mgl validate PLAN --brief brief.json` reads the brief's genre as `analyze --brief` does and compares
`GENRE` and `STYLE` with it: a value matches when it equals the whole genre text or one of its words (lower case;
spaces, hyphens and underscores separate words), and when the brief names a preset, `GENRE` must be that preset id. A
contradiction is `mgl.sem.brief_genre_mismatch` or `mgl.sem.brief_style_mismatch` (exit 5); a brief without a genre
gives the note `mgl.sem.brief_no_genre`, a plan with neither field the note `mgl.sem.brief_unstated`, and a brief that
cannot be read exits 3.

### Tuning (MG-1424)

`TUNING EDO19 0 189.474 378.947 505.263 694.737 884.211 1073.684` names a tuning and gives the cents of each degree of the
scale above the tonic (or 12 values, one for each semitone). The score keeps its usual keys. The exported MIDI file plays the
tuning: each part gets its own channels, and before each note its channel is bent by the difference to the usual pitch, within
1 cent. No bends have to be drawn by hand, and the part's own bends are added. The drum part is not tuned.

- The first value is 0, the values rise, stay below 1200 and are at most 200 cents from the usual place of their degree. A name
  or list that breaks a rule is refused where it stands (`mgl.sem.bad_tuning_name`, `mgl.sem.tuning_length`, `mgl.sem.tuning_value`).
- A note outside the scale lies in proportion between its two neighbours (warning `mgl.compile.tuning_between`).
- The parts together may need at most 15 melodic channels (`mgl.compile.tuning_channels`). Two notes of one part that sound together
  with different bends need two channels.
- The synthesizer must follow pitch bend with the usual range of 2 semitones, which the file also sets. The built-in sound plays
  the usual semitones (note `mgl.compile.tuning_export_only`).

A plan without `TUNING` exports the same bytes as before.

A plan compiled over a song (MG-4818):

- Without `TUNING` the song keeps its tuning, and the note `mgl.compile.tuning_kept` says so. For the usual semitones write
  `TUNING EQUAL 0 100 200 300 400 500 600 700 800 900 1000 1100`.
- While pitched music is locked (a track, notes, a section or a region lock on notes), another tuning is refused, because every
  note would sound at another pitch. In a song with a tuning this includes another `KEY`. Drums and chord names are not tuned.

### Anchor notes (MG-3812)

`IN CHORUS { ANCHOR G4 AT BAR 1 LENGTH 1/4; ANCHOR D5 AT BAR 3 BEAT 5/2 LENGTH 1/8 VELOCITY 110 }` in a track fixes notes of that
section. A melody is made around them: every anchor keeps its time, length and pitch, and the other notes follow the key and the
chords, stay in the range of the track (`REGISTER`, or that of its instrument) and take steps of at most 7 semitones, or `MAX_LEAP`.

- Bar 1 is the first bar of the section. A block holds 1 to 64 anchors. The velocity is 96 unless it is written.
- In that section the melody replaces the `ENGINE` or `THEME` of the track. `DENSITY`, `VARIATION`, `TENSION` and `CADENCE` do not
  change it; `ENERGY`, `VELOCITY`, bar levels and `ENDING FADE` change only its loudness.
- An anchor outside the section or the range is refused at its line (`mgl.sem.range`), as is one that overlaps another or shares its
  block with `ENGINE`, `THEME`, `PARAM`, `DENSITY`, `VARIATION` or `MUTE` (`mgl.sem.contradiction`). Anchors too far apart for the
  leap limit are refused when the plan is compiled (`mgl.compile.engine_failed`).
- `ANCHOR` is not a reserved word. A plan without anchors keeps its notes.

### More than 15 melodic tracks (MG-3546)

A MIDI file has 16 channels, and channel 10 is for drums. A plan with more than 15 melodic tracks is therefore refused
(`mgl.arr.too_many_tracks`), because one synthesizer could not give each track its own sound. In a DAW each track has its
own instrument, so the channel does not matter there. `CHANNELS REPEAT` above the tracks says that the file is for a DAW:
the free channels are used first, then the other tracks take channels 1 to 9 and 11 to 16 again in turn, and one warning
`mgl.arr.channel_conflict` says so. A written `CHANNEL` stays. The section plan of `midigenesis song-from-source` accepts
`"channels": "repeat"` for the same purpose. `CHANNELS` is not a reserved word.

### Pressure and MPE (MG-1393)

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

The FluidSynth sound (with an approved SoundFont) plays channel and key pressure on the channel of their track, so a
swell is heard as the SoundFont maps it; a FluidSynth library without the two pressure calls is refused by name. The
built-in sketch sound plays the notes with the sound of each track and no controller, bend or pressure.

### Engine parameters (MG-621)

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
  `mgl.compile.density_strong_beats`. When a cell's own `DENSITY` (or the `ARRANGE ENERGY` thinning) leaves an ENGINE cell
  without any note, the note `mgl.compile.setting_silences` names the track, the section and the setting; `DENSITY 0` is
  named by `mgl validate` as well. A muted, rested or unplayed section, or one where a `PATCH` adds notes to the track, is not
  named.
- `ARTICULATION STACCATO`, `LEGATO`, `ACCENT`, `TENUTO` and `MARCATO` in a `PATCH` are marks for the score (MusicXML) and for
  instruments with key switches (`midi-export --articulations`). They don't change length or velocity, and the first one in a
  plan gives the note `mgl.compile.mark_only`. For a short note write a shorter `LENGTH`, for an accent a higher `VELOCITY`.

### Section tension and cadences

- `TENSION t` on a section shapes its ENGINE notes. 0.5 is neutral; a section without `TENSION` plays the same notes as
  `TENSION 0.5`. Above 0.5 the notes get louder (up to +15 % velocity) and a seeded share of them (up to half) moves by
  a step to tones outside the chord and the tonic triad; below 0.5 they get softer (down to -15 %) and the share moves
  to chord tones of the tonic triad. Drums change only in loudness; bass notes on a chord change stay out of these steps.
  It also changes how many notes there are and how high they lie, on every part except drums. Above 0.5 some longer notes
  are split in two and some notes go up an octave. Below 0.5 some notes off the strong beats are left out and some notes go
  down an octave. The octave moves stay inside the range of the track and can also move a bass note on a chord change.
  Higher planned tension gives a higher measured tonal tension proxy (`tension.curve_correlation`, MG-262).
  The song-engine path (the compose request built from an MGL plan, and AI or planner plans whose sections give a
  `tension`) carries the value as the section's declared tension, and `composeSong` applies the first part of the rule
  (loudness and steps) to the engine notes of that section, but it does not split, leave out or move notes by an octave (the
  recurring song theme is not changed); a section without one plays as before.
- `CADENCE` on a harmony shapes the cadence chord: the melody (LEAD, WINDS, BRASS) ends on the tonic (HALF: the
  dominant's root or fifth) and holds it to the chord's end, stepping in from the leading tone or scale degree 2 for
  AUTHENTIC and DECEPTIVE; the bass plays the chord roots; chord and pad parts put the target on top and the root at the
  bottom of the cadence chord's attack.
- `midigenesis mgl effects PLAN [--seed N] [--json]` (MG-3833) shows what each direction of a plan changes in the notes. It compiles the
  plan without that one direction and compares: how many notes change, and whether their starts, pitches, lengths, loudness or
  controllers do. A direction that changes nothing is named with the warning `mgl.compile.no_effect`. The report also reads the energy
  at both ends of an `ENERGY a TO b` from the loudness, and the chords of each `CADENCE` from the notes that sound there. It changes
  no file, and compiling gives the same messages as before.
- `--sound-rules 3` (for `mgl compile` and `mgl effects`; the default stays 2): in a section with an `ENERGY`, `TENSION` changes pitches
  and density but not loudness, so the two can be set apart. A song in which this changed a note has the mark `mgl.sound_rules` = `3`.
- `midigenesis mgl spec SPEC.json [--plan PLAN]` (MG-3790) checks a song spec before a plan is written: a small JSON file with form,
  harmony loops, parts, engines and registers ([contract](../../specs/3790-mg-3790-engine-register-plan-rules/contracts/song-spec.md)). Each
  finding names the rule, the place, what was found and what is required, with the measured limits of the engines. With `--plan` the
  plan is checked against the spec, one rule for each of the 7 plan rules. `--prompt spec --brief TEXT` and `--prompt plan` print the
  texts that ask a model for a spec and for the plan of a checked spec; the command sends nothing itself. `--prompt-version 2`
  (MG-3950, default 1) goes with `--prompt plan` or `--plan`: that text and its check allow the directions that change the notes
  (`FOLLOW HARMONY` on a theme track, `VARIATION`, `DEVELOPMENT`, `ENERGY a TO b`); version 1 forbids them.
- Themes, phrases and PATCH notes are never changed by either. [grammar.md](grammar.md#section) and
  [grammar.md](grammar.md#harmony) give the exact rules.

### Where MGL is used

- The studio's MGL editor (MG-162) edits, validates and previews plans.
- The MCP server exposes `mgl.validate`, `mgl.lint`, `mgl.format`, `mgl.registers`, `mgl.grammar` and `mgl.compile_candidate` and the transactional edit tools ([API and MCP setup](../mcp/README.md#api-and-mcp-setup)).
- Model providers receive [model-reference.md](../../tests/resources/generated/reference/mgl/model-reference.md) as the language description.
- Locks are respected: `PATCH` and compile never change locked tracks, chords or notes.
