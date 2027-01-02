# Command-line reference

What this is: the reference for the three MidiGenesis command lines (`midigenesis`, `midigenesis_ws` and the studio
commands).
How to run it: build the Release preset, then run the programs from `build/windows-msvc/Release`; the commands below
work offline, except the few named here.

MidiGenesis has three command lines. By themselves they make no network connection and contact no model.
`midigenesis` never sends anything to a model. `midigenesis_ws` sends something only with these commands, and only after
you agreed:

- `factory run`, `factory rerun` and `factory interleave` with a Claude Code arm. They start the Claude Code program on
  this computer, and that program sends the song request to Anthropic. You approve the plan first with
  `factory consent`. With `--auto-usage` they also ask Claude Code for its usage report, before each send, and
  after it when the reply does not say.
- `studio critique s5a`, and `studio critique run --provider local:qwen`. `s5a` sends the whole song plan, `run` sends
  its findings with the real track names, to a model server on this computer (a loopback address). Your consent must have been recorded in the studio first.

| Program | What it is for |
|---|---|
| `midigenesis` | Compose, check, analyse, render and export single songs (`.mid`, `.mgproj`, MGL, JSON files). Qt-free. |
| `midigenesis_ws` | Work with song workspace folders through the same workspace service, project lock and command format as the studio. |
| `studio` command family | One deterministic JSON interface to a song workspace for scripts: `midigenesis_ws studio ...` or `midigenesis_studio_core studio ...`. |

The MCP servers `midigenesis_mcp` and `midigenesis_ws_mcp` are described in the [MCP page](../mcp/README.md).

Every command, MCP tool, studio action, schema id, matcher mode, sidecar, binding and trace format is listed with its
owning MG id, spec folder and support state (supported, read-only or unsupported, with a reason) in the generated
[interface index](../../tests/resources/generated/reference/interfaces/interface-index.json) (MG-3694). CTest
`governance.interface_index` fails when it is out of date; regenerate it with `cmake/regen_generated.cmake`.

## Giving an option twice (MG-1646)

Every command of the three command lines refuses a line that gives the same option twice, flags included and even with
the same value: it exits 2, names the option and the command, and runs nothing. `--brief` and `--prompt` follow the same
rule. Only these options are repeatable, and every value is used:

- the studio commands: every option whose parameter in the command's catalogue (`studio <command> --help --json`) is a
  list, for example `part add --section`, `song create --accept-plan-value`, `range gate --set`, and `lab rank
  --compile-seed` (one seed per candidate);
- `midigenesis_ws library rebuild|resolve --root DIR` (one folder each time);
- `midigenesis factory record event --file FILE` (one attached file each time);
- `midigenesis factory parity`: `--catalogue` starts a group, and `--status`, `--profile`, `--overrides`, `--reason-map`
  and `--prints` belong to the group they follow.

## Importing a plan with no sections (MG-1830)

`midigenesis_ws import PLAN.mgl --into DIR` refuses a plan that has no `SECTION` line (only its header lines), because it
would make an empty song: it exits 5 with `ws.import.plan` and the sentence "the plan has no sections and was not imported
(mgl.compile.no_sections): add at least one SECTION line". The refusal comes before anything else is read or written:
an absent `DIR` is not created, an existing empty one stays empty and a `--journal` beside it is not read. Plans with
sections import as before. Test: `backlog.cap_0326.ac01_refuse_header_only_plan`.

## Asking for help (MG-4144)

Except in the three cases below, `--help`, or `-h`, anywhere in a line prints the help of that command and does nothing else:
no file is read or written, no song is opened, no run starts or stops, nothing is sent. So you can add it to a finished line to look something up. It ends
with exit 0. This holds for `midigenesis`, `midigenesis_ws`, the studio commands, the studio window, the MCP servers,
`midigenesis_visualhost`, `mg_ledger`, `mg_evidence` and `mg_repo_check`. Three limits:

- `-h` directly after an option that takes a value is that value; `--help` never is.
- An unknown command with `--help` stays a wrong call (exit 2).
- `mg_job_run` and `mg_evidence op` start another program's line; `--help` in that line belongs to the other program.

Before, some commands ended with exit 2 when they printed their help: `adherence`, `envelope`, `experiment`, `factory`
with a verb, `judge`, `lanes`, `lifecycle`, `listen`, `memory`, `mgl`, `nollm`, `recipes`, `revisions`, `seam-preview`,
`target` and `tension-rank`; `review-stdio` ended with 1. A script that relied on this needs a change. `lifecycle cancel DIR --help` cancelled the
run, and `lifecycle run ... --help` started one.

`lifecycle` now refuses an option that the verb doesn't have, an option without its value and a repeated option (exit 2).

`occurrences join`, `occurrences lock-check`, `chart lint --json` and `chart check --json` print their JSON in one line of
at most 4096 bytes. A longer result is printed indented, over several lines. A file written with `--out` always has one line.

## Read-only song measures (MG-1647, MG-1648, MG-1649, MG-3831)

Four studio commands describe a song's notes and change nothing (`--project DIR [--branch B]` or `--input SONG.mid`):

- `studio melody expectancy [--track N]`: the MG-225 expectancy of every melody note (the highest note at each start of
  the lead track, or of track N). Each note lists exactly the inputs the model reads (`pitch_before_previous`,
  `previous_pitch`, `pitch`; an absent one is null), the four parts of the score and the total. Loudness, length,
  instrument, channel and other tracks are not inputs, so changing them leaves the output unchanged. A model estimate,
  not a perceptual measurement.
- `studio melody motifs [--track N]`: literal repeats (same pitches and timing) of 4 to 8 melody notes in each pitched
  part, tagged or not. A figure played three or more times back to back is listed under `ostinatos` and never as a motif.
- `studio melody recurrence`: where the recorded themes and the hook come back, read from the notes; a tag is named but
  never counted. A return in another place of the scale or moved by any number of semitones counts, and so does one at
  half or double speed. The hook is the one marked with `studio edit hook`, else the theme with "hook" in its name, else
  the first theme. A song without themes, for example an imported file, is `repeated`, `not_repeated` or (fewer than ten
  notes in every part) `unknown`. The metrics that feed scores do not change.
- `studio song dead-sections`: whole bars where no unmuted part sounds, as advisory `song.dead_section` findings in the
  shared findings form. A lead rest while the band plays is not dead.

A track that does not exist or has no pitched notes is refused with exit 2 (`studio.usage.track`); an unknown request
parameter with exit 2 (`studio.usage.params`).

## Reports that check themselves (MG-3039, MG-2992, MG-3048)

Three read-only studio commands compare their own report with the song before they print it. A report that does not match is not shown
(`studio.report.false`, exit 5).

- `studio song completeness [--branch B]`: every part and section of the song's plan. Each has notes, rests because the plan says so, or
  is a gap with its reason (the section, the part or the notes are missing, or the part is muted). A song without a plan says so.
- `studio song sections [--branch B]`: every section with its label and the bar where the notes really change. A section start at which
  nothing changes within one bar has the boundary "unknown". Changes at which no section starts are listed too.
- `studio song lineage --track N --bars FROM-TO [--revision ID]`: every version that changed these bars of this track, oldest first, with
  who made it and how, and the references declared for the song. `history` is "closed" when every earlier version could be read, else
  "open" with the version that could not. `authors` names every assistant role that changed the phrase, once each in the order it first
  did, and says whether a person, an import or the system changed it (MG-1628). `--notes` adds `note_origins`: for every note the version that last wrote it and, when it was
  accepted from an assistant's candidate, that candidate and whether the note was changed since (MG-2802). `studio export --phrase N:FROM-TO` (MIDI, MusicXML, package) writes the same record beside the
  song as `song.phrase_lineage.json`.

## What no longer fits (MG-3050)

`studio proposals check` says for every waiting proposal whether it still fits the current song: "current", "fits", "stale", "conflict",
"locked" or "unknown", with the reason. It decides and stores nothing. A proposal that fits can be accepted with
`studio proposals accept ID --base OLDER --merge-stale`; all the others are refused by it with the shown code. A tempo change of the
song alone never makes a proposal stale. When the song and the proposal both changed the tempo, to different values, that is a
"conflict": the message shows both tempos with the place of every change. To keep the song's tempo, accept the proposal on the newest
version (`--base` with the id of the head, without `--merge-stale`); to take the proposal's, accept it the same way and then change the
song's tempo to it. After an accept on a newer version than the proposal was made on, `stale_check.status` in the answer is `skipped`: the
check for changes around the proposal and for clashes did not run, and `note` names the options that run it. A merge report lists under
`stale_parts` the parts that would sound over other chords, another key or another metre than in the version their notes come from. This
is a warning: the merge stays possible.

## The album's one id (MG-3038)

`studio album record` shows the album's id and checks that every branch of an album track, its version view and every album run show it. The
same id is in `studio branch list`, `studio revision show`, `studio auto album-status`, the studio's inspector and its album loop panel. It
stays the same when the album is renamed or reordered. A song without an album shows none.

## The album-stage record (MG-3823)

`studio album stage --project DIR [--album TOKEN] [--out FILE]` writes one record of an album revision: what the album declares (bible,
tempo, key and title per song, the key relation per join) beside what each stored song holds (tempo, keys, programs, album motifs found,
fingerprints of its hooks). Per join it says whether the album's tempo band and the declared key relation hold. What the album does not
declare is `undeclared`, a song without a version is `missing`; neither counts as kept. `studio album stage --help` explains every field.
The command changes nothing, makes no quality claim and refuses paths inside the sealed holdout. The record is `mg.album.stage/3`
(MG-4117): each song names the version that was measured (`song_version`, always the song's newest version, also with `--album` of an
older revision, which the answer's `songs_note` says) and the bible of the album revision that stored that version (or `unknown`).
`studio album stage --check FILE` reads a written record of version 1, 2 or 3 without opening a project: exit 0 when readable, exit 5
with `album_stage.<reason>` when refused, exit 3 when the file cannot be read.

## What an album slot wants of its song (MG-3826)

Beside key, tempo and energy, a track in the album file can state `brightness` (`dark`, `middle`, `bright`), `metre` (`7/8`),
`form_template` (the main name of a form template), `bars`, `motif` (a motif of the album) and `transform` (the form of that motif:
`prime`, `transposition`, `inversion`, `retrograde`, `retrograde_inversion`, `scaled`). `studio album check` then adds `slot_fields`: per
stated field `pass`, `fail` or `not_measured`, what was wanted and what the song holds. One `fail` makes the check fail. Brightness is the
mean pitch of the song (dark below 52, bright from 62), a stand-in with first default limits. An album without these fields stays as it was.

## Ask for an album bible or a second opinion (MG-3825)

`studio album bible --project DIR --prompt TEXT --provider mock:FILE|replay:FILE` first shows the exact text, the receiver and an approval
code, and sends nothing. The same command with `--approval CODE` makes one call. A bible that the album accepts becomes a new album
revision; after a refused, invalid, failed or cancelled reply the album stays as it is and nothing is sent again. `studio album opinion`
asks for a second opinion in the same way; it is stored beside the album and changes nothing. Without `--provider` it lists the opinions.
Consent and a budget are needed as for `studio provider send`. No real model can be chosen here.

## Write or revise MG Chart source

The chart commands replace an existing `--out` file without asking: `chart-extract`, `chart-replace`, `chart-write`,
`chart-import` (also `--report`), `midi-export` with a chart (also `--occurrences`) and `occurrences join --trace`. They
refuse only their own input file. `occurrences lock`, `occurrences lock-check`, `occurrences join --by-position` and an
approved `chart-morph` refuse a file that exists. A `chart-morph` without `--lane`, policy and approval replaces it too.

To review an existing performance, extract the complete section first.
Use a 1-based section ordinal. Select by lane code or by the exact track
name or the stable `id:<n>` from that chart. The example assumes a funk chart with a self-contained electric piano part in
section 1. Use fresh output paths.

```text
midigenesis chart-extract original.mgchart --dialect funk --lane EP --section 1 --out edit.json
midigenesis chart-write edit.json --base original.mgchart --out candidate.mgchart
midigenesis_ws studio chart check candidate.mgchart --dialect funk --json
midigenesis_ws studio chart analyze candidate.mgchart --dialect funk --weights funk --lead-lane EP --json
midigenesis midi-export candidate.mgchart --dialect funk --out candidate.mid
midigenesis analyze candidate.mid --weights funk --melody-track "14 Electric piano"
```

Between extraction and writing, review the saved note records. Keep
`source_sha256` and `scope_sha256` unchanged. If duration or start changes,
recalculate the optional end or remove it. Extract again if the chart, lane
or section changes. The request uses local ticks. The extraction report gives
the absolute interval and exact MIDI track name. Crossing notes stop extraction by default.
To edit only interior notes, use `--boundary-policy preserve` on extraction.
Leave `locked_notes` (absolute ticks), the policy and both hashes unchanged.
The resulting `TAKE <lane> preserve ...` retains original crossing events.
Use the updated reader for these files. A note ending at the start or starting
at the end belongs outside the interval. Silent lanes remain in the export.
Keep chart and MIDI comparisons separate because missing-data rules differ.

For a pitch edit, give `chart-write` an unmodified extraction and its original
base. Pick one of `--transpose N` (−48 to 48 semitones),
`--transpose-degrees N` (−21 to 21 scale steps, declared key required), or
`--pitch-range LOW,HIGH` (shift by octaves into an inclusive MIDI range at
least 12 pitches wide). Add `--note-indices 1,3` for the first and third
editable notes. Omit it to select all editable notes. Drum lanes are excluded.
Review the added and removed events before keeping the proposal.

With a protection record the reply has a `receipt`. Its `source_sha256` is the hash of the written chart. Its `midi_sha256` is
the hash of the chart's MIDI with the chart's own credit line, not the hash of a plain `midi-export`, which writes "MG Chart".
To compare, export with that line: `midi-export NEW.mgchart --dialect funk --credit "Composed by Claude, 2026-12-13" --out F.mid`
(industrial charts: `"Composed by Claude, 2026-12-12"`).

To silence a lane for one section, or to delete a hook there (MG-3673), give
`chart-write` an unmodified preserve extraction of a `CHART 3` chart with
`--empty` (MCP: `"empty": true` and `"notes": []`). The section gets the line
`TAKE <lane> preserve empty` (with the lane's `order` clause, if any). Notes
that cross the section's edges stay, and `emptied` lists every removed note
with its 1-based index, start, duration, pitch and velocity. An empty note list
without `--empty` is still refused (`chart.write.notes`). A CHART 2 or older
source is refused with `chart.write.version`, and older readers refuse the line.

Run `midigenesis strategies --shape-notes` for existing-part strategies.
The extracted `request.notes` array has four fields per attack. The adjacent
`context` describes the sounding pitches' declared key when known, written
metres, tempos, unoccupied intervals, and the lane's controller state.
Controller -1 represents pitch bend. A control at the end tick is shown
for review only. Do not append another reset. The note writer leaves
these events untouched. Select individual edits by changing only those
records in the complete request. Review the returned `removed` and `added`
lists before accepting the new source.

`midigenesis chart-write REQUEST.json [--base OLD.mgchart] [--out NEW.mgchart]`
returns the same JSON proposal as the read-only MCP tool `chart.write`.
Without `--out` the CLI writes only to stdout. Choose a fresh output path.
The tool never applies a change to an open project.

1. Pick `dialect` (`funk` or `industrial`) and a lane code such as `EP` for funk.
   Supply `notes` in the format of the notes array returned by `generator.run`.
   Each record needs integer `start`, `duration`, `pitch` and `velocity`. Times
   are relative to the selected section, in ticks at 480 PPQ. Subtract any
   external origin from both start and end before sending. The writer checks
   an optional end. Bar labels are advisory.
2. For a new chart give `bars` (1–200) and optionally `tempo` (20–400,
   default 120). The result has one 4/4 section and the full dialect layout.
   Add other lanes by revising this result.
3. For a revision omit bars and tempo. Pass the original `source`, the
   lowercase SHA-256 of its exact UTF-8 bytes as `source_sha256`, and the
   1-based `section` number. The CLI can read the source from `--base` instead.
   Use the returned source and digest together for the next revision.
4. Review `line`, `replaced`, `note_count` and the half-open tick range
   `[begin_tick, end_tick)`. The proposal replaces **all attacks of that lane
   in that section**. Keep the complete desired lane in the request. Reject
   by discarding the proposal. For a bound workspace use the existing
   `chart.patch` approval path with its revision, block hash, scope and locks.

The CLI can read a previously saved preview in place of JSON notes. Omit
`notes` and add `--notes-from-midi FILE.mid`. Use `--track NAME` for an exact,
unique track when several sound. This copies only notes from one section-local
480 PPQ track. Tempo, program and controls are not imported from the preview.

A `TAKE` line names the lane followed by groups of four integers in the order
start, duration, pitch and velocity. It overrides the rendered notes after
swing and humanization. Shared patterns and the existing controls remain.
Use a reader that supports `TAKE`. Older readers may ignore it. Each lane
accepts 1–4096 notes inside the section. Overlapping notes of the same pitch,
stale bases and changes outside the target fail validation. To return to
the original pattern, remove the override line and check the chart again.

### Compare supplied edits offline

The Windows preview needs Python 3.10 or later. Run the script beside the
matching Release binaries, or add `--bin-dir DIR`. The input is a JSON array
of independent alternatives starting at the same original. Each uses one of the
pitch fields of `chart.write` and optional one-based `note_indices`, or one
`morph` object. Each entry starts from the same original section. For example:

```json
[
  {"morph":{"strategy":"ex_accent_shaping","seed":7}},
  {"morph":{"strategy":"ex_articulation_contrast","seed":7,"indices":[1,2]}},
  {"morph":{"changes":[{"index":1,"velocity":90}]}},
  {"transpose":0}
]
```

`midigenesis catalog --metadata` prints the versioned capability snapshot
(schema `midigenesis.catalog-metadata`, version 1): every registered ID with
its parameter units and bounds and the profile, selector and action surfaces
that reach it. Readers ignore unknown fields and refuse another major version.
The same bytes are committed as `tests/catalog/metadata.json`; removing an ID
or changing a unit needs a row in `tests/catalog/metadata-migrations.json`.

`midigenesis chart-morph --catalog` lists the whole registry. Only enabled
entries with `accepts_shape_notes` can modify an existing performance.
Use `chart-morph REQUEST.json --base original.mgchart --out proposal.mgchart`
for one proposal. Add the `morph` field above to an intact extraction.
Strategy indices select which changes survive after evaluating the full
editable part. Explicit changes apply last by original one-based index.
Use absolute `start` and `duration` in local 480 PPQ ticks, `pitch` on
pitched lanes and `velocity`. Every omitted field keeps its current value.
A strategy may add and remove notes (MG-3644, owner decision 171): an added
note is listed in `added` and counted in `strategy_added`; a dropped input
note is an omission with reason `strategy`. Explicit changes add no attacks.
It leaves the controller stream unchanged.
Only note fields survive, including the duration effect of articulation.

`--legacy-reader` (MG-3683 amendment 001, opt-in) on `chart-extract`,
`chart-write`, `chart-replace` and `midi-export FILE.mgchart --dialect ...` reads
a chart as `studio chart analyze` does, so archived charts with checker errors
(an unknown pattern, a short bar) can be extracted, written back and exported.
Only a fatal reading or a missing end-of-song line refuses. A write or replace may add
no checker error the base did not have (`chart.write.check`). Every result names
the mode as `reader` {mode legacy, amendment MG-3683/001, tolerated_errors};
midi-export prints it on standard error. Without the flag nothing changes.

`midigenesis chart-import FILE.mid --out SONG.mgchart [--dialect funk|industrial] [--report REPORT.json]`
(MG-3714) turns a whole MIDI song (format 0 or 1, any PPQ) into one CHART 3 chart. Every note of every part
(channel, program at its first note, drums on channel 10), the tempo map, the time signatures and the key signatures
come back exactly from `midi-export SONG.mgchart --dialect ...`, through the chart's `LANE`, `PPQ` and `MAP` lines
(docs/mgl/chart.md). Controllers, bends, aftertouch, later program changes, system exclusive, text and other meta
events are left out and counted in the report (`mg.chart.import/1`, printed on standard output). When the file has more
tracks than its header names, these are not read; a warning on standard error and the loss `chart.import.tracks_left_out`
name them. Names are read as UTF-8, UTF-16 or Latin-1 (MG-4869). A name that a chart can't hold as it is (a double quote, a semicolon,
more than 200 bytes) is changed; `names_changed` in the report lists the old and the new name (an empty new one: the chart takes a name
of its own), and a warning gives their number. `chart.import.text_unreadable` counts names that seem to be Shift JIS. The importer checks
its own round trip before it writes. Each marker event starts a SECTION at exactly its bar, with its name (MG-3729): an
off-grid marker moves to the nearest bar line (`marker_moved`), a note sounding across a section start stays in the
earlier section (`notes_cross_section`), and markers on one bar line merge into the first (`markers_merged`). A refusal (`chart.import.parse_failed`, `no_notes`, `too_many_lanes`,
`no_section_cut`, `too_large`, `roundtrip_mismatch`) exits 4, names the code on standard error and writes nothing.
`midi-export` reads charts up to 16 MiB.

`midi-export FILE.mgchart --dialect ...` prints `midi-export: warnings=W unplayed_controls=U programs=N` on standard
output (MG-3742): U counts the authored controls the export cannot play (`chart.control.outside`,
`chart.control.ramp_past_end`, `chart.velocity.not_carried`, `chart.velocity.rest_only`, `chart.mark.short_ignored`).
The notes of MG-4187 (`chart.note.over_kit`, `chart.note.layer_skipped`, `chart.mark.exact_ignored`,
`chart.option.len_unused`, `chart.option.copy_unused`, `chart.swing.compound_metre`, `chart.velocity.late_at`) are printed
but never counted, so no exit code changes.
The chart check's note `chart.note.louder_hit_lost` (MG-4221: a softer drum hit replaces a louder one at the same place) is
listed by `studio chart check` and not printed here.
`--strict-warnings` makes any warning exit 5 before a file is written, except the warnings of the next two sentences.
`--keymap MAP.json [--kit KITFILE]`, also for `chart lint`, names notes on keys that a kit does not sound; notes outside an instrument's range are named without it
(MG-4576, [Notes out of range and silent keys](../mgl/chart.md#notes-out-of-range-and-silent-keys)); neither changes an exit code or a count. Both commands
also name bends that fall back under a ringing note, lanes that `mute KIT` takes along and silences over 2 seconds, in the same way
(MG-4575, [Bends that fall back, mutes and silences](../mgl/chart.md#bends-that-fall-back-mutes-and-silences)). A drum row longer than one bar that stops inside a
bar is filled with rests and named on standard error with its line, its steps and the steps of a bar
(`warning chart.count.bar_steps: line 10: ...`, MG-4253). `kick-lock`, `chart lint`, `chart check --identity`, `chart-extract`,
`chart-write`, `chart-morph`, `chart-replace`, `target` and `suggest` print the same warning; it changes no exit code. The JSON results of
the extract, write, morph, replace, identity and `studio chart patch` commands also list it as `warnings`. `midigenesis chart lint FILE --dialect
funk|industrial [--json]` lists the same unplayed-control findings (`mg.chart.lint/1` with `--json`; exit 0 clean,
5 findings, 4 a broken chart). `--sound-programs` (MG-3747) writes each lane's `SOUND` program as one program change at
tick 0 (the `LANE` line, then the lane's own `SOUND`, then `SOUND KIT` for drum lanes) and lists them on standard error; without
it the bytes are unchanged.

`midigenesis delivery-audit DIR --manifest FILE [--json]` (MG-3754) checks a delivery folder against a tab-separated
manifest (`FILE<TAB>SHA256[<TAB>TRACKS[<TAB>PROGRAMS]]`, `#` comments): it names missing files, hash, track-name and
program differences, and unlisted files (`mg.delivery.audit/1` with `--json`). It writes nothing; exit 0 when the
folder matches, 5 with findings, 2 for a bad manifest, 3 for an unreadable folder.

`midigenesis chart-replace REQUEST.json --base PARENT.mgchart [--out NEW.mgchart]`
(MG-3644) writes the full notes of whole lanes in one step. The request is
`{"schema":"mg.chart.replace/1","dialect":"funk","source_sha256":PARENT_SHA,
"lanes":[{"lane":"BASS","notes":[{"start","duration","pitch","velocity"},...]}]}`
with absolute ticks, or `"scopes":[{"lane","section","notes"}]` with
section-local ticks. Pitches may change and notes may be added or removed.
Notes that cross a section boundary must equal the parent's crossing notes.
One check runs on the final notes of every lane: a same-pitch note that starts
before an earlier one is released is refused with both notes named
(`chart.replace.overlap`) when either is new. Every changed section is then
written as a preserved `TAKE` through `chart-write`, so its checks still run.
`--out` is written only when every check passes. The answer lists, per
written section, the `added` and `removed` notes and the new `note_count`.

**Edit trace (MG-3649).** Every `chart-morph`, `chart-write` and `chart-replace`
result (and each `chart-replace` scope) carries `edit_trace`, an
`mg.edit.trace/1` object for its lane and section: `dialect`, `lane`,
`section`, `begin_tick`, `end_tick`, `scope_sha256` (null for a new lane),
`before_sha256`, `after_sha256`, `directives` and `occurrences`, and `counts`
(`unchanged`, `added`, `removed`, `changed`, `reverted`, `trimmed`). A
directive is `{index, op, request_index, lane, section}`: a morph's strategy,
`input_policy` or `policy` is one directive and each explicit change is one
more; a write is `write` and a replace scope is `replace`, with the position of
its request entry. Each occurrence names one note the edit touched:
`{occurrence_id, kind, directive, before, after, changed_fields, paired,
reason, ids}`, kind `added`, `removed`, `changed`, `reverted` (a re-pitch undone
for a locked overlap; `after` is the attempted note) or `trimmed` (a re-pitch
whose duration a same-pitch trim cut). `before` and `after` hold absolute
`onset`, `duration`, `pitch` and `velocity`. `ids` joins the four id schemes:
`scope_index` (the note's 1-based position in `chart-extract`, which the review
evidence id hashes with `scope_sha256`), `trace_key` (the MG-3595 note trace),
and `midi_before` and `midi_after` (`midigenesis events` ids of the old and new
bytes). The `occurrence_id` is `midi_before`, else `midi_after`. Unchanged notes
are counted, not listed. A morph pairs notes by request index; a write or
replace pairs them as `events pair` does, and a note left unpaired is listed
with `paired: false`. The trace names how it paired in `matcher`:
`{"schema": "mg.edit.pair/1", "mode": "index"}` for a morph, and the
`edit-2tick` matcher below for a write or replace. The trace repeats byte for
byte. Review rows embed it and coverage receipts count from it, gross; a
reverted note is never counted as changed. A receipt lists the matchers it
counted with in `matchers`. The trace also names which ids it uses (MG-3649
amendment 001): `id_scheme` is `{"schema":"mg.occurrence.id/1","logical":null}`.
The `matcher` object is open (at least `schema` and `mode`); readers ignore
matcher fields they do not know.

**Generator ids in the trace (MG-3692).** A `chart-write` request, and a
`chart-replace` lane or scope entry, may carry `generated`: a list of 1 to 64
`{strategy, notes}` entries saying which catalogue strategy produced which of
its notes (1-based positions in that request's or entry's `notes`, each
position at most once). The strategy must be a registered, enabled catalogue
strategy; an unknown or disabled id, a policy editor that is not a catalogue
strategy (such as `silence`) and the ops `write`, `replace`, `changes`,
`policy` and `input_policy` are refused (`chart.write.generator`,
`chart.replace.generator`). The declaration changes only the trace: each entry
becomes a directive whose `op` is the strategy id and whose `generator` is
`{strategy, strategy_version, catalogue_sha256, basis: "declared",
declared_notes, traced_notes}`. When every note is declared there is no
`write` (or `replace`) directive and the removed notes belong to the first
entry. A `chart-morph` strategy directive carries the same object with `basis:
"ran"`. Every occurrence of a generator directive carries `generator`
(`strategy@version`). `catalogue_sha256` is the digest of every catalogue
strategy's `id@version`, the same as the reproducibility manifest's
`catalog.sha256`. A trace with no generator directive is unchanged.

**Note matchers (MG-3676).** `midigenesis events FILE.mid --json` lists every
note with a stable id. `midigenesis events pair A.mid B.mid [--match identity|edit-2tick] --json`
pairs the notes of two files. Every answer names its matcher as
`{"schema": "mg.match/1", "mode", "version", ...}`; version 1 of each mode is
the behaviour from before it had a name, so naming it changes no pair and no
verdict.

- `identity` pairs only notes with the same id (track, onset, pitch and
  repeat count).
- `edit-2tick` (the default) also pairs a note moved by an octave, a note whose
  pitch changed alone at an onset, and a note moved by 1 or 2 ticks, each only
  when exactly one candidate fits. `--tolerance N` changes the 2; the matcher
  then shows `tolerance_ticks` N and `tolerance_override: true`. It is refused
  with `identity`.
- `hook-legacy-ppq8` is the hook check (`events hook`, below).

Notes left unpaired are grouped per track by onset (onsets within the mode's
tick tolerance join one group). Each group with notes on both sides is listed
in `groups` as `{track_name, first_onset, last_onset, a, b, ambiguous}` with
the note ids of each file. `ambiguous` is true when a side has more than one
note, for example a three-note chord re-pitched in place; such notes are
never paired and are counted in `counts.ambiguous_a` and `counts.ambiguous_b`.

`midigenesis events hook FINAL.mid --map MAP.json --o-sha256 HEX --json`
measures how many hook occurrences of a frozen hook map survive in the final
file: the lead's highest note per onset (drum channel 10 left out), the first
note within an eighth of a quarter note of each hook tick. It prints `exact`,
`transposed`, `lost`, the first five `lost_at` lines and every line in
`lost_lines`, `survival` and `label` (`lead/hook replaced` at 0), the same
numbers as the review scripts. A map for another original reads
`map_mismatch`.

`midigenesis events compare STEPS.tsv --json` runs the old matcher
(`edit-2tick` version 1) and the new one (`identity` version 1) side by side.
The file has a header with `step`, `final` and `parent`, and optionally
`original` and `keymap`; paths are relative to the file. Each step reports
`pairs`, `unresolved_a`, `unresolved_b`, `ambiguous` and `changed_gross` for
both matchers (plus `silent_new`, `unknown_new` and `unresolved_new` with a key
map) and lists in `changed` every number that differs. A step whose files
cannot be read is reported as `failed`. The comparison only reports; it
replaces nothing. Exit codes: 0 read, 2 usage or a malformed file, 3 a file
that cannot be read, 4 a map or MIDI that cannot be parsed.

**Occurrence sidecar (MG-3677).** `midi-export CHART --dialect D --out
FILE.mid --occurrences SIDECAR.json` also writes an
`mg.export.occurrences/1` record of the exported file; without the option the
MIDI is unchanged. It names `midi_sha256`, `chart_sha256`, `dialect`,
`timing_rules`, `id_scheme`, `lineage` and `counts` (`notes`, `inherited`,
`new`, `untraced`), and has one row per note-on in file order: `stream`
(`track` and the note's index among the track's note-ons), `lane`, `source`
(`first_line` and `last_line` of the chart statement that placed it; a
derived note has its root's), `occurrence` (the MG-3595 trace key),
`note_on` and `note_off` (`t<track>.m<message>`, empty for an unterminated
note), `midi_id` (the `events` id), `logical_id` and `origin`. A logical id is
`L` and 16 hex of the sha256 of a root and the occurrence key; it never comes
from pitch or time. With `--lineage-sidecar PREV.json --lineage-trace
TRACE.json` (the previous export's sidecar and the edit result or trace that
made this chart) a note the trace links to an earlier note keeps that note's
logical id, an unchanged note keeps its own, and an added note gets a new one
whose root also covers the trace, so a removed id never comes back. A trace
note missing from a sidecar (`occurrences.lineage_missing`) or one logical id
given twice (`occurrences.lineage_duplicate`) refuses the export with exit 5,
and nothing is written. `midigenesis occurrences join --trace TRACE.json
--before PREV.json --after NEW.json [--out FILE.json]` lists each trace
occurrence with `logical_before` and `logical_after`
(`mg.occurrences.join/1`). Research's oracle and the conformance companion
join on `midi_id`, `occurrence` and `logical_id`. All outputs repeat byte for
byte. For a chart edited as text there is no trace (MG-3718): `midigenesis
occurrences join --by-position --before PREV.json --after NEW.json
--before-midi PREV.mid --after-midi NEW.mid [--out FILE.json]` pairs the notes
of the two exported files by lane, onset and duration (each within a
thirty-second note), lists a paired note with another pitch as `changed`, an
unpaired one as `removed` or `added`, and sets `trace_sha256` to null; each
MIDI file must be the one its sidecar names (`occurrences.midi_mismatch`).
`occurrences lock-check` reads it like a trace join.

```powershell
$sha = (Get-FileHash original.mgchart -Algorithm SHA256).Hash
python -I chart_review.py original.mgchart --sha256 $sha --edits edits.json --lane BASS --section 3 --lead GTL --weights funk --dialect funk --seconds 30
```

Use `--lead-section N` if the selected lead sounds only in another section.
Pass `--credit "existing credit"` to match the original export's conductor
text. The same value is used for every MIDI file. The MIDI hash always
covers all bytes, including credit. Use matching MG Chart readers for
`TAKE` files. Older builders may ignore the edited performance.

The script evaluates at most 256 requests in order, always against the original.
It checks both scores on the same lead, compares coverage and rejects new
warnings or a failed MIDI check. Both scores must rise. The larger minimum
gain wins, then the larger total gain, then the earlier request. These are
measurement gains, not listening judgments. Read `results` for measured changes.
The JSON recommendation includes source for review or is null. No input
is overwritten. An expired budget returns only completed results. Allow
extra time for process shutdown and printing. Exit 3 means no baseline
within budget. Exit 2 means invalid input or a failed baseline.

Use `--patch-check FILE.json` to exclude changed notes on known silent keys.
For example, `{"dialect":"funk","lane":"VOX","patch":"my local patch","blocked_keys":[81]}`
applies only to that lane and dialect. Supply `allowed_keys` for a strict
list of permitted MIDI keys. Match the file to the loaded patch yourself.
The check examines changed attacks only. It cannot verify actual audibility.
Without a profile, recommendations carry an unverified warning.

`near_ties` lists eligible alternatives near the winner on either measure.
`both` means both gaps are within `--tie-tolerance` (default 0.0001 on a
0–1 scale). These flags describe numerical proximity only. Scores and ranking
retain full precision.

#### Compare linked changes

One array entry can contain a `bundle` of up to 4096 manual changes across
sections and lanes. The default `--section` must also have
editable notes. Indices start at 1 within each section's original
extraction. Combine fields for the same note in one object.

```json
[{"bundle":[{"section":2,"index":1,"velocity":71},{"section":3,"index":1,"velocity":70}]}]
```

The runner checks the complete bundle even when each change alone would
lose. After the primary comparisons, it spends remaining time on
`remove_one` trials. These cannot win. Positive `gain_with_change` means
the complete bundle scored higher than the version missing that change.
For pairs, `interaction` is the joint gain minus both individual gains.
Missing comparisons stay pending if time runs out. For a proper subset of
two or more edits, `remove_group` also removes a whole section or edits
sharing a supplied `group` string. Each result names its original indices.

The MIDI analyser's optional `--weight-details` supplies the actual weights
and targets. Read `bounds.chart` and `bounds.midi` under each score summary.
Both keep the observed melody terms, role separation and coverage fixed.
They let every other measured term reach its individual optimum. The
result is `independent_upper_bound`. The tighter `joint_upper_bound`
(also `upper_bound`) respects the shared beat and syncopation observations
and the largest possible velocity spread of 126/127. Both remain optimistic. The `bottlenecks` list ranks weighted
gaps and marks fixed terms. Unknown metrics carry no weight. A mismatch
between the reconstructed score and the analyser stops that comparison.

A local patch profile may include `floor_db` and `velocity_bands`. For example,
`{"dialect":"funk","lane":"BASS","patch":"probe","floor_db":-80,"velocity_bands":[{"key":33,"low":110,"high":110,"db":-114.8}]}`
illustrates a test fixture. Use your own measurements in the same units as
the floor, indexed by MIDI input key. Inclusive velocity bands may not
overlap on one key. Changed notes below the floor block recommendation.
Unmeasured key and velocity pairs are flagged without extrapolation.

`outcomes` counts completed unique scores, exact source and MIDI hash
duplicates, refusals, failures and pending requests separately. A score
that loses still counts as scored. `attribution` counts omission trials
separately. `seconds` splits analyser calls, verification calls (including
extraction, writes, checks and export), and other work. The timer is a
limit, so a completed list returns early.

#### Graded CHART and the v4 pass check (MG-3715)

`midigenesis target check V1 V4 --rules RULES.json [--genre G] [--dialect funk|industrial] [--plan PLAN.json]
[--hook-check LOCKCHECK.json | --hook-lock LOCK.json] [--json] [--out FILE.json]` scores a v4 edit against its v1 parent with the graded CHART
of owner decision 271: CHART = gate x graded score, the graded score being the mean of six equal-weight families, each the mean of its graded
terms (a lower-side term 0 at P5 rising to 1 at P75, an upper-side term 0 at P95 rising to 1 at P25, a score under 0.5
counted as 0). Every term, side, family, role and percentile comes from the genre's rules file
(`mg.target.chart/1`); terms with role `gate` are one-sided P5/P95 gates, checked against the parent (a term inside its band
must stay inside, one outside may not move further out); `target score` only lists terms outside their band. Terms with
role `removed` are listed and never scored. A MIDI file without sections is split into 8-bar blocks for the note-count
gate. The gate lists every zero by reason
(`chart.gate.range`, `parse`, `hook`, `gate_term`, `note_count`, `register`, `chord_track`, `lanes`, `onset_shift`,
`fault_rise`, `velocity_only`). The hook gate is never passed unmeasured (MG-3718): it reads a `--hook-check` record,
else matches v1's hook notes (from `--hook-lock`, an MG-3687 lock over v1's own sidecar, or the plan's
`"hook": {"lead": LANE, "ids": [logical ids]}`) against v4 by lane, onset and duration, a missing or re-pitched hook note
failing it; with neither it fails with `hook_not_measured`. Every v4 gate the rules configure but the check cannot
measure refuses the same way, with `<gate>_not_measured` (MG-3725); a gate the rules leave out reports `not_configured`. A gate term the parent cannot measure is not applied to the edit; it is listed under the `gate_term` row's `not_measured` key on both sides. A term the parent measures and the edit cannot refuses with `gate_term_not_measured`. The edit gates used by factory and morph previews fail that row the same way and never pass it. When the parent measures none of the gate terms, the row also carries `gate_terms_all_unmeasured: true`. The text output lists each unmeasured gate term per side, with whether the parent measured it. The genre is `--genre`, else the chart's dialect, else the file's own, resolved through
the file's alias table. Exit 0 on a pass (v4 CHART at or above the file's threshold), 5 on a fail, 2 usage, 3 input or rules
error. `midigenesis target score FILE --rules RULES.json` scores one song with the song-level reasons only. Both
commands also score each section (the parent's map in a check, the song's own in a score) and, for every family below
the threshold, print where it is lowest (MG-3717): `family F low in section S "NAME" (bars A-B): 0.412 (v1 0.733);
terms: metric low|high, ...` (no `(v1 ...)` in a score). `low` marks a lower-side term and `high` an upper-side
term; the words describe where a value sits and are not instructions. The JSON carries `section_families` and `low_sections` per
song. These lines only say where to look; they never change CHART, the gates or the verdict. The files
under `resources/target/` are synthetic.

In a check the v4 range row compares v4 with its parent lane by lane (MG-3721): it fails only when a lane gains
out-of-range notes or its largest margin grows; v1's row and `target score` stay absolute. The range bounds come from
each lane's General MIDI program, not its role word (MG-3722; table and sources in
specs/3722-mg-3722-instrument-range-bounds/spec.md); `midigenesis target lanes FILE --rules RULES.json [--json]` lists
each lane's program, role word, family, bounds, out-of-range notes and largest margin, and writes nothing.
`target check --note-count-floor N` sets the notes a lane-section may always change by (MG-3716 amendment 001, default 1;
0 is the literal 15 percent band).

#### Read-only whole-song questions

```text
midigenesis suggest song.mgchart --reference-midi song.mid --dialect funk --weights funk --lead LEAD --require-above 0.90 --limit 3 --json
```

Use --source-sha256 and --midi-sha256 to require known inputs. The command
reads the conductor credit and checks a byte-exact rebuild, ordered tracks,
validation, the MIDI hard gate and the named lead. Mismatches stop analysis.
When the reference fails the hard gate, the refusal names the range check
version and every reason with its track and note, for example
`Reference hard gate failed (range check 2): [...]`. Since range check 2 judges
a track by its PROGRAM's instrument, a reference accepted before can be refused.
The JSON includes the actual hashes. No candidate is created. Without --json
the command prints a short summary.

Use `--bar 54 --lane CLAV` to narrow the listening cues. Bars start at 1.
Focus leaves both full-song scores and bounds intact. Whole-song mode may
prioritize a conditional score blocker. The other questions cover overlaps
with the pinned lead, close pitches and short handoffs across pitched tracks.
These questions describe note gates, not audio. The top three can omit a
specific event. A missed match or an empty list is valid. Event IDs use
the same preserve-mode extraction as morph.opportunities. Section-crossing
events have no editable index.

--plan accepts a local JSON object with all_lanes and locks as in chart.review.
Supply optional kit and patches objects keyed by lane, with inline calibration,
key lists and velocity_bands. Trigger keys are shown only for matching
identities. Controller state includes all changes at the tick. Attack order
within a tick and sample tails remain unverified. --prior accepts one local
chart.review report. Saved interactions, lost metrics, duplicate counts and
audio flags remain historical, even when the source and profile match.
Older reports may lack the individual metric IDs.

The review stdio server exposes chart.suggest. Send source, sha256,
reference_base64, midi_sha256, dialect, weights and lead. Optional limit,
require_above, bar, lane, plan and prior use inline values only. The server
does not accept file paths. Run scripts/experiments/review/tests/suggest_test.py with the Release
binary directory as its argument for an isolated fixture check.

fixed_timing.proof lists every input of that ceiling: the parent pair, lead,
locks, onsets, fixed starts, meter, velocity spread, coverage, known terms,
profile and reader, with their SHA-256. Pass a saved report with --proof FILE
to check it: the report says valid, invalidated (and which inputs changed) or
unknown. Only a valid proof allows pruning. Timing nudges are allowed now
(decision 128), so any moved start voids a fixed-timing proof.

#### Batch fixed-timing ceilings (MG-3606)

```text
midigenesis suggest --batch titles.csv --require-above 0.90 --json --out ceilings.json
```

The list is a CSV with id, lead and source (or reference) columns, and
optional midi, credit, version, source_sha256 and midi_sha256 columns. A JSON
list with a titles array of id, lead, version, credit, source and midi (a path
or {path, sha256}) also works. Relative paths start at the list's folder.
--dialect and --weights default to funk. A title with a MIDI must rebuild
from its source byte for byte. A title without one is rebuilt with its credit.

The report has one row per id, in id order: hashes, lead onsets, known and
unknown terms, each known term's value and gap to its maximum in weighted
points, R (the fixed timing sum), P5, P95 and the span, the ceilings at the
current span, at 119 and at 126, and the smallest span above the goal. The
numbers come from the same code as suggest's fixed_timing. A row is
`conditional`, or `unknown` with a reason and no ceiling. One failed title
does not stop the others. An optional forced_non_steps column adds a
`forced` object with the hook-locked ceilings (the protected_timing model).
The command writes only --out, and a rerun gives
the same bytes. There is no stdio tool for it, because that server never
takes file paths; use chart.suggest per title.

#### Offline experiments with saved Morph50 choices

Build the optional `mg_offline_experiment` target on Windows with Python available. Keep the executables, Python scripts and interpreter path together. Use a private workspace per plan. No DAW or model connection is required.

```text
midigenesis experiment plan.json --workspace private-run --deep --workers 2 --top 2
midigenesis experiment --workspace private-run --status
midigenesis experiment --workspace private-run --cancel
```

Repeat the first command to resume. Keep the same inputs, plan, deep flag, shortlist size and build. Worker and wall limits may change. Dispatch stops before the deadline to leave time for verification. A running subprocess can take longer to return. Check `stop`, `primary_complete` and `pending`. Exit 3 means interrupted or incomplete. An incomplete run keeps the reference.

A `QUIET` file stops dispatch at once (`stop` is `QUIET`). Whole-machine CPU above 80% for two samples, low memory or
low disk space make the runner wait instead: it polls with back-off (1, 2, 4 ... 30 s) for at most `--max-wait SECONDS`
(default 600; `0` stops at once), records each wait in `capacity_waits` and does not count the wait against the time
budget. If the pressure does not clear, `stop` names it: `CPU pressure`, `memory pressure` or `low disk space`.
Every `result.json` carries `rules_stamp` and `rule_hashes` at its top level: the stamp and rule hashes accept.py
records for a default acceptance of a new step (with the plan's keymap), whether or not any row ran acceptance.
`cpu_seconds` is the CPU time of this run's process tree: on Windows the runner puts itself in its own job
object, so its native children count and other work in the containing job does not (`cpu_scope` says which);
`cpu_seconds_process` is the runner's Python process alone.
A completed row that is not eligible carries `kept`: the workspace paths of its candidate pair (`chart`, `midi`;
null when no candidate was built, for example a refusal before scoring) and `refusal`, its refusal record (status,
reason, edit, scores and deltas), so the refusal can be checked independently, for example with accept.py.

Replace the paths and SHA-256 placeholders below. Keep the credited reference MIDI and the original review protections. The question describes the comparison. It never supplies note edits.

```json
{
  "schema": "mg.experiment/1",
  "question": "Which supplied changes improve both measures?",
  "track": "13 Clavinet",
  "reference": {
    "source": {"path":"parent.mgchart","sha256":"CHART_SHA"},
    "midi": {"path":"parent.mid","sha256":"MIDI_SHA"},
    "kit":"KIT_ID","mix":"MIX_ID","weights":"funk","dialect":"funk",
    "lead":"CLAV","lead_section":9,"lane":"BASS","section":2,"plan":{}
  },
  "morph_batches": [
    {"id":"A","section":2,"file":{"path":"first-edits.json","sha256":"FIRST_SHA"}},
    {"id":"B","section":3,"file":{"path":"second-edits.json","sha256":"SECOND_SHA"}}
  ]
}
```

`reference` needs exactly these eleven fields, and the command refuses a plan that leaves any out or adds another
(`check reference fields`): `source`, `midi`, `kit`, `mix`, `weights`, `dialect`, `lead`, `lead_section`, `lane`,
`section` and `plan` (an empty `{}` when there are no guards). `kit` and `mix` are required even when no audio is
staged.

Each of up to four files is a JSON array of 1–50 saved `{"bundle":[...]}`, `{"morph":{"changes":[...]}}` or `{"replace":{"path","sha256"}}` objects. A replace entry (MG-3644, owner decisions 171-175) pins an `mg.lane.replace/1` file (`{"schema":"mg.lane.replace/1","lanes":[{"lane","notes"}]}`, absolute ticks, at most 8 MiB and 16 lanes) that is applied with `chart-replace`; its digest is checked when the plan is read and again when it is applied. Its row carries `replaced_lanes`, `notes_added` and `notes_removed`. Every scored replace row, and every row whose note count changed, also runs the independent acceptance (`accept.py`, with the plan's keymap) against the parent and the original (or the parent) and carries `acceptance` (verdict, causes); it is eligible only on "strict pass". MG-3702: the goal reads the official CHART (expression.velocity_range held at the title's registered parent O); give the plan a pinned `parents` file (`{"path","sha256"}`, the registered parent list) or `accept.py --parents`, without which the official reading is not computed and no row is a strict pass. Batches may mix entry kinds. The latter use the reference lane and batch section. Bundles preserve explicit linked scopes. IDs start at `A-01`. Supply the same array as `edits` instead of `file` for inline data. The program never invents missing alternatives. The default is 50 unique comparisons in 90 seconds. Deep mode allows 200 in 300 seconds. Use one worker when another session is busy.

Direct `choices` each have an `id` and a `bundle` of 1–4096 supplied edits; more than 512 are recorded as ordered parts of 512 (`parts`, for example `[512, 88]`) and applied as one step, each scope written once on its final notes. An overlap refusal names the bundle positions and parts involved. Separately, every kind of choice (lane replaces included) may make at most 4096 per-note mutations against its parent, counted gross: a changed note counts once (field totals beside it), plus every added and every removed note. The declared count is checked before any write and the assembled count before scoring; above it the choice is refused `expanded_mutations_exceed_4096`. Two entries that set one field of one note to different values are refused as conflicting writes; exact repeats merge. Each row carries `cost` and an `mg.mutation_cost/1` block, and the result carries `batch_costs`. An optional pinned `take` must agree with those edits. Optional `original` binds an earlier source and MIDI for additional deltas. For choices and batches, set `round` to 1–3 and use e.g. `"when":{"A-01":"dual"}` to require earlier observations. Conditions are cumulative. Signals include `scored`, `dual`, `strict`, `tie`, `loss`, `no_gain`, `contact`, `coverage_loss` and `refused`. An optional plan-level `minimum_gain` raises the strict floor on each normalized delta above the default 1e-9. Raw gains remain visible. Diagnostic controls use `control:true`. A selectable duplicate shares the proof and keeps its own ID. A protected refusal differs from a comparable tie. A condition on an earlier choice that is pending, failed or invalid leaves the later choice unresolved (listed in `outstanding`), never skipped; an unresolved control blocks a recommendation. Optional `groups` declare linked groups (`id`, `primary` = the combined choice, `members` = its single arms, `required` ⊆ members): the primary is tested intact whatever its arms do, a group with a required arm left open is unqualified, and an open optional arm only makes its attribution `unknown`. With `original`, each eligible row gets `ten_a`: two separate records of the same final pair, against its parent and against the original, both strict (CHART above 0.90, both deltas above the floor, same terms and lead); deltas are never added across steps. An optional `card` (`mg.card/1`, MG-3626) fixes the question, one or two named terms from the profile's menu (funk: motif_recurrence, stepwise_ratio, scale_alignment, role_separation; velocity_range, the timing terms and chromaticism are reported only), the protections and whether a sound check is required, before any comparison; `question` must equal `card.question`, and a choice that changes a frozen field is refused before scoring. An optional `guards` binding (`profile`, `sha256`) stays out of the editor's view. Each scored row gets `card_outcome`: per-term deltas against the minima, `labels` (`velocity_only`, `timing_only`, `card_met`, `card_missed`, `gain_off_card`, `guard_failed:<id>`, `guard_open:<id>`), `velocity_points` and `better`. Every label is report-only (owner decision 128: timing-only gains count; decision 136: the hook guard never blocks); the card never changes `eligible`, the strict shortlist or the 0.90 gate. A shortlisted choice whose MIDI has a note softer than the parent's quietest note on the same track needs a passing MG-3608 receipt for that cell (owner decisions 108 and 110): bind `audibility` (`setup` pinned by sha256, `receipts` folder; local only) and the runner calls `studio audibility check`; without receipts, or with a missing or failing one, the choice leaves the shortlist and its `audibility` record names each refused cell or note (MG-3627).

Inspect `result.json`. The score ranking prioritizes the smaller gain and then the sum of gains, with stable IDs for ties. `best_comparisons` includes verified gains below target. The strict shortlist requires both gains, unchanged coverage and known terms, protection checks and a chart score strictly above 0.90. Different MIDI hashes can tie. No automatic adoption occurs. An optional local `title` and `objective` stage a separate private audio request. Sound stays unknown without evidence.

For local stdio run `python -I -B PACKAGE/morph_stdio.py --bin-dir PACKAGE --handoff-root PRIVATE_DIR` with an existing private root. Call `chart.experiment` with `action:"start"` or synchronous `"run"`, `plan` and optional `budget:{"deep":true,"workers":1,"top":2}`. Replace reference file bindings with inline UTF-8 `source`, `sha256`, `reference_base64` and `midi_sha256`. Inline batches accept `edits` only. For `status`, `cancel` or `resume`, pass just the action and returned `run_id`. Client paths and audio dispatch are disabled.

#### Experiment arms (MG-3651)

An arm runs one plan template over a list of titles or steps and reads the results together:

```text
midigenesis experiment arm ARM.json --workspace ARM_DIR [--rerun ITEM] [--max-wait SECONDS]
midigenesis experiment arm --status --workspace ARM_DIR
midigenesis experiment arm merge A/arm-receipt.json B/arm-receipt.json --out MERGED.json
```

`ARM.json` (`mg.experiment.arm/1`) holds `identity` (`route` offline, cli or api: where the songs came from; `sheet`, the
prompt-sheet version; `prototype`; and the call settings the songs were made with: `model`, `effort`,
`output_ceiling`, `wall_limit_s`, copied into every attempt record), `template` (one `mg.experiment/1` plan), `items` (1-256; each an `id`, an optional
`title`, and overrides of the reference keys `source`, `midi`, `lane`, `section`, `lead`, `lead_section` or of
`choices`), `lanes` (the eligible lanes) and `settings` (`workers`, `seconds`, `max_wait`, `cap`). Each item is an
ordinary experiment in `items/<id>/run-<attempt>`; its record `items/<id>/item.json` is written before its line is
printed. `arm-receipt.json` (`mg.experiment.arm_receipt/1`) merges the items' coverage receipts per parent chart and lead
and reads `COMPLETE` only when every item is finished, every merged receipt is `COMPLETE` and every declared lane is
accounted for. The workspace pins the declaration: any other declaration is refused `arm.mixed`, and receipts of two
arms (other identity) never merge. A second run skips finished items and continues an interrupted one in its own
folder; `--rerun ITEM` makes a new attempt and keeps the old one. QUIET stops the arm before the next item, pressure
waits up to `max_wait`, and `cap` stops it after that many items. Arms are offline: nothing is sent to a model. Exit 0
when every item is finished, 3 when the arm stopped early, 2 on a refusal.

#### Song factory (MG-3656)

The factory sends one Create request per pool cell and keeps every attempt:

```text
midigenesis factory plan    --arm ARM.json --pool POOL.json --run DIR [--pilot N] [--purpose P]
                            [--protocol-sha256 H --pin-lock-sha256 H] [--dialect funk|industrial|mixed]
midigenesis factory run     --arm ARM.json --pool POOL.json --run DIR [--jobs 1..16] [--cap-cells N] [--dry-run]
                            [--quiet-dir DIR] [--consent-max-age-hours 1..168]
midigenesis factory rerun   --arm ARM.json --pool POOL.json --run DIR --cell N [--pay-again]
midigenesis factory release --run DIR --author NAME
midigenesis factory usage   --run DIR --five-hour P --weekly P
midigenesis factory consent --run DIR --plan-sha256 SHA
midigenesis factory status|pause|resume|stop --run DIR [--json]
```

`ARM.json` (`mg.factory.arm/1`) is the factory arm label: `route` (`mock` here; `cli` runs in `midigenesis_ws factory
...`, the same commands; `api` comes with MG-3655), `sheet` (`create-v1`), `model`, `effort`, `max_tokens`,
`pause_limit` (1-95, default 95), `cli_version` (cli) and `mock` (a `mg.factory.mock/1` script). Its sha256 is the label;
a run folder holds one label and one pool, and anything else is refused `factory.mixed`. On the `cli` route an arm
that names an `effort` (MG-3915) is passed as `--effort LEVEL` only when Claude Code's own `--help` lists `--effort` and
that level; otherwise `factory run`, `rerun` and `interleave` refuse with `factory.cli_effort_unavailable` (the help could
not be read, does not list `--effort`, or does not list that level), before consent and before any send. An interleave
checks the arm of every run that still has a cell to send before its first position, so a refusal means no cell of any
run was sent. Each cell record holds `effort_control` (`passed`, `not_controlled_by_cli` or `not_requested`) and
`effort` (the level passed, or empty).
The plan shows the command-line hash of every call (MG-4574): each cell line of `factory plan` reads
`cell N request_sha256 <hash> argv_sha256 <hash>  <title>` (`argv_sha256 -` for a mock arm), followed by cell 1's command
line, one argument per line. Both are pinned in `run.json`. For a pool that names `"plan_version": 2`, as `factory import`
writes it, the plan hash that `factory consent` approves covers them too. For a pool without `plan_version` the plan hash
leaves them out, so that earlier approvals stay valid; there the check before each send protects them. `factory plan` and
`factory consent` say which of the two it is. A send with another command line is refused with `factory.argv_mismatch`
(exit 4) before Claude Code starts. Approving again does not help. Plan the unsent songs in a new run folder:
`factory plan --arm ARM.json --pool POOL.json --run NEW_DIR --unsent-from OLD_DIR`, with the same `POOL.json` as before. The new
plan holds only the songs that were surely never sent; the message lists them. Songs of which nobody knows whether they were sent
are named and never taken. If some of the songs were sent from another folder, don't approve the new plan and don't
run the old folder again, because both would send them again. Only the old run folder was looked at; songs that were sent from
another one can't be seen here. Don't copy run folders or put a backup of one back: a copy of the old or the new folder can send
the same songs again, and you pay twice. Don't lose the new folder: the old
one never sends these songs again. End every run of the old folder first, also one that hangs: it could still send its next song.
Don't approve or run the old folder with a MidiGenesis from before this command: it doesn't know which songs were taken. When you
approve the new plan, the file `taken-over.json` is written into the old folder first, with a copy beside it
(`taken-over.copy.json`), and the old folder's approval is kept under the name `consent.before-taken-over-1.json`. From then on
the old folder refuses to send these songs (`factory.songs_taken_over`), also in `rerun`; an `interleave` with it is refused as a
whole. For its other songs approve it again; that approval is stored as `consent-after-take-over.json`, which older programs don't
read. If the program ends in between, neither folder sends the songs until you approve the new plan again. If `taken-over.json` is
damaged or deleted, the old folder sends nothing until you put the copy back under that name. Before each song the new folder
looks whether it lies where you approved it and whether the old one still names it, and stops if not (`factory.take_over_lost`).
After you moved either folder, approve the new plan again.
After an update of MidiGenesis
that builds other command lines, `factory run`, `rerun` and `plan` refuse the old folder with the same code. A `cli` run
folder planned before command lines were pinned is refused with `factory.plan_without_argv` (exit 4); plan it again in a new
run folder.
A `cli` run starts only
when Claude Code's `--help` lists every flag the calls need. The help is read a second time if the first read fails. If
both fail, the help saved from the last full read of the same program and version is used. A flag that none of these
confirms stops the run with `cli.flags_missing`, which names the flag, before consent and before any send. The studio's
factory pages make the same check. The answer counts only for the program file it came from: when Claude Code updates itself
during a run, the next song asks the new program first. If a flag is then missing, or the version is not the arm's, that song
is not sent and the run stops (`factory.claude_check`, exit 5). `POOL.json`
is either a cell list (`mg.factory.cells/1`: `number` 1-9999, `title`, `brief` (the Create sentence) and `seed`) or an
MG-3653 brief pool (`mg.factory.pool/1`, checked first): each brief becomes a cell with its number, title and seed and,
as the Create sentence, MG-3654's brief block. `run.json` pins the file's sha256 and schema; any other schema is refused
(`factory.pool_schema`). Factory arm
labels are not experiment arms: songs of two labels become two experiment arms (MG-3651) with their identity recorded.

`plan` writes `run.json`, each cell's exact outbound bytes (`cells/NNN/request.txt`, frozen: every send checks their
hash), prints cell 1's bytes and the plan sha256, and sends nothing. A `note:` line counts the pool's compound briefs whose
request has only the felt tempo (`tempo_text` absent, see `factory pool`). `consent` approves that exact plan once (owner
decision 201); any change to the plan needs a new approval. A song that you rerun is sent again
with the same text and uses your Claude usage again; the approval covers it as long as it holds. When you start `run` again, it
sends only songs that were not tried yet. The same songs in a new run folder are a new plan: it needs its own approval, and
every song is sent and costs again. `ask`, `plan`, `run --dry-run`, `interleave --dry-run`, `consent` and the help say this
before you approve. `run --dry-run` and `interleave --dry-run` write that plan and nothing else; the other `factory`
commands have no practice run and refuse `--dry-run`. `--cap-cells N` counts the
sends of this start only. `run` sends each cell that has no attempt yet, at most `--jobs`
(default 8) at a time. Before each send it checks, in order, the `STOP` file (stop), the `PAUSE` file (pause), the cap,
and for the CLI route consent and a fresh usage reading: a reading is typed in with `factory usage` and is valid for 10
minutes and only until the next send starts, so each CLI send needs a new reading (`factory.usage_unknown`,
`factory.usage_stale`, `cli.usage.five_hour_pause`, `cli.usage.weekly_stop` at 100%, MG-3907). A spend, usage-limit or login
refusal stops the run; a rate limit and the session limit (below) pause it; nothing is retried, resent or switched.
For the CLI route these checks are made again after the usage reading. On every route no song starts while another one's reply
has come but its record isn't finished.

**Stop with Ctrl+C** (MG-4848): one press works like `factory stop`, but leaves no `STOP` file. No further song starts, the songs under
way are finished and stored, and the command ends with exit code 5 (`factory.stop_asked`). A second press at least a second later, Ctrl+Break or closing
the console ends Claude Code and the command at once; a song under way whose whole answer has not come is then recorded as uncertain
(`cli.ended_now`), because it may have been charged. The same `factory run` or `factory interleave` goes on with the songs that have no
attempt yet; only `factory rerun` sends an uncertain or refused song. The same `factory rerun` sends its song again. A run started with `--detach` has no console: use `factory stop`.

**Offline** and **Local only** in the studio do not stop a song batch that was started from the command line; it goes on
sending to Anthropic. To stop it, run `factory stop` with its run folder.

When Claude Code itself ends a reply with a usage limit, no further cell starts (MG-4047). The run and the attempt's record
(`limit`: `kind`, `source`, `words`, `model`, `reset_text`, `resets_at`) name the limit. `source` is `event` when the reply held
a rejected rate-limit event, else `text`, the words of the error:

| Limit | Record code | The run | Run code |
| --- | --- | --- | --- |
| session (five hours) | `cli.session_limit` | pauses, exit 4 | `factory.session_limit` |
| weekly | `cli.weekly_limit` | stops, exit 5 | `factory.weekly_limit` |
| spend limit, budget or usage credits | `cli.credit_limit` | stops, exit 5 | `factory.credit_limit` |
| one model family, for example Opus | `cli.model_limit` | stops, exit 5; an interleave goes on with the arms of other models | `factory.model_limit` |
| a limit with an unknown name | `cli.usage_limit` | stops, exit 5 | `factory.spend_refusal` |

Each start of Claude Code gets a private working folder without your user name in its path, removed afterwards. If it can't be made, this song is not
sent and the run stops (`cli.private_folder`, `factory.claude_check`, exit 5). When that is so before the first song, the run
does not begin (`cli.private_folder`, exit 2).

Two other endings also end the run: a login that has ended or is refused stops it (`cli.login`, `factory.login`, exit 5), and
servers without room pause it (`cli.overload`, `factory.overload`, exit 4). An error result of Claude
Code whose words no rule knows fails its cell and the run goes on; when the next cell ends with the same words, the run stops
(`factory.repeated_error`, exit 5). The same holds for an error during the run, for an output without a result and for no output at all.

A failure that the next song would meet too stops the run (exit 5, MG-5006). No further song is sent; the text that came is
kept in the attempt's folder as `reply-1.txt` and so on, is named in the record (`stopped_text`) and is never used as a song:

| What the reply shows | Record code | Run code |
| --- | --- | --- |
| a plugin, hook, MCP server or tool that the plan does not allow | `cli.isolation_void` | `factory.isolation_void` |
| an API key instead of the subscription; the answer may have been charged to that key | `cli.api_key_source` | `factory.api_key_source` |
| another model than the plan names | `cli.model_swap` | `factory.model_swap` |
| a dollar budget of Claude Code was reached | `cli.max_budget` | `factory.max_budget` |
| an error of a kind that Claude Code names and this program does not know | `cli.unknown_error` | `factory.unknown_failure` |
| any other failure that no rule names | its own code | `factory.unknown_failure` |

On the API route a fault of the server (HTTP status 500 to 599, for example `claude.api_error`) is not one of these: it says nothing about
the login, so it fails that song only, the batch goes on, and nothing is sent again by itself.

This also counts when a line of the output cannot be read, or when the call ended early. When the line that names the login cannot
be read, the login is unknown and the run stops (`cli.isolation_void`).

Starting the run again goes on with the songs that were not sent; `factory rerun --cell N` sends the stopped one again, and you
pay again.

When the program ended between such an answer and the stop, the next start judges the stored output (`stream.jsonl`) by the same
rules. It then stops once, before its first song, and the message says that the fault is from an earlier start; an interleave asks all
its runs before its first song. When the output can't be read, the message says so and where it is. When `recovery.json` or `events.log`
can't be read or written, the stop comes again at every start, and the message names that file.
The stop belongs to one batch: a batch that runs in another program at the same time is not told.

Claude Code's own error result counts, and, when no result line came, its own last message or a rejected rate-limit event
without extra usage (MG-4745). The same words in a song or an ordinary answer do not count, and neither does a sign that an
answer of Claude follows: extra usage may have paid for that answer. A continuation that the factory ends at a usage limit is
recorded as that limit. The refused cell stays open: a later `factory run` sends the cells that were not sent, and only
`factory rerun --cell N` sends the refused one again (with `--pay-again` when an answer had already come).

The advice (`next_action`) is to wait for the reset, or, for a spend or credit limit, to add credit or change the limit in the
account, because waiting alone may not help there. It names every file that holds text from before the limit and says when a
second send uses allowance again; `limit_answers` in the record is the number of answers that came first (0: Claude refused the
request before it answered). It names no rerun command. The Run page asks before it sends such a song again, unless no answer had
come. `factory rerun` follows the same rule (MG-5423): when an answer had come, or when that can't be read, it sends nothing and
stops with `factory.rerun_paid_part` (exit 2). It names the limit, the number of answers that are already paid for and the files with
their text; add `--pay-again` to send the song again and pay again. A song that was refused before any answer needs no option. Runs recorded before MG-4745 keep their files as they are: `factory status` and the Run page add a note, for example "cell 3
was stopped by the weekly usage limit (recorded as cli.model_swap)", and `status --json` gives `limit_recorded_as`.
A run with such a cell ends as `incomplete` (exit 3), not as `done`. `reset_text` is the time as Claude Code wrote it; it names
no time zone, so the program does not work out a clock time from it. When Claude Code gives the reset time in seconds
(`resets_at`), a session limit also holds later runs and reruns of the folder, and all runs of an interleave, until that
time. "Server is temporarily limiting requests (not your usage limit)" and "Request rejected (429)" are no usage limits: the
run pauses with `factory.rate_limited`.

**Claude Code's own repeats (MG-4369).** Claude Code can repeat a failed request by itself, up to 10 times by its default,
before it answers. Records made before MG-4369 do not show such repeats, so they were possible without being seen. Every
start of Claude Code (a factory song, a studio send, an experiment lane, a tool loop, and the version, help and usage
checks) now sets `CLAUDE_CODE_MAX_RETRIES=0`. This is **asked for, not confirmed**: what Claude Code does with 0 has not been
seen yet. A start that goes along with a send that is already approved will show it; until then every record says
`"limit_confirmed": false`. A value of your own for this variable is never passed on; its name (never its value) is listed in
`repeats.not_passed`. Only 0 is used; another number would need the owner.

Each record of a send holds `repeats` beside `isolation`. `isolation` still lists its four variables:

```json
"repeats": {"limit_requested": 0, "limit_confirmed": false, "count": 0, "lines": [], "not_passed": []}
```

`count` and `lines` (attempt, error and HTTP status of each `system/api_retry` line) show what Claude Code did. A record
without `repeats` was not measured, which is not the same as 0. Stream records no longer count these lines as
`unknown_events`. When Claude Code repeated the request even though no repeat was asked for, `factory status` (and the
studio's result line) says so in plain words, and each repeat can use allowance. `factory status --json` shows `repeats` for
every cell that was measured.

**A broken connection (`cli.network`).** When the connection breaks during a send, the cell gets class `network`, state
`uncertain`, and a `network` block with `came_back`: `nothing`, `text` (part of the reply) or `usage` (only usage
figures). The request may have been processed, so it is never sent again by itself. The run pauses
(`factory.network`, exit 4); a later `factory run` goes on with the songs that were not sent, and only
`factory rerun --cell N --pay-again` sends this one again. Sending it again can cost again.

The fault is found by the shape of the stream, not by its words. There are two shapes:
- Claude Code's own error mark with the error class `unknown` and no HTTP status (an assumption: none of the saved
  streams has shown this class yet);
- a stream that began but has no result, from a program that ended with an error by itself.

A stream that the program itself stopped (its time limit, a cancel, closing) keeps that outcome, such as `cli.timeout`,
although it has no result. An error class that is not known here is `cli.uncertain`, never a network fault. The known
endings keep the outcome they had before: the output limit (`max_output_tokens`), the usage limit (`rate_limit`, 429) and a
safety refusal (`invalid_request`). Any other shape keeps the outcome it had before. 429 and 529 stay refusals of the server (`factory.rate_limited`,
`factory.overload`).

A factory approval names the program that made it; this applies to the command line, the Run page and the Ask view. A newer
program, or one whose file cannot be read, asks you to approve again (`consent.stale`, binary). The studio's consent text does
not mention Claude Code's own repeats.

Whether a refusal stops the run is decided by its kind and code, never by words in the program's own messages: a rate limit
or an overload pauses (`factory.rate_limited`, exit 4) whatever its message says. Only another provider's invalid request or
server error is searched for the words "usage limit", "credit balance", "spend limit" and "spending limit" (MG-4047 FR-017).

Claude's safety check (MG-4119). A Claude Code result that is an error with stop reason `refusal` is a safety stop, code
`cli.safety_stop`, after the usage-limit rules and before every other error rule. The cell is `held`, class `safety_stop`,
with the next step "Claude's safety check stopped this request; it was not sent again. Write the brief differently in a new
plan, or leave this song out." It never pauses or stops the run and never counts toward `factory.repeated_error`. The record's
`safety_stop` block names the category (the system event's `api_refusal_category`, else `unknown`), the stop reason, the
terminal reason, `safety_stops` and how often Claude Code tried again by itself (`retries`); the explanation text stays in
`stream.jsonl`. Model text that came before the stop is kept in `reply.txt` with `text_kept` and `incomplete`; it is never
joined, and `factory post` refuses it (`factory.reply_incomplete`). `factory run` never takes the cell again, and
`factory rerun --cell N` refuses it with `factory.safety_stop_unchanged` before consent and before any program starts. Records
of earlier builds that named such a stop `cli.model_swap`, `cli.error_result` or `factory.cli_continued` are decided by their
`stream.jsonl` (a result with stop reason `refusal`, the system event `model_refusal_no_fallback` or a retry line, and replies
of one model): the rerun refuses them too, and `factory status` names them "a safety stop recorded under an older name (CODE)"
without changing any file. Claude Code's own retry line (a user message with `isSynthetic` and `refusal_retry`) is no
continuation. An answer that came after such a retry is held as `safety_retried` (code `factory.safety_retried`) when the arm
allows no continuation or when model text came before the stop; `factory accept-retry --run DIR --cell N --author NAME
--reply-sha256 SHA` lets a person accept it (it writes `acceptance.json`, schema `mg.factory.retry_acceptance/1`; until then
`factory post` refuses with `factory.safety_retry_unaccepted`, and `factory record event --attempt` and `factory record from-cell`
refuse too; after it the song can be filed and its result event keeps the mark `safety_stop` with the person's name). With `allow_continuation` and no text before the stop it is an
answer with the `safety_stop` block as its mark, under the usual join checks. Every cell with a `safety_stop` block counts once
in the status count `safety_stopped`, and its bench part has `safety_stop: true`, so comparisons of arms can report it as its
own group. A safety-stopped cell counts as refused.

Each attempt's record
(`cells/NNN/attempt-K/record.json`, `mg.factory.attempt/1`: song id, `purpose` from `plan --purpose` (default `dev`),
`route_assigned`/`route_actual`/`route_match`, `consent_receipt_id`, `budget` (the usage reading it went on), and an
`actor` on the record and on each join) is written before the send and again before its line is
printed; an attempt with no outcome is `uncertain` and is sent again only by `factory rerun`, which makes attempt K+1 of
the same request. Such a song may already have been paid for, so `factory rerun` first refuses it (`factory.rerun_uncertain`,
exit 2, before any program starts; nothing is sent). Check your account first; then add
`--pay-again` to send it once more. The run's `events.log` then gets a line `uncertain_accepted` that names both
attempts. The same holds for a song that is recorded as `failed` because Claude Code's output could not be read to its end (`cli.malformed`), held no
result (`cli.uncertain`) or ended with an error of an unknown kind (`cli.unknown_error`): its answer may be paid for. The texts that came are kept as `reply-1.txt` and so on;
the record names them (`kept_files`, or `stopped_text` when the batch stopped), and the next step names them for the first two codes. Another held, failed or refused song needs no option for that, unless a usage limit stopped it after an answer (`factory.rerun_paid_part`, above;
its line in `events.log` is `paid_part_accepted`), `rerun --dry-run` says when the option is needed, every other
`factory` command refuses the option, and `factory run` never asks: it goes on with the other songs. A reply in several turns is flagged; `joined.txt` joins it by the seam rule (`repeat`, `line_end`,
`cut_line`, each recorded; a turn with no text is no seam) and a seam the rule cannot read holds the cell
(`factory.seam_unresolved`). A replied or held cell whose `reply.txt` is gone or no longer matches its recorded sha256 is
`incomplete` (`factory.reply_missing` or `factory.reply_differs`) in the status, the cells list and the watch; it is
open, nothing is resent, and `factory rerun --cell N` makes a new attempt (MG-3386). With `--pilot N` only the first N
cells run until `factory release --author NAME`. Exit 0
every cell has an outcome, 3 a cell is uncertain, refused, failed or incomplete, 4 paused (also waiting for release), 5 stopped, 2 refused, 7
the route is not in this program.

#### Song factory: automatic usage readings (MG-3769)

```text
midigenesis_ws factory run ... --auto-usage          (also rerun and interleave)
```

With `--auto-usage` the runner does not wait for typed readings: before every Claude Code send it runs Claude Code's own
usage report (exactly `claude -p /usage`, no other argument and never `--bare`, in the same isolated child
environment the sends get, input closed, stopped after 90 s) and reads its two lines, "Current session" (the five-hour
figure) and "Current week (all models)"; after the send it reads again to settle that cell's budget. The guard is
unchanged except the stop moved to 100% (MG-3907): weekly at 100% stops the run (`cli.usage.weekly_stop`), five-hour at or above the arm's pause limit
pauses it (`cli.usage.five_hour_pause`), and consent, the outbound byte checks and no resend or switch all still hold.
A song starts only when the usage left can finish it (MG-4573): before each send the runner adds one song's estimated
five-hour use, for this song and for each song still going, to the five-hour figure, and when that reaches the arm's pause
limit it starts nothing. The estimate is the largest use of one song so far in this run folder and arm: a song's reading
after it minus its reading before it, divided by the average number of this run's songs going while it ran (eight songs going
together that each saw the figure rise by 4 used 0.5 each). It is not an upper limit: when songs differ, one song may use
more. A song counts only when its reading before was taken at or before its start and at most 300 seconds earlier, and its
reading after at or after its end; songs without a settled reading after them are left out, and a song whose runner was
killed counts as going until a later runner marked it. The arm's optional `usage_points_per_song` (five-hour points, 0.1..100,
part of the plan the person approves) is the planned use of one song. While no song has come in full with a figure, the larger of the
planned use and the folder's figure counts (MG-5323): a failed song may have used a part of a song only. `factory plan` and `factory
ask` print a line `planned use of one song: ...` for such an arm, with a note when it is below 1%.
Until the use of one song is known, the run makes one song at a time, whatever `--jobs` says (MG-5323): the first song goes
alone, and the others wait until it has ended. The use is known once the
plan names it (`usage_points_per_song`; then songs go side by side from the start) or a song of this run folder and arm that
came in full, not cut off, declined or failed, has given a figure. A first song without such a figure changes nothing: the
next one goes alone too. The output and both studio windows say so once for each waiting song, with one `usage_wait_own`
event: "Only one song is being made for now: this run can't tell yet how much of your five-hour usage one song takes. Cell 2
waits until that song has ended." Batches on one login don't see each other's songs: each makes its own first song, so start one
batch, let one song come in full, and then start the next. The first song goes alone also when the login shows no five-hour figure,
because the figure may come only with the first message. When a song has come in full and the full report still has only the weekly
figure, the login has no five-hour limit to keep, and its songs go side by side as before. A reading without a five-hour figure, such as a reply's own weekly event, or one taken before the run's
last song ended, never answers this check: the runner takes its own full usage report first, and one after each such reply.
After a restart the same holds for a shared reading from before the last song's start;
when no such report can be had, the run pauses (`factory.usage_unknown`), with or without an estimate (MG-5323). When the
report itself has only the weekly figure, a run without an estimate goes on as above. A run with an estimate then makes one song at a time,
each after a new full report, until a five-hour figure appears. The weekly figure has no such check: a song starts while
weekly usage is below 100%, and the run stops at 100% as above. When the next song would fit with no other song going, but
not beside the songs still going, the run waits for one of its own songs to end and checks again; the output says so once for each song,
and each waiting worker writes one `usage_wait_own` event per wait; it is not paused. The refusal is
`factory.usage_headroom_five_hour` (paused, exit code 4); with `--wait-for-reset` the run waits for the reset as for a limit,
except when one song's estimate alone reaches the limit, which pauses at once because a reset does not help. The line,
`factory status` and one `usage_headroom` event in `events.log` say, for example, "five-hour usage 93% + about 4 points for
one song (the largest share of one song so far; other programs on this login may be in it) would reach or pass the limit 95%;
cell 3 was not started; this song was not sent".
No option starts a refused song; a higher limit needs a new plan and a new consent.
A reply's own rate-limit event (MG-3929; statuses as in the Agent SDK reference, SDKRateLimitEvent): `allowed` and
`allowed_warning` go by the percentage; `rejected` for the weekly window stops the run (`cli.usage.weekly_stop`), for the
five-hour window pauses it until the reset (`cli.usage.five_hour_pause`); an unknown or missing status gives no reading
and a normal usage read follows. `isUsingOverage` true stops the run with `cli.usage.extra_usage` (further sends could
cost money), for every run of the login for 24 h.
A report that fails, gives no answer, cannot be read, or an API-key variable in the environment (`cli.usage.api_key_set`,
nothing started) pauses the run with `factory.usage_unknown` and sends nothing; no figure is estimated. Output with no
"Current week (all models)" line and no usage label at all looks like a model reply, so the command may have been sent to
the model as a prompt (MG-3908): it is `cli.usage.reader_model_reply_suspected`, its usage-log line carries
`possible_send: true` so the person can count it, it is not tried again by that run, and the run pauses sending nothing
else. MG-4108, the limit for all runs of one login (one shared reading file): the first suspected model reply stops every
usage read of the login, with no expiry, until a person checks `usage-log.jsonl` for the possible send and runs
`midigenesis_ws factory usage --clear-suspected` (with the runs' Claude Code settings; it removes only the stop, keeps
the failure count, and starts and sends nothing). After 8 failed reads in a row no read starts for 30 minutes
(`cli.usage.folder_limit`), then one single read; if it fails, the next 30 minutes begin at once. Only a successful usage
read sets the count to zero; a reply's reading is used as before but does not. Before each read the run writes "read N
started at T" into the shared file; if that cannot be written nothing is started (`cli.usage.start_record_unwritable`),
and a read that never ended (its run died) counts as one failure once the read limit has passed. Every pause names its
reason, the failures in a row, when the next read is due (or the clearing step) and what a person can do. Whether
`--auto-usage` is turned on for real runs is research's call. Each login (Claude Code settings folder) has its own file,
`midigenesis-claude-usage-state-v4-<16 hex digits>.json` (schema `mg.cli_usage_shared/3`; the digits are the start of the
sha256 of the settings folder, so the name shows no account or path), and one login's reads never change another's stop
or counts (MG-4198). A login with no file of its own takes over the MG-4108 file `midigenesis-claude-usage-shared-v3.json`
once if that file names it, and ignores it if it names another login; this build never writes, renames or removes it. A
state file that cannot be read (damaged, another schema, no login named) stops every read of that login
(`cli.usage.state_unreadable`) and is left as it is: it may hold a stop or an
extra-usage hold, so look at the usage page at Claude before removing it; the usage is then read once. These files lie in the user's own data
(MG-4858; Windows: `AppData\Local\MidiGenesis\MidiGenesis Studio\claude-usage`), the same folder for the studio, the command line
and the factory. Earlier versions kept them in the temporary folder: a record there is taken over at the first look, of each
value the stricter one counts, and the old file is left as it is. When a login's file is missing although earlier calls were
made, nothing is sent until a usage reading succeeds (`cli.usage.state_missing`, exit 4); typed figures do not replace that
reading, `--auto-usage` or the studio's send window makes it. When Claude Code refused a send for the weekly or the five-hour
limit, that limit holds until its own reset time (`cli.usage.weekly_stop`, exit 5; `cli.usage.five_hour_pause`, exit 4), or
until a later usage reading by the program, or a later reply, shows it below 100%; if the reset time is not known, only that ends it.
A refusal counts also when Claude Code names no figure with it.
Typed figures never do. No song is marked, and `--wait-for-reset` waits for it. The file belongs to the settings folder itself, however `CLAUDE_CONFIG_DIR` is written (slashes, a
slash at the end, a link, on Windows letter case); files that earlier versions named after the text are taken over (MG-4944). A build before MG-4108 uses
`midigenesis-claude-usage-shared.json` (/2), which this build never reads or writes, so an older build can never erase the
stop or the count. Lanes of an older and a newer build do not see each other's counts, so do not run both builds on one
login at the same time. A read's end looks at the shared file as it is then, so extra usage or a rejection another
run wrote during a long read stops this run too; a time in the file more than 60 s ahead of the clock never drops a
note that stops (it counts from now and is written back once), only an allowed reading dated ahead is dropped.
Other unreadable reports (`cli.usage.reader_failed`) are tried again after 3, 30 and 60 seconds. Every usage-log line
names its `auth_mode` (`subscription`, or `api_key_set`). Each record's
`budget` shows `usage_source` `reader`, `usage_before`, `usage_after`, `settled` and `source_documented: false` (the
report text is not a documented interface). Each report run appends one line to `usage-log.jsonl` in the run folder
(interleave: the `--out` folder): the figures or the failure code, never the report text. Only the report's output is
read: Claude Code's stored credentials and settings (`~/.claude`, `%APPDATA%`) are never opened. Without the flag
nothing changes: typed `factory usage` readings only. The Qt-free `midigenesis` refuses the flag (exit 7). A report with
only weekly figures (plans without a five-hour window: no "Current session" line at all) is a valid reading: the
five-hour figure is recorded as not reported (`five_hour_percent` null, `five_hour_reported` false) and the five-hour
pause does not apply, while the 100% weekly stop does; a report without the all-models weekly figure, or with a session
line that cannot be read, still pauses. When a report cannot be read (MG-3773), the runner keeps the text it received
as `usage-raw-<at>.txt` beside `usage-log.jsonl` (at most 64 KiB, e-mail addresses shown as `[email]` and token-shaped
strings as `[token]`), names it in that log line (`raw_file`), tries again after 3, 30 and 60 seconds (each try its own log line with its reason), and only then pauses
with `factory.usage_unknown`, the pause message naming the kept file. An API-key refusal is not retried. Reads of the
report on one machine take turns (a lock file in the temporary folder), so two runs reading at once both get readings.
A program that is ended while it takes the turn can leave an empty lock file; on Windows the next run takes it over when it
is 10 seconds old and no program holds it, on Linux and macOS a person removes it when no run is reading:
`midigenesis-claude-usage.lock` or `midigenesis-claude-usage-shared.lock` in that folder, with 0 bytes (MG-5236). A run that has waited 5 seconds
for another reading says so in one line on the error output and names the lock file.
The studio's own readings keep no text. The studio's factory view writes such a reading to the run's `usage.json` the
same way (MG-3770), and the runner reads a typed `usage.json` with `five_hour_reported` false as weekly-only.

`--gate-ref TEXT` on `factory run`, `rerun` and `interleave` (MG-3771; 1-200 characters, one line) names the gate record
of the running build. Every attempt record carries `build {version, commit, binary_sha256, gated, gate_ref}`: gated true
only with `--gate-ref`. A new run folder also gets `run-id.json` (`mg.factory.run_id/1`) when it is planned; its
`run_id` is copied into every attempt record. run.json and the plan hash are unchanged. The id is
`run-<time>-<first 12 characters of the arm label>-<16 random hex digits>`; a folder planned before the random digits
keeps its shorter id.

#### Song factory: cell charge, estimate and settings (MG-3526)

```text
midigenesis factory cells --run DIR        (one JSON line per planned cell, in cell order)
midigenesis factory cells --check FILE [--json]   (checks such lines; --json also lists the cells of each group)
```

Each attempt record carries a `bench` part (`mg.bench_cell/1`), written before the send and again with the outcome:
`state` (done, stopped, refused, not_run), `charge` (`billed_usd` and its `source`: 0 for the mock, null for the CLI on
the subscription, which bills no single call, null for a route that reports no bill), `estimate_usd` (that one call's
estimate from the route, else null), `settings` (route, model, effort, max_tokens, wall_limit_s, cli_version, sheet,
sheet_sha256, binary_sha256) and `reached_model`. `cells --run` lists every planned cell: a cell with no attempt is
not_run, and a record written before this part existed is read and marked `old` (its state only). `cells --check`
refuses a line missing a field (`factory.cell_incomplete`, naming the line and field) and a cut file (no final newline,
a line that does not parse, or an empty file: `factory.cell_cut_line`); old lines are counted. Neither prints request,
reply or system text, and neither changes the run.

Answers after a safety stop (MG-4164; research's ruling of 2026-12-22: neither a miss nor a normal answer) are their own
group. A run is one arm, so its cells list is the arm's list, and arms are compared through these summaries. `cells --run`
adds `"group":"answered_after_safety_stop"` to the line of an answer (a done attempt, or a retried one that a person
accepted) whose record has the MG-4119 `safety_stop` block or bench mark; for a Claude Code run, an answer without a mark is
decided from its `stream.jsonl`, and when that stream is missing, empty, unreadable or over 64 MiB the line gets
`"group":"safety_stop_unknown"`, never taken as a normal answer. `cells --check` then adds `groups` (the count of each group;
with `--json` also `answered_after_safety_stop_cells` and `safety_stop_unknown_cells`, the cell numbers in file order) and
`without_groups` (`lines`, `old` and `states` over the lines in neither group). Lists without a group give the same bytes as
before. `mg_evidence backend-check` reads the same mark as `safety_stop_group` on a cell record and refuses a unit that mixes
such cells with others (`backend_check.safety_pooled`) unless the unit says `"safety_stop_group": "included"`. Research's
own scripts read these counts; they are not part of the product.

#### Song factory: reported tokens per song (MG-1378)

```text
midigenesis factory song-usage --run DIR [--json]   (one line per planned cell, in cell order)
```

Each line reads `cell N attempts A reported R missing M input S|- output S|- reasoning S|- (K of A) complete|incomplete`.
The figures are the sums of the attempts whose usage was reported; an attempt that reported no usage, has no usage block or
whose record cannot be read is missing for every figure (`-` when no attempt reported it), never 0. Reasoning tokens come
only from the provider's own breakdown, which the runner records as `usage.reasoning_tokens` (records written before this
field have none, so their reasoning is missing). `--json` gives `mg.factory.song_usage/1`: per song `input_tokens`,
`output_tokens` and `reasoning_tokens` as `{sum, attempts, origin: "reported"}` or null, `reasoning_missing`,
`mean_per_reported_attempt` (`{input_tokens, output_tokens, denominator}`, rounded down, over the reported attempts),
`complete` and the attempt numbers in `unreadable`. It reads the run folder only. Exit 0; 2 for a usage error; 3 for
`factory.run` (not a factory run folder).

#### Song factory: the end check of a finished block (MG-1333)

```text
midigenesis factory endcheck --run DIR [--out FILE]
```

Prints one `mg.factory.endcheck/1` line: `checker`, `label`, `plan_sha256`, `route` (a mock block says `mock`), four checks
(`options`, `attempts`, `model_pin`, `artifacts`, each `{pass, failures [{cell, attempt, code, field}]}`), the `tally` of
every planned cell by its last attempt (`replied`, `held`, `refused`, `failed`, `uncertain`, `not_run`, `not_run_pilot` and
`cells`) and `pass`. `options` compares each attempt record's label, assigned route, seed and request hash with the plan
and its route identity with the other attempts and with `envelope.json`; `attempts` names a last attempt still open
(`attempts.open`), a cell with no attempt outside an unreleased pilot or an attempt whose folder is gone
(`attempts.missing`), a record that can't be read in a folder that is there (`attempts.unreadable`), a
`status.tsv` row that differs from the folders (`attempts.summary_differs`) and a `start` line of `events.log` with no end
(`attempts.event_unmatched`); `model_pin` compares the served model with the pinned one (`model.mismatch`) and refuses a
mock record in an arm that is not mock (`model.mock_in_real_arm`); `artifacts` hashes `reply.txt` and `joined.txt` and
compares with the recorded sha256 (`artifacts.hash_mismatch`, `artifacts.missing_file`, `artifacts.no_recorded_hash`; a
path outside the block or naming a holdout is never hashed, `artifacts.path_refused`). Files are only hashed: the report
holds no brief, prompt or reply text. It writes nothing in the block and takes no lock; `--out` saves the same line to a
file outside the block. Exit 0 when every check passes, 5 when one fails (the report is printed first), 2 for
`cli.usage`, `factory.run`, `factory.runner_busy` (a live runner holds the folder) or `factory.endcheck_out` (FILE inside DIR).

#### Song factory: detach, watch and the needs-a-person list (MG-3669)

```text
midigenesis_ws factory run ... --detach          (also rerun; prints the runner's process number and the watch command)
midigenesis_ws factory watch --run DIR [--once] [--stall-minutes 1..240]
midigenesis_ws factory status --run DIR --attention [--stall-minutes 1..240] [--json]
```

One runner works on a run folder at a time: `runner.lock` (process number, start time, host, heartbeat every 30 s) refuses
a second runner (`factory.runner_busy`) until its holder is gone (process ended, or no heartbeat for 120 s); the takeover
is logged. On start a runner marks every send left without an outcome `uncertain` (`factory.runner_gone`), or `failed` when its
stored output shows a wrong login or another fault that stops a batch (above); it is never
resent, only `factory rerun --cell N --pay-again` sends it again. With `--detach` too, such a song, or one with a paid part, is refused
in your window, before the runner starts. Before a song's program starts, one line about the
call goes into the run folder's `provider-calls.jsonl` (MG-1228, no text); when it can't be written, nothing is sent and the run stops
(`factory.call_log_unwritable`). A valid reply gets a receipt (`reply-receipt.json`,
`mg.factory.reply_receipt/1`: run, cell, attempt, request and reply sha256, route; no text) before its record is
rewritten; when the runner ended between the two, the next start checks the receipt and the saved reply and keeps it
(`factory.recovered_from_disk`, not resent), or names why not (`receipt_refused`). Its spend stays counted at the
worst case (`spend: unknown_at_bound`) (MG-1373). `factory post`, `factory record from-cell`, `factory record event --kind result --attempt` and
`factory accept-join` use such a kept answer like any other. `factory rerun --cell N` first says that the answer is stored
(`factory.reply_stored`, exit 2, nothing is sent); `--pay-again` sends the song once more all the same. The same option is the yes for an uncertain song without a stored answer
(`factory.rerun_uncertain`, MG-4409) and for a song that a usage limit stopped after an answer (`factory.rerun_paid_part`, MG-5423). Before that rerun the song
commands refuse such a song and name the rerun as the way on. `--detach` starts this program's own executable once more without
the flag (output in `runner.log`); the Qt-free `midigenesis` refuses it (exit 7). Every guard still applies to the
detached runner. The runner appends `events.log` (time in universal time, kind, cell, attempt, state, code) and rewrites `status.tsv`
(cell, title, state, class, attempts, last_change_utc, next_action). `watch` prints the counts and each new event once,
every 5 s, and ends with 0 done, 3 needs a person, 4 paused or waiting for release, 5 stopped, 6 stalled: when work waits
and no attempt started or ended for the stall limit (default 10 minutes) it prints one `STALL` line and writes
`stall.json`; it never ends, restarts or resends anything. `status --attention` lists every held, uncertain, refused or
failed cell and the run-level items (no consent, no fresh usage reading, a pilot waiting for release, the `PAUSE` or `STOP` file,
a stall, a dead runner, a finished batch below its completion target), each with its next command, and decides none of
them.

Waiting for a usage reset (MG-3910). `factory run` and `factory interleave` with `--auto-usage` take `--wait-for-reset`.
Without it a run ends when weekly usage is at 100% (`cli.usage.weekly_stop`) or five-hour usage is at the pause limit
(`cli.usage.five_hour_pause`). With it the run stays alive and `paused`, with code `cli.usage.weekly_full` or
`cli.usage.five_hour_pause`:

- It waits in the same way for a limit that Claude Code refused earlier and that the login's usage file still holds
  (MG-4858; `cli.usage.weekly_stop` or `cli.usage.five_hour_pause`), also when the figures no longer show it.
- It reads Claude Code's usage report (`-p /usage`, no model call) every 10 minutes; `--reset-poll-minutes` takes 5 to
  120. Each reading is a `reset_poll` line in `events.log` and a line in `usage-log.jsonl`. A reading is never a cell, an
  attempt or a send. During a quiet window (`QUIET`, `gate.lock`) no reading starts.
- While the usage figures are missing (a slow, failed or empty report) the run stays `paused` with `factory.usage_unknown`,
  sends nothing and asks again at the next interval. While the login's failed reads hold every read
  (`cli.usage.folder_limit`), it asks again when that hold ends. When Claude Code names a limit without a weekly figure, the figure is
  unknown: `weekly_percent` is null with `weekly_reported` false, the event says `weekly=unknown`, and nothing is sent on it. `status.json` counts these readings in `waiting.figures_missing`. This
  also covers a run that was refused at the limit and got no report after it.
- An answer that looks like a model reply, or a set API-key variable, ends the wait at once: `factory.usage_unknown`, exit 4.
  The run does not ask again.
- The wait also begins when Claude Code ends a reply with the session or the weekly limit and the reading after it shows a
  reached limit or no figures. A session limit's own reset time (`resets_at`) is waited for before the next reading; a new
  command that finds such a time in the records waits with `factory.session_limit`. In an
  interleave such a reply still ends the command; start it again with the same options, and it waits.
- When a reading says that the login uses extra usage, the run stops (`cli.usage.extra_usage`, exit 5). The login's stored
  usage hold (an extra-usage note or a usage state that cannot be read) is asked again right before each song starts, with
  `--auto-usage` and with typed figures alike, after the check of the program: the song gets a refused attempt with the
  hold's code and nothing is started. Extra usage stops the run (exit 5); an unreadable usage state pauses it
  (`cli.usage.state_unreadable`, exit 4) (MG-4462, tested by `cli.factory_hold_before_start`).
- When both figures are under their limits, the plan and the consent are checked again. A changed plan ends the run with
  `factory.plan_changed`, a consent that no longer holds with `consent.stale`; both exit 4 and nothing is sent. A consent
  holds for 24 hours: approve the same plan again with `factory consent` during a longer wait.
- Then a `reset_resume` line marks the boundary and the run sends only the cells it has not sent yet. An uncertain, refused,
  held or failed cell is never sent again without `factory rerun`.
- The wait ends after 168 hours at the latest (`factory.reset_wait_expired`, exit 4); `--reset-max-wait-hours` takes 1 to
  192. `factory stop` and `factory pause` end it within seconds. `factory status` and `factory watch` show the wait.

A second factory on a second login (MG-3911). Claude Code keeps each login in its own config folder, named by the
environment variable `CLAUDE_CONFIG_DIR`. Set it to the second login's folder (a full path) in a second terminal, then use
`factory plan`, `factory consent` and `factory run` there with a run folder of its own:

- Sends and usage readings both go to that login, so the usage limits are checked against the login that is used.
- `factory consent` prints the folder and records its path in `consent.json`; every attempt names it too. The folder itself
  is never opened, listed or copied: it holds the login's credentials.
- A run whose folder is not the approved one (set against not set counts too) is refused with
  `factory.config_dir_changed`, exit 2, before any program starts. Set the variable back, or approve the plan again for this
  login. When the approval changes during a run, the run pauses with the same code (exit 4).
- A session limit that one login met does not hold a run that you approved again for the other login.
- A relative path is refused with `factory.config_dir_invalid`. Paths are compared as text; upper and lower case count.
- An API-key variable still refuses the run. Without `CLAUDE_CONFIG_DIR` nothing changes.

A model alias in the arm (MG-3909). An arm with `route: cli` may name `opus`, `sonnet` or `haiku` instead of a full model id.
Claude Code then chooses the model when it sends, and each attempt's record names the model that answered (`model_resolved`).
`factory plan` prints a line `model: alias: ...` for such an arm.

- If a later song is answered by another model than the songs before it, the run pauses with `factory.model.resolved_changed`.
  Only a stored `factory consent` accepts the change. When `model-resolved.json` is damaged or missing, nothing is sent
  (`factory.model.record_unreadable`) until the next `factory consent` makes it again from the records of the songs (a folder of that name is moved away by you first; when
  the approval was stored but the file can't be made again, the command says both and fails); when it can't be
  written during a run, no further song starts (`factory.model.record_unsaved`).
  Nothing is sent again. Read the songs, then approve again with `factory consent`; that accepts the new model for this folder.
- An answer from another model family, or from two models in one song, fails with `cli.model_swap`.
- `factory models` lists the model ids found in the installed Claude Code program and the likely model behind each alias. It
  starts no program and sends nothing.

A reply cut off at the output limit (MG-3912). When the last stop reason of a reply is `max_tokens` or
`model_context_window_exceeded`, the song is not finished: the cell is `held`, class `truncated`, code
`factory.reply_truncated`, and is never sent again by itself. The text that came stays in the attempt's `reply.txt`. Read it,
then send the song again with `factory rerun --cell N`; a higher `max_tokens` is a new arm with its own plan and consent.

A reply that Claude Code continued by itself (MG-3912). At the output limit Claude Code can ask the model to go on, and a
second request is spent. The factory ends its own Claude Code process at that moment. The cell is `held`, class `continued`,
code `factory.cli_continued`, also when the last reply ended normally. Its record has a `continuation` block: what showed it,
the number of turns, the rule that was used and what the stream says about each reply. The text of each reply is kept as
`reply-1.txt`, `reply-2.txt` and so on. Nothing is sent again by itself; use `factory rerun --cell N`.

To allow extra replies, put `"allow_continuation": true` into the arm (route `cli` only). Plan and consent show it, and it
changes the plan hash. The process is then not ended. The song is replied when its last reply is complete and its text needs
no guess (`continuation.rule`):

- `one_text`: only one reply holds text; the others hold thinking only.
- `last_alone`: the last reply starts the song again from its header and is a whole song. It is used alone; the earlier text is
  set aside (`continuation.set_aside`) and never added to it.
- `joined`: the next reply repeats the end of the one before, or the split is at a line end. `joined.txt` holds the song. In every
  `PAT` the `BAR` numbers must go up, and no bar may be missing at the seam; only a `PAT` copied from another one may leave
  bars out. The record names the line of each seam.
  Since version 2 this `BAR` rule (MG-4250) counts the bars that the lines before a `BAR` line have written, with or without `BAR` lines:
  the chart reader itself counts, so an `M` line of 28 steps in 7/8 is two bars. `BAR 4` after four such bars is no gap. The same
  `BAR` line may stand twice with only blank lines and comments between, if the part has all its bars (`BARS`, or the places it fills); the seam's note then names the empty `BAR` line that was counted once (MG-4208). The record of a song that the rule took or held has
  `bar_rule_version` 3, and the note of a held song begins with `bar rule 3:`. Version 3 also judges a cut right after a `PAT` line, also when the
  next reply writes that line again; version 2 took a song that lost its bar 1 there. A record keeps the number of the version that judged it and is never judged again by itself:
  `factory status` (`--json`: `bar_rule_version` of the cell), the warnings of the song and `factory reprove` (`bar_rule_version` of a song that the
  rule took, or held until a person accepted it) name that number. Records without the number were judged by an earlier rule, and the readers name none.
  Repeated lines are joined once when the last line was cut off in the middle, when they are drum or `N` lines, or when the
  last bar is written again with the same lines (or its first copy was cut off). The record (`removed`) and the import warning show
  the lines that were taken out. A whole `M`, `G`, `S` or `A` line that comes again can be a second bar, so it holds the cell; so do
  a bar with another line in it and more than one bar again. A `SECTION` line among them can be the same section played a second
  time (Verse, Chorus, Verse, Chorus), so it holds the cell too (MG-4199).

- `one_reading` (MG-4182): the replies meet inside a line, and only one way of joining them reads as a song. The factory builds
  both readings, as sent and with a line break, and turns each whole song into MIDI as `midi-export` does for the run's dialect
  (funk, industrial or mixed; a run with no dialect is not read). A reading counts only when it exports and passes the `BAR` rule
  above and the repeat and drum-line rules. The only reading that counts is taken; when both give the same MIDI bytes, the text
  as sent is taken; when both count and the MIDI differs, or neither counts, the cell is held as below. Digits directly on both
  sides of the cut hold the cell, since a number may be cut in two (research's ruling of 2026-12-22). With more than two replies each seam is decided with the earlier seams as decided and
  the later replies as sent, and the whole song must export at the end. The record names the seam as `inside_line` with its
  `reading` (`as_sent` or `with_break`), the `reason` and 60 characters on each side (`before`, `after`); `factory status --json`
  counts these songs as `joined_inside_line`, so a person can listen to them first. The rule chooses between two readings; it
  does not show that nothing is missing. In a drum pattern the bars that its grid lines cover count as present for the `BAR` rule.
`BAR` lines are judged only at a seam (and the next `BAR` line after a `BAR` line on the seam, or after a `PAT` line that the cut goes through or follows), so a bar written twice across the
cut is held while `BAR` numbers elsewhere are the model's own. A
cut between the CHART line and the SONG line is a seam only when the earlier replies hold a CHART line and no SONG line;
otherwise a last reply with the whole song is taken alone (`last_alone`).

- `restart` (MG-4199): the last reply begins with the very first line of the whole reply and holds the whole song, from a
  `SONG` line to `END OF SONG`. It is taken alone, before repeated lines are looked for, and the earlier replies are set aside;
  without `END OF SONG` the cell is held.

Every other case is held with `factory.seam_unresolved` (rule `undecided`), with both readings named when the seam is inside a
line. A person can accept such a join. `factory accept-join --run DIR --cell N` shows each seam's line with the mark `<<SEAM>>` and the sha256 of the
whole text. With `--author NAME --joined-sha256 SHA` it writes `joined.txt` and `acceptance.json` beside the attempt. The
attempt's own record never changes, and the run's counts keep the cell as held; import, post and the studio then use
`joined.txt`. The texts are put together exactly as they came: a line or bar that both replies hold stands there twice, and when the
earlier reply ended without a line break, the two texts meet on one line.
A song that the runner joined itself can be accepted the same way, to take the words "not by a person" out of its warnings. When the
runner took repeated lines out or added a line break, the text that is shown and accepted is the runner's `joined.txt`; the lines that
were taken out are shown and stay in every later warning. A record of an earlier version that does not hold those lines is refused.

Signs of a lost line (MG-4251). A line that is lost at a cut often leaves a song that still reads and exports. For each song that was
joined, the program looks for five signs in the parts at the cut and names them in the record (`joined.checks`, with the line and a
sentence) and in the warnings of the song:

| Check | Sign |
|---|---|
| `part_length` | the part is not 1, 2, 4, 8, 12, 16, 24 or 32 bars long and fits none of its places |
| `unplaced_part` | a part that isn't at the cut is written, and no section and no other part uses it |
| `drum_rows` | two drum rows of the same bars have different numbers of steps |
| `empty_bar` | a `BAR` line has nothing under it |
| `line_twice` | the same `N` line twice in a row, one drum with two rows in the same bars, or two equal lines at the cut |

By default a sign holds nothing, it is only reported; this stays so until research has repeated its test of the checks with this program.
`"join_checks": ["part_length", "drum_rows"]` in the arm names the checks that hold a song, in the order of
the table; it needs `"allow_continuation": true`, plan and consent show it, and it changes the plan hash. A held song has the code
`factory.seam_unresolved` and a note that names the check; its text is kept as `joined-held.txt`, nothing is sent again, and a person can
accept it with `factory accept-join`. The signs stay in the record and in the warnings after that.

No sign doesn't mean that nothing is missing: the checks find only about half of such losses. They can't see, for example, a lost `M` or `G` line
in a part that still has 1, 2 or 4 bars, a lost drum row when the other rows fit together, or a lost line in a section when every part is still
used elsewhere. Equal `M`, `G`, `S` or `A` lines aren't named, because two equal bars are normal.

At effort `max` a first reply often reaches the output limit before any chart text comes. `factory plan`, `factory ask` and a dry
run therefore print a warning when an arm has effort `max` and not this setting. The plan itself does not change.

Later steps use the song text that the runner chose: `joined.txt` when the record says joined, else `reply.txt`, after its
sha256 was checked. This holds for `factory record from-cell`, `factory record event --attempt`, `factory post` on an
attempt's `reply.txt` and the studio. They refuse with `factory.joined_unresolved`, `factory.joined_missing` or
`factory.joined_mismatch`; the last part is never used in its place. An imported song's `reply.txt` is the whole song and
`reply-last.txt` the raw last reply. A song from several replies is never a first pass (`joined_reply`). Songs that an earlier
version imported from such a cell can hold only the last part: import them again into a new folder. A record that was joined
inside a line or at a line end gives a warning that names the line: nobody has accepted that seam yet, and a line that is lost at
a line end shows in no count. `factory post` on the imported text repeats the warning. The words tell who accepted the join:
`not yet accepted by a person`, `accepted by the BAR rule, version 3, not by a person` (the version in the record; none in older records), or
`accepted by NAME` after `factory accept-join`. The `BAR` rule sees a lost bar only when its `BAR` line is lost too. When the `BAR` line still stands and
only the notes under it were lost, it notices nothing. In a part without a `BARS` line it doesn't notice that the last bars are missing; the check
`part_length` above names this only when the length that is left is unusual, for example 3 bars on 4. It sees no other lost line either, and it doesn't notice a bar written as an `M` or `G` line that
comes twice before the `BAR` line.

An answer that ends with Claude Code's output limit error is `failed`, class `limit_reached`, code
`factory.reply_limit_reached`. The record names the number of replies, the output tokens and whether text came
(`limit_reached`). Text that came stays in `reply.txt`; `factory post` refuses it with `factory.reply_incomplete`, as it does for
cut-off and continued replies. The same settings may well end the same way: choose a lower effort in a new arm. On an arm
without `allow_continuation`, a continued answer that ends this way is held as `factory.cli_continued`. Records of an
earlier version call this case `cli.model_swap`, because Claude Code writes its error under the model name `<synthetic>`.

A reply that cannot be stored (MG-3930). When `stream.jsonl`, `reply.txt`, `joined.txt` or the file of one
reply (`reply-1.txt` and so on) cannot be written, for example on a full disk, the cell is `held` with
`factory.reply_unsaved` and never counts as finished. Its `record.json` names each such file in
`unsaved` and holds the text (for `stream.jsonl` the text of each reply). A cell that failed for another reason keeps its own
code. The run stops before the next send with `factory.reply_unsaved` and exit code 5, also when the cell met the session limit or a
model limit; a weekly, credit or login stop keeps its own code. Make room on the disk, take the text from
`record.json`, and start `factory run` again: it sends only songs that were never sent. When `record.json` cannot be written
either, the cell is uncertain and the run stops with `factory.io`. A song that was next in line but had not started when the run was
told to stop is `refused` with `factory.run_stopping`: nothing was sent for it, and `factory rerun --cell N` sends it.

`stream.jsonl` grows while Claude Code answers, so a long song can be followed. Each time Claude Code goes on after the output limit,
`events.log` gets a line `continuation` with its number and time.

A send that writes nothing (MG-4200). When Claude Code has written nothing at all for 5 minutes since its start, the run prints one line,
`events.log` gets a line `no_output`, and `factory status` shows the time without output in the cell's line (`--json`: `no_output_seconds`).
At the first output after that the run prints one more line, `events.log` gets a line `first_output`, and the status no longer shows it.
Text on the error channel is not output. The message changes nothing: the program is not stopped before the time limit, no exit code
changes and nothing is sent again by itself, because the request may have gone out. You can wait, or end that one Claude Code program
yourself; the run then records how the send ended, and only `factory rerun --cell N` sends the song again (with `--pay-again`
when the song is uncertain). The first request may already
have been counted, so `factory rerun` can cost the song a second time. The `STOP` file prevents new sends; it does not end a running one.
Other Claude Code programs may be running on the same computer, for example your own sessions, and the run doesn't print the number of
its own one. The right one is a child process of the run: its parent process number is the `pid` in `runner.lock`, and it began right after
the `started_at_utc` of the attempt's `record.json` (that time is Coordinated Universal Time (UTC), Windows shows local time). A tool that shows the parent of a
process, such as Process Explorer, can find it. With more than one song at a time there are several; take the one with the start time of the
silent song. If you are not sure, wait: the time limit ends it.

A send the runner is still making (MG-3772). While a live runner holds `runner.lock` (the rule above: on this host its
process with the same start time and a fresh heartbeat; on another host a fresh heartbeat; an unreadable lock counts as
held), `status`, `watch`, `status --attention` and the runner's own `status.tsv` show a cell whose latest attempt is
still sending as `sending (live)` (JSON: state `sending`, class `live`, next action "the live runner is sending this
cell; wait for its outcome (do not rerun)"). It is not listed as needing a person, `watch` counts it in flight for the
stall alarm, and `status --json` gains `runner_live`. Only with no live runner does such a cell read uncertain with the
`factory rerun --cell N` advice, as before (the rerun then needs `--pay-again`). `factory rerun` on a run whose runner is alive is refused
(`factory.runner_busy`) before anything is sent.

Unattended safeguards (MG-3675). Each lock take raises an ownership `epoch` in `runner.lock`; a stale claim is taken by a
rename that only one runner can win, and the lock is read back before any send. A runner whose lock now names another
owner sends nothing more, never heartbeats, removes or rewrites that lock, and stops (`factory.runner_superseded`, exit 5).

A lock that another program holds open is no takeover (MG-5245). A song starts only when the lock was just read with this runner's name and was
renewed less than 90 s ago. Otherwise no new song starts, the songs under way go on, and the runner tries again. After 5 s it says so
(`lock_wait` and `lock_free` in `events.log`); after 120 s it stops with the file's name (`factory.lock_held`, exit 5). A lock
that is gone stops the run at once (`factory.runner_lost`, exit 5). A song that was already booked waits in its place; when the wait is too
long it isn't sent; make it later with Rerun, or with `factory rerun --cell N`. The folder of an attempt is made in one step before its send: when it
is there already, another runner has started that song, and it isn't sent again (`song_taken`). When `events.log` or a
song's folder can't be read, nobody can tell whether the next song was started before; the run waits in the same way and then stops
(`factory.log_unreadable`, exit 5). No song starts while another program holds `consent.json`
(`consent.unreadable`): "`{folder}\consent.json` can't be opened now, because another program has it open; nothing was sent. Start the run
again when the file is free."

`consent` also records the CLI version, the program's sha256 and the time; before each CLI send the consent must still
match the plan, the CLI version the route reports and the running program, and be younger than the age limit
(`--consent-max-age-hours 1..168`, default 24), or the run pauses (`consent.stale` with the reason). After each CLI send the
runner asks the usage source again: the attempt's `budget` gains `usage_after` and `settled`, and an unsettled receipt
pauses the run (`factory.usage_unsettled`); a typed-in reading never settles, so a typed-in run pauses after each send. A
reading is fresh only when no send started since it was taken (`sends_seen`, a per-send count, not wall time). A reading
from the Claude Code `/usage` text is recorded as `cli-usage-text` with `source_documented: false` (owner decision 218);
a stale or missing reading is always a named refusal, never a send. Recovery of a send left without an outcome writes
`recovery.json` (`mg.factory.recovery/1`) beside the attempt record, which is never rewritten. With a quiet folder
(`--quiet-dir DIR`, else `MG_BUILD_TOKEN_DIR`), no send starts while `QUIET` or `gate.lock` is there; the wait start and end
are logged (`quiet_wait`, `quiet_end`, in US Eastern time). Known limitation: on Windows a call's child processes started
in the moment before the call joins its job object may outlive the call; the hung-call drill shows the tree still ends.

Completion (owner decision 207): `run`, `watch` and `status --json` report delivered cells (state `replied`) of all
cells per batch: `completion: delivered D of N (P%); target T% attended|unattended: met|below`. When the program itself joined some
of these songs from several replies, the line goes on with `; J of them were joined from several replies and not yet accepted by a person`;
`status --json` has the number as `completion.joined_not_accepted` (0 without such songs). `factory accept-join` takes a song out of this count. A `--detach` runner is
unattended (target 80%); any other run is attended (95%). One run folder holds one arm and never mixes arms (decision
208); a run folder inside `MidiGenesis-out` is refused (`factory.out_repo`) before anything is written. `--detach` plans
or checks the folder first, so a wrong folder is refused at once.

#### Song factory in the studio (MG-3661)

The studio's **Song factory** tab (Composer) drives the same commands with the same runner and records; it is not a
second path. **Briefs** makes, imports, checks and saves a brief pool (`factory pool`, never overwriting a file);
**Sheets** shows each brief's exact outbound text; **Run** chooses the arm and pool files, makes the plan (Alt+M, as
`factory plan`), approves that plan once (Alt+W, as `factory consent`), takes the usage reading (Alt+U), starts
(Alt+B), pauses (Alt+S), continues (Alt+C), stops (Alt+O) and reruns one held, failed, refused or uncertain cell on
request (Alt+I, as `factory rerun`), with per-cell state, code, next action and tokens; **Songs** lists the song folders,
records listening notes and decisions and rebuilds the MIDI. Nothing is sent before the approval on a guarded route, and
closing the studio during a run asks, sets the stop flag and waits for the runner.

##### Plan scaffold from a registered step (MG-3648)

```text
midigenesis experiment scaffold --parent parent.mgchart --step step.mgchart --lead CLAV --kit symbolic --mix symbolic --out plan.json
```

The command compares the parent and the step lane by lane and section by section, as
`midigenesis chart-extract CHART --lane LANE --section N --boundary-policy preserve` lists the notes, and writes a new
plan (`--out` must not exist) with one choice (`--id`, default `step`) whose `bundle` holds one item per changed note:
`lane` (lane code), `section` (1-based, in the order of the chart's `SECTION` lines), `index` (1-based position in that
extract) and only the fields that changed among `pitch` (0..127), `start` (ticks from the section start), `duration`
(ticks) and `velocity` (1..127). The reference pins the parent chart and MIDI by path (relative to the plan) and
sha256; the MIDI is `--parent-midi`, else `parent.mid` beside the chart, else exported beside the plan. `lead` is the
lead lane code, `lead_section` defaults to the first changed section, and `lane` and `section` are the first changed
lane and section (defaults for edits that name none). `weights` defaults to `--dialect` (default `funk`); the plan's
budget is one worker and 300 s. `kit` and `mix` must each be a 64-hex lowercase sha256 of a registered kit or mix, or
`symbolic` (no audio staged); anything else, for example `none`, is refused with the allowed forms and nothing is
written. The plan carries a `$fields` block with these descriptions; the runner accepts and ignores it.

A step that adds or removes notes in any lane and section, changes locked notes, has another number of sections,
equals its parent, differs from it only outside note values (nothing to write as an indexed edit), or changes more
than 4096 notes is refused (exit 2) with the lane and section named; use a lane
replace for added or removed notes. Unless `--no-verify` is given, the command runs the plan in a scratch workspace
(`--max-wait` bounds the pressure wait) and prints a `mg.experiment.scaffold/1` report: `reproduced` is true only when
the candidate chart's sha256 equals the step's, false with both hashes otherwise, and null with the runner's `stop`
when the run did not finish. Exit 0 when reproduced (or with `--no-verify`), 3 otherwise. The plan file is kept either
way.

#### Experiment lifecycle, replay cache and report

`midigenesis lifecycle` runs a declared `mg.experiment.controller/1` plan for one three-digit title: its question, the
parent pair (and the trusted original when the parent is a private step) and a graph of steps. Each step has an input
digest, ordered `when` edges (`{"step":"A","predicate":"loss","polarity":true}`), and optional `required`, `control`
with an `expect`ed predicate, linked `group` and `audio` (the exclusive DAW lease). The plan is refused before anything
runs when it has a cycle, a dangling edge or an unknown predicate.

```text
midigenesis lifecycle run PLAN.json --workspace DIR --observations OBS [--catalogue CAT] [--memory-root ROOT] [--workers 1|2] [--cache CACHE]
midigenesis lifecycle status|cancel|inspect DIR
midigenesis lifecycle credit DIR VERDICT.json
midigenesis lifecycle report DIR... --engineer-hours 3 --elapsed-hours 1.5 [--qa-hours 1] [--starting-strict 001,002]
```

A verified true condition runs its child, a verified false one skips it with the reason, and an unknown one (a failed,
timed-out, cancelled or malformed parent) leaves it unresolved; a failure is never a measured loss. Receipts make resume
exact: rerunning the same plan reuses every valid receipt and runs only what is pending, and a changed plan or parent in
the same workspace is refused (`experiment.stale_plan`, `experiment.stale_parent`). `run.json` names the last good pointer, `last_good`: the newest step whose receipt was written, read back and verified. After a pause, an overload or a crash, the resume restores from it (`restored_from`); if that receipt no longer verifies, it falls back to the latest step in declared order whose receipt still does. `result.json` has no times, so one
and two workers give the same bytes; times, CPU and cache use go to `metrics-<n>.json`. `inspect` decides completion from
the records, never from the exit code. `--catalogue` holds one lease per title, so a second workspace cannot write the
same title; `--memory-root` applies the MG-3609 9A rotation (a resumed run does not spend the follow-up twice). The run
starts serial and admits a second worker only with measured headroom (run it through the build-token wrapper and pass
`--token-held`); QUIET or low scratch pauses it. The run only proposes (`proposal.json`); `credit` needs an
`mg.accept.verdict/1` `strict pass` verdict from accept.py for the same pair (`hashes.final`), whose `rules_stamp` contains every `+` part of the required stamp (owner decision 147; `--rules-stamp`, else `MG_RULES_STAMP`, else `128-142+RG7`; a superset passes), and never moves a pointer. `--cache` reuses complete results
whose full key matches; damaged entries are quarantined. `report` partitions requests, keeps denominators apart and
withholds any forecast while a rate is zero or unknown. A supplied observation may carry `edit_size` (accept.py's
fields); the report then lists it beside each gain with a per-chain total and points per 100 changes. It is reporting
only (owner decision 144) and never changes a ranking, proposal or verdict. A supplied observation may also carry the
MG-3627 guard's `audibility` record (or `detail.audibility`); when its outcome is not `ok` the step is refused, never
eligible or proposed, with the cause `experiment.audibility: N velocity cell(s) without a passing MG-3627 guard; first
...` (MG-3629 amendment 001). With `--catalogue`, credit is also counted once per title across workspaces in
`CAT/credits/<title>.json`: the same plan and step from another workspace returns the same credit, and any other key
for a credited title is refused (`experiment.credit_held`).

The revision store behind private selections (journal, generation-checked atomic pointer, recovery and a rebuildable
SQLite index, MG-3632) is used through `midigenesis revisions`. Run `midigenesis revisions` without more words to see its
commands.

#### Title memory and rotation

`midigenesis memory` keeps one record per title: the trusted original O
(source and credited MIDI SHA-256), every private step built from it, each
question asked, whether the one follow-up was used, how each question
closed and what reopened it. Records are found by content digests, so a
renamed attempt, a branch or a restart reaches the same record. The folder
is `--root DIR`, else the `MG_ROOT` environment variable; it holds
`journal.jsonl` (append-only, the record) and `index.json` (rebuilt from
the journal with `memory rebuild`).

```text
midigenesis memory original 004 --source-sha256 SHA --midi-sha256 SHA
midigenesis memory check 004 --question "Is the backing too long?" --parent-source SHA --parent-midi SHA
midigenesis memory open 004 --question "..." --parent-source SHA --parent-midi SHA
midigenesis memory close 004 --route R3 --outcome zero_gain --reason "no crossing"
midigenesis memory import-steps C:/path/to/music-work/ledger
```

`check` answers allowed (primary, follow_up or reopen), resume (the
question is still open) or refused (exit 7) with a code. After a question
closes without gain, the next different question must be the one
follow-up (`--follow-up --observation TEXT`); after that the title
rotates (`memory.rotate`) until `--evidence SHA` declares a new input.
Asking a closed question again on the same parent, or on a private step
below it, is refused as `memory.repeat_closed` with the earlier route.
A title is never retired. A private step never becomes O, and
`complete --route ID` records a proof or repair without counting a new
trial. `import-steps` reads Music's step ledger (steps.tsv, revoked.tsv,
store/) without writing it and prints the counts; importing again adds
nothing.

#### Unattended private review

Use Python 3.12 or newer with the packaged Review35 readers and queue
scripts. The input is a list of **existing** credited reference pairs and
manually supplied linked choices. No generation, models, installation,
owner rating or album changes. The default command runs comparisons
alone. It neither starts a DAW nor changes the trusted version.

```text
python -I -B review_queue.py titles.json --workspace D:/Private/run01
```

Create a fresh local workspace for each build. Repeating the same command
there checks the pinned inputs and saved result hashes and resumes.
New comparisons use two worker processes by default. Set `--workers 1`
when two Music sessions share the machine, or choose up to six after
measuring capacity. Each worker runs the native tools for a different
title. A fully cached replay skips process startup. The parent writes
decisions in input order and drains outstanding score jobs before host
work. One renderer holds the shared lease. Dispatch pauses when the `QUIET` file exists, under
sustained CPU pressure or low memory or disk. Missing CPU telemetry
falls back to one worker. Use one writer per workspace and the same
workspace for every revision of a title. Never point it at the album.
An incomplete queue with pending titles exits 3. A malformed queue or
workspace exits 2. Individual title failures retain the parent and
continue. Check `failed` and `reasons` even on exit 0.

```json
{"schema":"mg.shadow/1","titles":[{
  "id":"001","source":{"path":"parent.mgchart","sha256":"SOURCE_HASH"},
  "midi":{"path":"credited.mid","sha256":"MIDI_HASH"},
  "edits":{"path":"choices.json","sha256":"BUNDLE_FILE_HASH"},
  "kit":"KIT_DIGEST","mix":"MIX_DIGEST","dialect":"funk","weights":"funk",
  "lane":"EP","lead":"EP","section":5,"lead_section":5,"seconds":90,
  "question":"Does the existing reply remain clear on its return?",
  "anchors":["opening","pickup","last release"],
  "plan":{"goal":0.9,"all_lanes":["start"]}
}]}
```

Replace placeholders with actual hashes. Paths are local and relative
to the queue file or absolute. Use 1–200 unique title IDs. The edit file
is a JSON array of 1–256 objects with only `bundle`, each containing
1–4096 explicit existing-event edits in linked review format. Put each
single comparison and its combination in separate entries against the
same parent. An individually losing change never vetoes a valid group.
For a new experiment use a fresh ID for each different title, and retain
the title ID for the same song. Use the current immutable private pair
as the next parent after a switch.

The inline `plan` carries the actual locks, protected events, stops,
timing links, windows and ranges. `anchors` and `question` describe the
experiment only. They cannot lock notes. Pin each optional patch profile
in `plan.profiles` by path and digest. The primary comparison uses both
scores at full precision, the fixed lead, known term sets, gates, credit,
reader and ordered tracks. It keeps exact linked evidence without waiting
for per-event attribution. A chart score must be strictly above 0.90 and
both gains must exceed 1e-9. The two scores share measurements.
Conditional ceilings in the report assume the listed constraints, and
never justify reducing velocity or weakening protections.

Read `report.json` for counts and per-title outcomes.
`peak_scratch_estimate_bytes` uses sampled high water marks for each
worker, summing the largest concurrent capacity and comparing it to
the host workspace maximum. This includes temporary review files
and retained outputs present during sampling. It is an estimate.
`related_questions` references recent experiments sharing kit, mix,
lead and profile. Follow each linked memory to its input and primary
receipt for the original event IDs, objective and timing assumptions.
Only a question is carried over. A related trial cannot authorize
a change or establish a new outcome. Each checkpoint
contains the question, original input bindings, primary receipt, comparison
manifest, measurements if any and a content-addressed memory of both
successes and failures. Exact exports share a shortlist slot. Distinct
ties survive. Compare contact durations and worst regressions in memory,
then follow the manifest to affected events and MIDI cues. The native
comparison folder label `recommended` records score order only. A
`comparison-NNN` pair is private and below threshold. Neither label
changes the selected version.

**Optional audio stage**

Freeze an `objective` on the title before evaluating any choices.
For example, window times below are in song seconds. Cue pairs are
offsets relative to that window. Set them from the supplied performance.

```json
{"metric":"attack_db","minimum_db":1.0,"setup_sha256":"FROZEN_SETUP_HASH",
 "windows":[
  {"role":"control","start":10,"seconds":1,"attacks":[[0.1,0.2]],"rests":[]},
  {"role":"pickup","start":11,"seconds":1,"attacks":[[0.2,0.3]],"rests":[]},
  {"role":"changed","start":12,"seconds":1,"attacks":[[0.2,0.3]],"rests":[]},
  {"role":"decay","start":13,"seconds":1,"attacks":[],"rests":[]},
  {"role":"stop","start":14,"seconds":1,"attacks":[],"rests":[[0.3,0.8]]}]}
```

Use one objective per title. `attack_db` measures stronger matched attack
energy, `rest_db` lower rest energy and `stem_margin_db` greater
1–4 kHz target margin against backing. The last requires aligned
target and backing stems. A mix cannot establish individual note
audibility. Use separate calibrated responses or isolated probes for
unmeasured or changed instrument responses.

With an objective and qualifying choices the queue writes
`render-request.json`. It includes the reference and up to three
distinct finalist MIDI bindings, ordered event positions, actual
controller context and required isolated probes. An operator-supplied
receipt beside it can be consumed on resume. The optional dedicated host
is configured separately from title data. No host is bundled with the
generic queue. Keep the private setup and its licensed assets local.

```json
{"host":{"path":"D:/Private/host.py","sha256":"HOST_HASH"},
 "setup_sha256":"FROZEN_SETUP_HASH","lock":"D:/Private/one.lock",
 "seconds":1800,"rate":44100}
```

Use a trusted machine-specific adapter with a frozen offline configuration,
verified kit, plug-ins, gain, routing, input identities, controller and
trigger mappings, a dedicated private desktop and kill-on-close ownership
of every process. Only the operator can provide this code. The configuration
digest and host digest must match. The lock file must already exist.
Do not wrap the queue in another acquisition of the same byte lock.

```text
python -I -B review_queue.py titles.json --workspace D:/Private/run01 --renderer config.json --renderer-sha256 CONFIG_HASH --validate-renderer
```

Validation invokes only `host.py --validate ABSOLUTE_REQUEST` and requires
a zero-WAV, no-launch receipt. Omitting `--validate-renderer` with the
two renderer flags explicitly enables the configured host. It receives
only the absolute request path and owns its fresh disposable scratch.
Return 75 for a transient fault. The adapter retries that or a timeout
once, under the same exclusive lease. Keep persistent evidence outside
the temporary working directory. An interrupted or failed dispatch with
no complete receipt is retained for diagnosis without another blind launch.

The normal no-host command has a zero render budget. When separately
enabled the default budget is **one finalist for the entire invocation**
and one per title. `--render-budget N` limits total finalist slots,
`--max-finalists 1..3` limits slots per title. Unresolved shortlists
over budget retain the reference. Each finalist needs two passes plus a
reference pair unless validated cache entries match. The working span
including preroll is at most 12 seconds, with up to eight isolated
probes per title. Keep all changes in declared windows. Reference cache
identity includes the host, setup, kit, mix, rate, exact MIDI, objective
and windows. All reused WAV hashes are checked.

Write `render-response.json` atomically with schema `mg.evidence/1`,
`request_sha256`, `setup_sha256` and `takes`. Key takes by exact MIDI
SHA-256. Each value is two independent pass objects with absolute
`wav`, `sha256`, `midi_sha256`, `kit`, `mix`, `origin`, unique string
`pass_id` and `setup_sha256`. Origin is song time at sample zero. Include
`target_stem` and `backing_stem` in the same binding format and pass when
needed. Preserve `cached_reference` verbatim. Key `isolated` by finalist
MIDI digest. Each array follows request probe order with the exact
`event`, compensated `trigger` and isolated WAV `binding` covering the
attack and next half second. A missing calibrated trigger requires a
pinned host preflight matching the edited tick, actual trigger and
controller state. The host reserves two seconds of preroll inside the
12-second span. Include both edges of moved attacks and releases in
changed windows. Use matching stereo integer audio samples and local
FFmpeg. Missing, stale, silent, clipped or contradictory evidence retains
the reference. Neither a local meter nor an isolated signal is a claim
of artistic quality.

Only `--select-private` enables the workspace pointer. A winner must
beat repeat noise and the predeclared floor in its weakest window,
survive all protections and separate from other finalists. Ambiguity
keeps the trusted version. The queue reads back the selected pair with
the pinned reader and verifies the current parent and every file hash
around the switch. It preserves the previous pair and a recovery journal
in `title-*/`. Restart the same queue to recover a pending switch.
Nothing writes to an installed song, owner project or external service.

#### Private catalogue registration and calibration

Use `register_queue.py` to check the 200 supplied pairs in the installed
baseline CSV against the assignment CSV and private inventory. Pass
`--baselines FILE --baselines-sha256 HASH --assignments FILE`,
`--inventory FILE --inventory-sha256 HASH --reaper KIT_ROOT`,
`--ranges-sha256 HASH --workspace NEW_DIR --workers 2`.
The examiner checks hashes, MIDI credits, 28 ordered chunks, the selected
lead, both scores and hard gates with the packaged native reader.
The registration report binds kit, levels, offsets and per-title mix
assets. It does not authorize playback or publication.

Pass the printed report path and digest to the calibration command.

```text
python -I -B calibrate_queue.py --references FILE --references-sha256 HASH --workspace NEW_DIR --session
```

The default pass creates requests without launching REAPER. Each
missing or low-response track/key gets one deterministic probe from
a supplied event. `--all-keys` includes previously measured keys.
One trigger observation cannot establish audibility at other velocities,
controller states, articulations or mix settings. The originals are
never edited. A single session groups up to eight requests per batch
and records each response separately. The host must check the exact
MIDI identity, setup, timing, controller state, routing and trigger.

For offline staging add `--renderer CONFIG --renderer-sha256 HASH`,
`--validate-only` and `--batch-budget 44` for a 44-batch set.
The private host receives `--validate-calibration-set SET_FILE`.
Leave activation disabled during staging. Only a separately authorized
operator may enable `--calibrate-set` by omitting `--validate-only`
with a positive budget and a pinned private host. The host and queue
share the one renderer lease. Use the approved host timeout including
shutdown. Retain the original tool directory and workspace for resume.
Returned jobs are verified again. A partial set can resume the missing
jobs under a new set digest. An interrupted session with no output
cannot auto-relaunch the same set. Unknown results never count as
measured silence or successful activation.

Each batch receipt `calibration-response.json` binds the request digest,
setup digest and ordered probe identities. The reader verifies 24-bit
stereo audio samples at the expected sample rate, rejects clipping and flags low
levels. Use `report.json` for per-title key coverage and evidence.
`pending`, `staged`, `unavailable` and `returned` are separate states.
Check the per-probe results and errors as well as the process status.

On review restart a damaged context triggers native re-verification.
A memory digest mismatch refuses the title. Physically identical chart
and MIDI pairs share one stored copy. Their request numbers appear in
`aliases`. Equal scores with different MIDI remain distinct.

Inspect a running set with `calibration_status.py SET_FILE --sha256 SET_HASH
--setup-sha256 SETUP_HASH`. Use `--detail` for event identities and
`--coverage` to distinguish a measured event on its source title from
the same trigger on another title. This command reads completed
receipts without taking the renderer lock. It exits 3 while pending
or 2 on invalid evidence. Its sample peaks are independent of the final
true-peak and clipping checks. After the host exits, pass `--receipt FILE`
with the completed session report and `--export NEW_DIR`. The verifier
compares the request order, measured event IDs, WAV hashes and sample peaks
to the final receipt and checks the original event timing, velocity,
controller state and trigger against each registered MIDI. The output
contains a title table, an event table, a JSON record and checksums.
An incomplete or conflicting receipt cannot produce a completed export.
The event table shows expression (controller 11) at the attack, the first later expression change
and the range during the half-second measurement. A quiet opening of a
long expression swell leaves its later level unknown. Keep the measured
peak and that caveat together. Never blacklist a trigger from this
single observation.

If an isolated launch fails before producing any audio, preserve
its records. `recover_calibration.py` requires a corrected host digest,
the exact prior marker digest and a full dry validation. It refuses
sessions with any completed or ambiguous output. It defaults to
validation only. A separately authorized operator must confirm the
empty result and use the original approved set for recovery. Never
clear a marker or replace an existing receipt to start another run.

#### Review35 reader checks and instrument coverage

Run `midigenesis midi-export FILE.mgchart --dialect funk --reader-check`
to compile in memory without writing MIDI. Use the matching dialect and
supply the original `--credit` to compare credited export hashes. This
check refuses `--out`. It prints the source and MIDI hashes, running
executable hash, preview identifier, ordered lanes and minimum reader
required by the order annotation. A null minimum means no such annotation
was found. It does not certify compatibility with every older reader.

`suggest` and `chart.suggest` include the running reader under `reader`.
Compare `executable_sha256` against the approved executable. A null digest
means the running image could not be verified. `scope_reads` counts unique
extractions and reuse within this request only.

The delivery manifest and summary include `minimum_reader` and
`ordered_lanes` for the actual handoff, including the original on
abstention. Each retained candidate lists its own requirements.
For ordered inputs the reviewer compares preflight hashes with the
pinned binary, source and exported MIDI. All readers of an ordered
chart must support Review34 or newer.

`patch_coverage` separates written keys from measured trigger responses.
Without a patch, `unmeasured_written_keys` holds pairs of written key and
attack count. No transposition is inferred. For supplied patch maps,
`other_keys` groups unmeasured, ambiguous, blocked or below-floor attacks
by written and trigger key. A mismatched calibration leaves the trigger
unknown. Only matching velocity bands with a supplied floor can establish
the measured count. This is independent of nominal ranges and does not
establish audibility.

#### Review34 protected order and fixed intervals

The original MIDI writer orders simultaneous note messages by the first
appearance of each pitch anywhere on the track. Changing one early
note can therefore reorder a much later chord.

On a verified same-tick permutation in preserve mode, the chart writer
can retry once. It records the original pitch order in the edited
`TAKE` as `preserve order COUNT KEY ...` before the usual note tuples.
The list holds up to 128 distinct keys. Previously unseen keys follow
in first-appearance order. One declaration per lane is allowed. The
retry must recompile, preserve all protected messages in order, and
pass the same readback as any edit. The original refusal stands if
it fails. No order directive is added to a normal successful edit.

**Compatibility.** An ordered take requires Review34 or newer readers.
Keep all tools on the same build when checking a resulting chart.
Earlier readers can reject this syntax. Keep original files and earlier
comparison histories with their matching build.

Suggest reports a separate `protected_timing` bound when the plan
globally locks starts. Each pair of consecutive top attacks moving over
two semitones counts once only if all keys at both ticks are pitch
locked. This avoids counting a chord whose top key could change.
The estimate assumes the same attack population and the same known
terms as `fixed_timing`. It subtracts the larger of two and the forced
nonstep count, divided by the number of intervals, from the optimistic
weighted sum. It does not add the two penalties together. The first
16 verified tick pairs are included for inspection.

#### Review33 timing and dynamics checks

In a linked bundle, use `start_delta_ms` and `release_delta_ms` for
signed offsets from an original attack or release. These replace the
corresponding tick fields. The closest tick is chosen on the full
tempo map. A start-only edit retains duration in ticks. Include
`release_delta_ms: 0` to keep the original end instead. Conflicting
controls and times outside the section are refused. See actual motion
in each changed event. MIDI ticks remain the source of truth.

Use `velocity` or `velocity_delta` for supplied manual levels. The
absolute range is `plan.velocity_limits`. A relative limit fits under
`plan.motion` as `max_velocity_delta` on a lane or the wildcard.
The compact report includes `velocity_before`, each row's
`velocity_after`, `motion`, `metric_delta` and `patch_check`. Supply
separate choices to compare timing, levels and both together.

Optional `plan.timing_links` is an array of objects with `kind`, `from`
and `to`. Both endpoints name an original lane, section and one-based
index or verified event ID. A `unison` preserves equal absolute starts.
A `gap` preserves the original nonnegative release-to-attack gap in
ticks. Removing a linked endpoint refuses the choice. Pair additional
voices to the same original event for a larger group. Set
`keep_beat_slots` to preserve the written bar and beat of each changed
attack. Set `keep_control_order` to reject movement across or onto a
controller or bend, including movement off an exact contact. Explicit
stops and existing locks still apply. Use the full plan on Review.
Suggest accepts only locks, all_lanes, kit and patches.

Suggest's `fixed_timing` is conditional on the measured nine-term
chart profile with relative weights summing to 13, known leap recovery,
unchanged meter, attack ticks, pitched population and lead. With N top
attacks, retaining a leap costs at least 2/(N−1) weighted units. Two
nonsteps already lose that much step share. A sole leap also makes at
least one interval four-gram unique. The remaining adjustable terms
are optimistically ideal. Bounds use 0–1 scores. The minimum integer
span clears the requested strict goal only under that relaxation.
Null means no allowed span clears it. The P5 indicator uses a cutoff
of 8 and assumes P95 can reach 127. This does not establish audibility.

#### Review32 comparison evidence

Linked review reports `qualifying_leaps` and `last_leap_tick` before and
after each scored choice. A qualifying move exceeds four semitones on
the pinned top line. See `lead_diff.last_lost_leap` and `coverage_changes`
when a metric disappears despite unchanged weighted coverage.

`semitones` compares actual MIDI gate overlaps between distinct pitched
tracks against the original. A contact is keyed by track pair, lower
key and half-open overlap ticks. A changed window counts as one cleared
and one introduced. Up to 24 longest new windows are shown with
tempo-aware seconds and milliseconds. Channel 10 percussion is excluded.
The scan abstains above 50,000 contacts. This is evidence for listening,
not a scoring term or an assertion of audibility. Protected differences
also include up to five original same-tick note messages. Editable
references are null unless resolved against an extracted original scope.

Native `suggest` and `chart.suggest` return `form` with section limits,
declared mutes (local sixteenth steps within each named bar range)
and `TAKE` lanes. Bar ranges are one-based and inclusive. Mute steps
are zero-based half-open ranges in 120-tick sixteenths per bar.
Written steps 10–16 become [9,16) and 16–16 becomes [15,16).
An open end may appear as 999 and is capped at the bar end.
The last form tick does not guarantee that all notes have ended.
`gate_gaps` lists up to 2048 absolute tick windows with
no active MIDI notes. The measured windows include short gaps and do
not identify intent, pedal sustain or effect tails.

#### Review31b protected differences

A refused protected MIDI comparison now includes `first_conflict` in
the delivery decision and `inspection.failure` in the review row.
For unavailable partial reversions, look under `inspection.unavailable`.
The native before/after events describe the failing step. A linked
step can start from an intermediate revision.

`original` checks the before-event against the original track chunk,
including its tick, channel, message type, key and velocity. Positions
are one-based among note messages at that tick in physical MIDI order.
The after-event positions refer to that same original tick. A null
position list means the comparison could not be made. An empty list
means no exact match. Presence does not prove the entire earlier track
was identical. Unsupported events and missing reference tracks remain
unavailable. The refusal and scoring rules are unchanged.

#### Review30 batch editors for supplied performances

Choose one action under `policy` on `chart.morph` or use the same
object with `chart-morph --policy`. A supplied linked bundle can use one
policy per lane and section. Omit indices to edit the entire editable
selection. The action runs directly on existing notes and needs no seed,
strategy call or separate match filter. Inspect `event_changes` and
`omissions` before accepting. Each uses the original one-based indices.

| Policy | Action on the selection |
| --- | --- |
| `ax_register_exchange: [low, high]` | Exchange two 12-key bands starting at low and high in one pass. The starts must be 12 or more semitones apart, share a pitch class and be in 0–116. Other keys stay fixed. |
| `motif_fragmentation: [first, count]` | Keep this one-based range of selected attack times. Remove other selected notes. All selected notes starting together count once. Optionally add `transpose` in the same policy to shift the retained group by −48 to +48 semitones. Original start ticks and rests remain fixed. |
| `tr_dropout: [tick, minimum_key]` | Remove selected attacks at or after the section-local cutoff whose original key is at least the supplied minimum. Notes already sounding across the cutoff keep their releases. |

These manual variants do not run the catalogue's composition routines.
They have no randomized settings. Use them separately from other policy
actions. Pitch edits and register dropout require pitched tracks. A trim
without transposition also accepts percussion. Emptying the entire
editable section is refused. All existing locks, motion and MIDI checks
still apply. In particular, motion limits cannot verify a removed note.

See `policy_editors` on `chart-morph --catalog` and
`manual_catalogue_editors` on `morph.opportunities`. The latter reports
enabled actions among the chosen catalogue IDs. It does not certify
that a particular scope is editable. The 175 performance profiles and
the manual catalogue actions have separate interfaces.

#### Review29 manual edits on the pinned lead

In a supplied linked bundle, set `select` to `lead_moves_over_two` on a
section of the pinned lead. Specify one `policy` containing either a
signed `transpose` or explicit `map_keys` pairs. Optional `indices`
intersect the original editable positions. Bind `scope_sha256` when
available. The selection is available through `morph.py --edits`,
`chart_review.py`, `deliver_review.py` and the linked MCP review calls.

Selection uses the verified original top line across section boundaries.
It targets only the highest attack after a move larger than two semitones.
Repeated pitches and sustained notes add no moving intervals. A crossing
note remains read-only context. Each linked section uses the same original
line before any edit. A missing match, wrong lane, stale scope, invalid
index or change to a locked field refuses the choice. Inspect the actual
event changes and the recomputed lead trace before accepting anything.
The selector does not infer replacement pitches or optimize the score.

#### Review28 fixed-lead step diagnostics

`suggest` and `chart.suggest` include a read-only `stepwise` trace.
Count only the highest attack at each exact tick on the pinned lane.
A held note adds no new attack. Equal consecutive keys stay in the
line but contribute neither a step nor a move. Steps are moves of one
or two semitones. No moves means an unknown share. A bar filter narrows
examples only. The whole-song denominator and neighbors stay intact.

`moves_over_two` shows up to eight landing events in time order. Check
`omitted` and use a bar filter for more detail. Incoming and outgoing
intervals are signed semitones. Use the original section and editable
index only with the verified source. A locked crossing can have no index.
Inspect field locks before supplying a manual change. The trace itself
never chooses or applies an edit.

In linked Review, compare `lead_before` and each scored row's
`lead_after`. Counts come from actual exported attacks. Check
`matches_chart_observation` before attributing a score change. Each side
reports the chart and MIDI values for stepwise share, leap recovery and
motif recurrence separately. Missing terms are null. Check coverage and
the existing guards as usual.

When the pinned lane is edited, `lead_diff` reports the affected count,
up to 16 changed onset neighborhoods and up to 16 affected four-interval
windows, including unchanged windows whose recurrence counts changed.
Use the original tick and full row evidence for event identities. A
higher step share alone does not imply a better overall score.

#### Review26 staged verification of supplied choices

All three modes verify every primary comparison within the budget.
Use `--diagnostics primary` to return before omission trials. Choose
`--diagnostics groups --diagnostic-row 2` for the group omissions on
the second supplied choice. Repeat the row flag for other choices.
Rows refer to input order, never ranking. The default `full` checks
groups first and then individual instructions. A refused row has no
omission trials. A group is a proper subset of at least two instructions sharing a
section, group label or lane.

To keep the verified files from the same comparison, add
`--deliver NEW_PRIVATE_DIR` to `morph.py --edits`. Its parent must exist.
The summary includes the path. Inspect `manifest.json` there. The
recommended and alternative pairs use the same credit and verified
hashes as the comparison. If none qualify, only the original pair and
reports remain. A verified gain below the strict threshold is informational.
Existing destinations are refused. Omit the flag for temporary review.

Use the same flags on `chart_review.py`, `morph.py --edits` and
`deliver_review.py`. In MCP `chart.review`, `chart.deliver` and
`morph` with supplied edits, send `diagnostics` and optional
`diagnostic_rows` (a list of unique one-based row numbers).
MCP and Morph recheck primary inputs on each call.

For reuse, run `chart_review.py --history DIR --diagnostics primary`
with your normal review inputs. Keep those inputs and executable fixed.
Add `--resume PATH` with the returned history record for the next stage.
Select groups and rows as needed. To finish every omission, resume the
latest record with `--diagnostics full` and no row filter. The CLI
revalidates the prior winner. Never mix build versions across stages.

`requested_work_complete` covers only the chosen work.
`progress.deferred` counts intentionally skipped omissions. These are
still pending for full attribution. `attribution_complete` covers every
planned omission, including returned unavailable results. Keep
`primary_complete` and `timed_out` separate from those indicators.

#### Review25 linked comparison diagnostics

Use `--compact` with `chart_review.py` or `morph.py --edits`, or pass
`compact: true` to the review server's `chart.review`. The latter two
return the compact report under `inspection`. Keep full reports for
individual note and meter evidence.

While a CLI job runs with `--until-complete`, read its last saved totals
with `python -I -B chart_review.py --progress PATH`. Use the checkpoint
path printed on stderr or a finished Review25 history record. The reader
checks the record checksum. Resume with the matching build and inputs.
`progress` counts each returned comparison once across all rows, with
separate primary, group and individual totals. An unavailable check has
no measured gain. It counts as returned. Phase wall times include prior
checkpoints on resume. Worker time is separate. Policy omissions count
one instruction even when it selects multiple notes.

Each row distinguishes requested and changed scopes. Protected scopes
come from explicit stops and locks. For an unavailable reversion, inspect
the original events, conflict and smallest comparable group actually
tested. A smaller untested group may work. The threshold uses strict
comparison before rounding. Margins use points on the 100-point scale.
`identical_exports` and `different_midi_same_scores` separate byte
duplicates from distinct performances with tied scores.

Optional plan field `track_activity` accepts up to 2048 readings. Supply
`track`, `kit`, `mix`, `midi_sha256`, `start_seconds`, `end_seconds` and
`peak_dbfs` for each. Match the candidate export, exact track name and
the lane's kit and mix in `plan.kit`. In each scope, `patch_evidence`
keeps the written range and compensated trigger separate. Its zero-based
`track_windows` refer to `track_activity` windows containing the attack,
excluding the end time. Neither a probe nor a meter proves an individual
note was audible. Range warnings remain in force.

#### Review27 catalogue filters and linked rules

One action can target multiple supplied events. Choose a filter with
`match.catalogue` and specify the correction once. Morph resolves every
target before applying that policy. It does not call the generator's
composition routine or insert notes. These are eleven filters in addition
to the direct performance editors, which `chart-morph --catalog` lists.

| Catalogue filter | Target |
| --- | --- |
| `ii_guitar_voicing` | Select the `lower` or `upper` outer key with `side` when an attack of three or more distinct keys fails the standard guitar fingering check. This checks one attack, without sustain or alternate tuning. |
| `search_interval_budget` | First attack that takes cumulative absolute movement above `motion_limit` (0–127 semitones) in each single-key run. A return counts as movement. |
| `expect_leap_compensation` | Landing of a jump of at least five semitones when the next three moves fail to recover half the distance in the opposite direction. A repeat or reversal of recovery ends the check early. Incomplete evidence at the end is skipped. |
| `expect_implication_realization` | Third attack of a sliding triple with expectancy below 0.6 or all three keys identical. |
| `expect_controlled_surprise` | Third attack of a sliding triple below 0.35 expectancy when the following attack also scores below 0.6. Requires four attacks. |
| `vl_register_aware` | Lower or upper key of each adjacent pair less than seven semitones apart where the lower key is below MIDI 52. Set `side` to `lower` or `upper`. |
| `vl_spacing_targets` | The requested `side` of a four-key attack whose outer span differs from `span_target` by more than two semitones. Supply a target of 12 to 21. |
| `vl_assignment_motion` | Keys tied for the largest move from the preceding attack when that move exceeds `motion_limit` semitones. |
| `vl_contrary_outer` | The requested `side` of the later attack if both outer keys moved in the same direction. |
| `vl_common_tone` | A key repeated at the same rank exactly when the previous note ends. |
| `expect_repetition_avoidance` | A single key heard among the last three single-key attacks. Simultaneous keys reset the history. |

The four new single-key filters reset on simultaneous keys. They inspect
the supplied section in its original order by start tick. A rest alone
does not reset the calculation. The expectancy thresholds describe the
existing model, not a listening verdict. A match selects an existing
event for your specified action. No replacement pitches are inferred.

The comparisons use exact onset ticks, with keys ranked from lowest
to highest. Comparisons between two attacks require equal voice counts.
A simultaneous duplicate key is ambiguous and is refused. The filters
operate on pitched lanes only. Index selection limits which events may
change. For figure editors the input can contain only those indices.

Preview a correction or removal without enumerating the matched notes.

These PowerShell lines work in Windows PowerShell 5.1, which comes with Windows, and in newer versions. `--%` tells
PowerShell to pass the rest of the line on as it is, and `\"` stands for a quotation mark inside the text. So put every other
option before `--%`, and save the output with `| Out-File preview.json`, not with `>`.

```powershell
.\midigenesis.exe chart-morph song.mgchart --dialect funk --section 3 --lane BASS --% --policy "{\"match\":{\"catalogue\":\"vl_assignment_motion\",\"motion_limit\":12},\"clamp_range\":[28,52]}"
.\midigenesis.exe chart-morph song.mgchart --dialect funk --section 3 --lane CLAV --% --policy "{\"match\":{\"catalogue\":\"expect_repetition_avoidance\",\"duration\":[1,10]},\"remove_matched\":true}"
```

For a tie, use a standalone policy with
`{"match":{"catalogue":"vl_common_tone"},"join_touching":true}`.
Only equal-velocity contacts with both events selected can join.
The first attack retains its index and the final release stays fixed.
The omitted indices are listed in `omissions`. A gap of one tick is
enough to prevent a join. Review playback separately since tying an
attack can change articulation. Motion limits reject count changes.

For linked comparisons, supply a JSON array to `morph.py --edits` or
inline as `edits` in MCP `morph` or `chart.review`. A bundle may contain
one policy per lane and section. Optional `indices` and `scope_sha256`
refer to the original extraction. Indexed edits are allowed in other
scopes of the same bundle. Both the bundle length and the expanded
count of changed and removed events are limited to 4096. Omitting a
policy checks the entire matched set as one instruction. An event
lock violation rejects the full comparison.

```json
[{"bundle":[
  {"section":3,"lane":"BASS","policy":{"match":{"catalogue":"vl_assignment_motion","motion_limit":12},"clamp_range":[28,52]}},
  {"section":3,"lane":"CLAV","policy":{"match":{"catalogue":"vl_common_tone"},"join_touching":true}}
]}]
```

#### Review23 timing windows

The catalogue lists the direct performance editors. These 18 controls
use existing notes close to the specified timing positions. They never
add attacks or change the section order. They can move the attack by
at most 15 ticks or one sixteenth of a beat, whichever is smaller.
A shorter gate can apply. The same input can remain unchanged when
it has no matching attacks.

- `phrase_sentence`, `phrase_contrasting_period`, `phrase_rounded`,
  `phrase_sequence_to_cadence`, `phrase_antecedent_expansion`,
  `phrase_elision` and `phrase_truncation` use unit boundaries, shared
  beats and cadence windows. Compound period stays out of this list
  because its performance matches two sentences.
- `af_rondo` and `af_sonata` align existing half beats and balance
  bar openings. They require at least five bars.
- `pc_call_response` requires matching drum pairs in one lane.
  `pc_ostinato_development`, `euclid_drum_layers` and `clave_son` also
  require an existing percussion lane. Clave checks GM key 75 only.
- `rg_hocket` looks for existing register changes. `is_vdc_fill`,
  `is_stern_brocot_polyrhythm`, `fractal_subdivision_rhythm` and
  `ne_density_staging` match existing attacks to subdivision windows.
  The density editor leaves velocity alone.

#### Review22b linked comparisons

The 12-scope page size and 512-attack display limit apply to interactive
catalogue inspection. Linked comparisons inspect the full set of supplied
lane and section pairs, including locks and stops, in one comparison.
The limit of 4096 changes per bundle still applies. Keep the same source and
reference MIDI hashes, credit, lead and protections across alternatives.

#### Review22 timing editors

Thirteen new direct editors can move existing attacks. They leave
pitch and event count alone unless you supply a separate correction.
Read `event_changes` before accepting. Movement can affect the score
without helping the performance. Keep the original protected.

| Strategy | Eligible supplied events |
| --- | --- |
| `pc_breakbeat_variation` | GM kick 36 away from beat one. Delays by one subdivision if the destination is free. Retains the original offset and gate. |
| `gv_ghost_variation` | Quiet same-key precursor at velocity 40 or below before a stronger on-beat attack. Aligns to a quarter beat before the anchor. Never inserts a hit. |
| `bi_syncopated_anticipation` | Sustained pickups into the next bar and isolated offbeats. |
| `bi_call_response` | Long calls at the start of alternating bars and responses after beat one. |
| `bi_chromatic_walk` | Two consecutive semitone approaches already present before a barline target. |
| `ax_phase_shift` | Simultaneous pairs separated by at least an octave. |
| `at_stride`, `at_ragtime_alternating`, `at_waltz`, `at_sparse_comping_response` | Existing pulse positions with the expected note counts, octave spans or late chord responses. |
| `mp_register_accumulation`, `mp_additive_process` | Layered or staged half-beat attacks. These two also adjust velocity. |
| `tr_rhythmic_thinning` | Attacks near the existing transition grid. Leaves all unmatched attacks intact. |

Timing matches require a distance of at most 15 ticks or one sixteenth
of a beat, whichever is smaller. This is the matching window. The kick
move itself is a quarter of a beat, or half a beat for numerator six.
Use explicit indices or a motion limit to keep that shift in scope.
Other corrections retain the existing release where the gate cap permits.
An empty match leaves the selection untouched. Use `chart-morph --catalog`
to inspect the current direct editors. The CLI and MCP review tools share them.

#### Review21 manual selection

Use `match.fragment` to select a contiguous range within the selected
attacks, or `match.outside_fragment` for its complement. Both take
`[first,count]`, with the first event numbered 1. Use an ordered,
non-overlapping selection. A chord or an out-of-bounds interval is
refused. With explicit indices, the range counts selected events only.
The fragment operation preserves all original timestamps and identifiers.

```powershell
.\midigenesis.exe chart-morph song.mgchart --dialect funk --section 3 --lane BASS --% --policy "{\"match\":{\"fragment\":[2,3]},\"transpose\":-12}"
.\midigenesis.exe chart-morph song.mgchart --dialect funk --section 3 --lane BASS --% --policy "{\"match\":{\"outside_fragment\":[2,3]},\"remove_matched\":true}"
```

Use `match.xenakis_sieve` with true for keys in the catalogue sieve
or false for keys outside it. Membership means a MIDI key leaves
remainder 1 when divided by 3, remainder 2 when divided by 4, or
remainder 0 when divided by 5. Drum lanes reject this selector.

These are selection rules for explicit corrections. They do not run
the pitch walk or repeat the fragment. The same fields work in
`chart.morph` and `generator.run` input policies on supplied notes.

#### Review20 complete linked checks

For a large batch of supplied comparisons, use the local CLI with
`--until-complete --history DIR` in place of `--seconds`. This opts into
an unbounded wall time. Timed comparisons and MCP retain their usual
limits. No new notes, audio, releases or model calls are requested.

```powershell
python -I -B chart_review.py original.mgchart --sha256 $sha --edits edits.json --dialect funk --weights funk --lane BASS --section 3 --lead GTL --until-complete --history local-history --workers 4
```

Keep the same lead section, exact credit and plan as in the timed call.
The CLI scores the supplied alternatives first. It checks groups before
individual omissions. Each worker uses an isolated directory. Choose
1 to 6 workers. Only steps already verified against identical input
bytes, lane, section and resolved changes can be reused. Changed steps
still run in the original order. Every omission is checked against the
same original with the same scoring and integrity checks.

Progress and the checkpoint path go to standard error. Standard output
is the final JSON. To restart an interrupted run, add
`--resume PATH_TO_CHECKPOINT` with the same inputs, build and options.
An earlier timed `history_record` from the same build also works.
The CLI saves progress after primary comparison and at most twice
the worker count of new omissions per batch. A new run never overwrites
another run's checkpoint. Keep the original checkpoint private.

Read `attribution.groups` and `attribution.events` separately. Checked
omissions can still be unavailable when a change fails validation.
Inspect `remove_group` and `remove_one` for specific reasons. The elapsed
time is `seconds.wall`. The sum of `worker_seconds` can exceed wall time.

#### Review19 batch selection

One rule can address many supplied events. Use `--policy` alone to run
only the requested correction. The following commands preview changes.

```powershell
.\midigenesis.exe chart-morph song.mgchart --dialect funk --section 3 --lane BASS --% --policy "{\"match\":{\"pitch\":[0,27]},\"transpose\":12}"
.\midigenesis.exe chart-morph song.mgchart --dialect funk --section 3 --lane CLAV --% --policy "{\"match\":{\"duration\":[1,8],\"velocity\":[1,12]},\"remove_matched\":true}"
```

Combine filters inside `match` to require all of them.

| Field | Selection |
| --- | --- |
| `pitch`, `velocity`, `duration` | Inclusive low and high pair. Duration is in ticks. |
| `pitch_class` | Integer from 0 through 11, with C at 0. |
| `window` | Section-local start and end ticks. The whole note must fit. |
| `voice` | `highest`, `lowest`, `inner`, `upper_octave`, `lower_octave` or `single`. |
| `indices` | A list of note numbers of this lane and section, counted from 1. Command line only; the MCP tools refuse it. |

Voice tests use distinct pitches starting at exactly the same tick in the
input to the rule. Highest and lowest require at least two distinct keys.
Octave tests require another key exactly 12 semitones away. Drum lanes
reject voice and pitch-class selection. Explicit indices narrow the match.
Morph freezes the target list before applying the rule and reports
`policy_target_count`, `event_changes` and `omissions` by original index.

Use `remove_matched` only with a nonempty filter and no other action.
Removing the entire editable lane in a section is refused. With a strategy,
the filter limits the policy only. Performance shaping can still affect
other selected events. Use indices to restrict both. A figure editor can
see just the selected notes, so include every needed voice for context.
The same fields work in MCP `chart.morph` and on supplied `shape_notes`
in `generator.run` through `input_policy`.

The direct performance editors include these twelve additions.
They use existing attacks. Pitch corrections and removals require a rule.

- `ii_piano_hands`, `ii_string_divisi`, `ot_octave_doubling` and
  `ot_register_partition` balance existing voices and cap long releases.
- `ii_brass_call_response`, `ot_antiphonal` and `ot_sparse_to_dense`
  adjust levels and releases by phrase position and register.
- `rg_additive_grouping`, `rg_alternating_density`, `rg_complementary`,
  `rg_cross_rhythm` and `rg_hemiola` apply accents and duration limits
  within one eighth of a half-beat pulse. Use constant metre, 3 to 8
  beats per bar and 2 to 512 bars.

Linked comparisons take 30 seconds in `chart_review.py` and the MCP tool
unless you say otherwise, and 90 in `morph.py --edits`. Set `--seconds 90`
or MCP `seconds` up to 90. Check `primary_complete` separately from
`attribution_complete`. The `attribution.groups` and `attribution.events`
counts cover requested, completed and pending omissions for scored bundles.
Group checks run first. To continue a partial CLI run, use `chart_review.py`
with `--history DIR`, then repeat the same inputs with `--resume RECORD.json`
using the returned `history_record`. Keep the build and inputs unchanged.
MCP does not accept client checkpoint paths.

#### Review18 passage editors

Review18 introduced ten passage editors. These ten use only the
performance part of the named strategy. For example, the ornament
editor delays eligible attacks and keeps their release times. It never
inserts grace notes. Use `chart-morph --catalog` to check editable fields.

| Strategy | What it changes on supplied events |
| --- | --- |
| `mp_phase_shift` | Compresses attacks and releases in alternate bars starting with bar two. |
| `rg_metric_displacement` | Delays attacks in the second half by odd half-beat steps where space permits. |
| `ornamented_phrase` | Delays some long notes by a quarter beat. The seed affects selection. |
| `mp_rhythmic_permutation` | Swaps durations in a single-voice bar only if the entire next permutation fits. |
| `motif_augmentation_cycle` | Extends releases in two of every three groups up to the next onset. |
| `ii_wind_breath` | Softens phrase ends and allows half a beat for a breath. |
| `ot_melody_foreground` | Brings out the highest simultaneous voice against lower notes at least three semitones away. |
| `riser_build` | Caps durations and raises the velocity target in the four beats before each fourth bar line. |
| `polyrhythm_layers` | Caps durations and sets accents on exact pulse matches. The first layer takes precedence. |
| `look_and_say_density` | Uses the sequence length to match attacks to a grid and set duration limits and velocity. |

A passage with no matching attacks can stay unchanged. Use motion limits
for batch comparisons. Use explicit rules below for pitch and removal.
A strategy alone keeps the number of attacks. It keeps the pitches too,
except when its `edit_fields` in `chart-morph --catalog` is `pitch`. These
strategies move notes to other pitches of the key and may shorten notes.
All `vl_`, `search_` and `expect_` strategies and most `motif_` ones are of this kind.

#### Review17 input edits

Use `--input-policy` to correct or filter supplied notes **before** the
editor runs. The performance editor sees the remaining attacks at their
corrected pitches. This affects how it groups attacks and assigns levels,
timing or releases. For example, dropping an attack first can change the
release anchor for a preceding note. Use `--policy` instead to keep the
original input and apply the rule after shaping. Choose one order per call.

```powershell
.\midigenesis.exe chart-morph song.mgchart --dialect funk --lane BASS --section 3 --strategy prime_degrees --seed 7 --% --input-policy "{\"clamp_range\":[28,52],\"min_duration\":30}"
```

An input policy uses the Review16 rules below with selection scope only.
Give `--indices` to narrow the selection. This also keeps linked corrections
together regardless of which events the performance editor would touch.
The policy is fixed across strengths. The optional `--strength` from 0 to 1
scales only the editor's performance changes; 0 applies the rule alone. Compare the rule alone,
editor alone and combined against one baseline before attributing a gain.
Review `omissions` and `event_changes` by original index before saving.
The hash approval and separate-output rules below apply.

For native MCP pass `morph.input_policy` to `chart.morph`, or pass
`input_policy` alongside `shape_notes` to `generator.run`. The latter
returns `original_indices` in output order and an omission record for each
filtered note. Use an explicit key for scale shifts. Controller generation
cannot be combined with input edits. A raw note list has no chart routing
or boundary context, so use the chart tool for source and routing checks.
Percussion keys remain fixed. No operation adds an attack.

Batch CLI `morph.py --input-policy` and review MCP `morph` with
`input_policy` compare performance strengths on the corrected selection.
An editor without a performance change has no strength sweep. For an
individual comparison, supply its strategy, seed, indices and input_policy
in an `edits[].morph` object. For a measured blend with explicit changes,
use `changes`, `indices` and `policy` together without a strategy.
Original locks, motion constraints, coverage checks and ranking still apply.

#### Review16 pitch and cleanup controls

Use `chart-morph` on a supplied chart. This PowerShell example previews a
section with a fixed register limit on notes affected by the chosen editor.

```powershell
.\midigenesis.exe chart-morph song.mgchart --dialect funk --section 3 --lane BASS --strategy prime_degrees --seed 7 --% --policy "{\"scope\":\"changed\",\"clamp_range\":[28,52]}"
```

Each rule can run alone. For cleanup only, omit the strategy and seed and
use the default selection scope. Add `--indices 1,3` for a subset of the
editable attacks. Indices start at 1. The direct CLI protects notes crossing
the section. Optionally require the original hash with `--source-sha256`.
The preview lists the changed events, original indices, matched notes,
removal reasons, target count and proposed source. Review these first.
Repeat the command with `--approve-sha256 HASH --out new.mgchart` to save
to an unused path. Use the returned `source_sha256`. To reject, do nothing.

The policy is a JSON object. Choose at most one pitch rule and any cleanup
rules. The order is performance editor, pitch rule, filters, exact duplicates.
All thresholds refer to the resulting notes. Pitched rules exclude drums.

| Rule | Input and effect |
| --- | --- |
| `transpose` | Shift by −48 to 48 semitones. |
| `transpose_degrees` | Shift by −21 to 21 scale steps with a declared key. |
| `invert` | Mirror pitches around a MIDI key. |
| `clamp_range` | Move by octaves into an inclusive pair spanning at least 12 keys. |
| `raise_below`, `lower_above` | Shift one octave on the specified side of a cutoff. |
| `map_keys` | List of source and destination key pairs, applied once without chaining. |
| `keep_range`, `drop_keys` | Keep an inclusive pair of bounds or remove listed MIDI keys. |
| `min_duration`, `max_duration` | Drop gates outside inclusive tick limits. |
| `min_velocity`, `max_velocity` | Drop velocities outside inclusive limits. |
| `silence` | List of local tick intervals. Remove only notes fully inside a window. Sustained notes across edges remain, so this cannot guarantee audible silence. |
| `deduplicate` | Set true to collapse identical start, duration, pitch and velocity. Prefer unselected originals. |

Keep at least one editable note. Illegal pitches, overlaps, broken routing
and changes outside the section stop the proposal. The policy never creates
an attack. The catalogue lists policies separately from editor metadata.

For native MCP use `chart.morph` with `morph.policy`. For the review server
use `morph` with `policy`, or put a policy in each supplied `edits[].morph`.
For batch CLI use `morph.py --policy` with the same JSON. A fixed rule runs
after each performance blend. Strength controls the performance only.
With an editor the default scope is `changed`, which targets only events
the performance changed after rounding. Without an editor the default
is `selection`. Request `"scope":"selection"` for a uniform correction.
Inspect `policy_targets`, `pitch_changes` and `omitted_count` on scored
decisions. Compare editor alone, policy alone and combined against the same
original. A score gain cannot establish which operation helped by itself.
Batch mode skips locked events. Motion limits require one-to-one identity
and reject removals. Fixed-velocity headroom estimates do not apply to
pitch or count changes.

#### Review14 release controls

Seven release controls use
the original engine's pulse mask to select existing attacks. The IDs are
`euclidean_melody`, `cantor_rhythm`, `thue_morse_rhythm`,
`fibonacci_word_rhythm`, `ca_rule30_rhythm`, `tent_map_rhythm`
and `tresillo_bass`. A match within one eighth of a step shortens
the note by one eighth of its duration, rounded down and capped at
20 ticks. Pitch, onset and velocity stay fixed.

Use `--max-strength 0.08` on morph.py or `max_strength` on the morph
stdio tool to sample only the first 8 percent of each profile. Pins
above that cap are rejected. The default is 1. Check first_change_boundary
for the strength at which the largest change reaches half an integer
unit. Exact halves round to even. This is a rounding bound. A result
still has to pass the motion, routing and score checks.

With `suggest --bar`, focused_median_reach shows how much each whole
track's upper median could move under the widest pitch range if every
onset outside this bar stayed fixed. Identical bounds rule out movement
even before locks. A wider interval does not predict an improvement.

#### Review12 registry coverage

Of the 55 existing-event profiles added since Review11,
42 map numerical models to velocity ranks. At full strength they retain
the selected velocities as a multiset. Intermediate blends can differ.
Six contours scale within the original dynamic range. Seven duration
models cap gates by up to 25 percent without moving onsets. Chord voices
at one tick share a duration factor. All 55 preserve pitch and attack time.
A 50-choice batch cannot test every profile. Use focus and pins for comparisons.

#### Review11 registry coverage

The native registry has separate run and edit operations. Edit requires a
supplied performance and an enabled editor. It preserves event identities,
count and pitch and fails closed on unsupported IDs. No new part is drawn.

The 25 additional IDs use the following parts of their own algorithms.

| Family | IDs | Effect on supplied notes |
| --- | ---: | --- |
| arp | 8 | The pattern selector picks an existing voice at each simultaneous chord attack. The selected voice gets emphasis. Other voices get capped gates and levels. No chord is broken into new attacks. |
| drums | 6 | The style rules set velocities on matching GM keys within one eighth of a grid step. Unmatched and ambiguous matches stay untouched. |
| bass | 6 | Style accents and gate caps apply near the corresponding bass slots. Timing and pitch stay fixed. |
| comp | 5 | The keyboard articulation pattern selects matching voices already present in each bar. Only their velocities and gates change. |

Use `--focus ex_articulation_contrast,ex_accent_shaping` to restrict a
comparison. In MCP supply a list of IDs in `focus`. To reserve an earlier
setting, pass `--pins` as a JSON array, or use `pins` in MCP.

```json
[{"strategy":"ex_articulation_contrast","strength":0.16666666666666666}]
```

Every pin must belong to the chosen profiles. Pinned settings go first,
count toward 50 and share a request index if their quantized edits match.
The pinned array reports the status, output digest and score changes when
available. For reproducibility use the same input, binaries, section,
selection, lead, weights, credit and protection plan. Check completion_reason
for a timeout, exhausted finite settings or too few distinct verified exports.

The three pc editors and tr_drum_fill default to exact grid matches. On
humanized hits, `--grid-tolerance-ticks` or MCP `grid_tolerance_ticks` accepts
0–30 ticks. In a named chart.morph request this field belongs inside morph.
It affects only the velocity lookup. The onset never moves. Matches halfway
between slots are ambiguous. Inspect catalogue.alignment for key counts and
distances in ticks. Proximity alone does not guarantee a change.

Use the native catalogue for the current list of existing-event controls. See edit_fields,
edit_effect and edit_constraint in `chart-morph --catalog`. The names refer to
the parts of each engine that operate on supplied notes. For example the
energy editors use only a velocity curve. They never add density or parts.

- The timing and gate editors for motifs and rhythmic masks need a sorted
  monophonic selection. Use indices to isolate it. Ambiguous overlaps,
  inexact ratios, wrapped attacks and clipped gates can cause refusals.
- Ten percussion editors require existing GM drum events. A tom control
  can have no effect on a snare-only lane.
- `strategy=all` checks compatibility first. A 50-setting review can have
  fewer active controls. Look at catalogue.active, skipped and alignment.
  Recommendations identify the edited lane, track, register and event count.
- raw_dual_gains counts both scores rising. dual_gains_with_motion_flags
  counts gains that also violate movement limits. excluded_only_by_motion
  counts gains that pass other checks. distinct_shortlist lists eligible
  export hashes and their request aliases. The raw ranking stays available.

#### Protected editing across lanes

Use `morph --headroom-only` (MCP `headroom_only=true`) for baseline scores
and conditional ceilings without testing any edits. A ceiling is conditional
on its listed assumptions. It cannot predict audibility.

For up to 50 supplied alternatives call `morph.py` with the usual source,
SHA, lane, section, lead, dialect and weights, plus `--edits FILE`,
`--reference-midi ORIGINAL.mid` and `--midi-sha256 HASH`. MCP `morph`
accepts the same inline edits, reference_base64 and midi_sha256 as
chart.review. Use chart.deliver to retain verified files in a fresh directory.
This mode compares the supplied alternatives as a batch. It does not fill
unused slots or select new passages. Include the combined bundle as one
alternative. Omission checks measure its parts separately, with group,
section and lane checks ahead of single attacks when time allows.

Each bundle row names lane, section and original one-based index or event id.
Optionally bind scope_sha256. Use explicit start, duration, velocity or pitch.
Relative controls are octaves, semitones, start_delta, duration_delta,
release_delta and velocity_delta. Time values use 480 ticks per quarter.
release_delta measures from the original note end even if the onset moves.
For a handoff, gap_to takes a reference lane, section, index and signed ticks
of clearance before that reference's original attack. accent_from takes
the same reference and a signed velocity delta. References always use
the pinned original. Place locks on the receiver to preserve its onset or
accent. Conflicting controls, ambiguous IDs and invalid ranges are refused.

Example optional plan for the reviewer's limits

```json
{"motion":{"*":{"max_start_ms":15,"max_release_ms":25},
           "BASS":{"min_duration_ratio":0.8,"max_duration_ratio":1.2}}}
```

The wildcard is the default for all lanes. A lane overrides individual fields.
These example limits apply only when supplied. Duration ratios use ticks.
Onset and release shifts use the conductor tempo map. Review motion.first,
motion_rejections and distinct_eligible_midi before comparing raw gains.
Motion violations disqualify a take without changing its scores.

#### One-call performance comparison

Run the local preview with the matching binaries. No edits file is
required. The original file is read only.

```powershell
$sha = (Get-FileHash original.mgchart -Algorithm SHA256).Hash
python -I morph.py original.mgchart --sha256 $sha --dialect funk --weights funk --lane BASS --section 3 --lead GTL --seconds 30
```

`--strategy both` is the default. Choose `ex_accent_shaping` or
`ex_phrase_crescendo` to use one catalogue profile instead. The sweep
interpolates from the supplied velocities toward the selected profile at
different strengths. It keeps pitches, attacks, durations, controls and
routing fixed. Optional `--indices 1,3` selects editable attacks.
The output distinguishes proposed settings, scored takes, distinct
changed MIDI hashes and eligible results. It recommends one take only
after 50 distinct exports complete and a candidate beats the baseline
on both measures. Otherwise keep the original. A time limit or a small
selection may leave fewer than 50 results.

Use `--strategy all` to inspect the registry and compare all supported
existing-note controls. In addition to the two velocity controls, this
includes `ex_articulation_contrast` (duration), `ex_cadence_ritardando`,
`ex_ensemble_timing` and `ex_rubato_compensation` (start and duration).
Five groove editors add gv_accent_redistribution (velocity) and
gv_correlated_timing, gv_laid_back_bass, gv_push_pull and gv_swing_curve
(onsets). They use the native groove amount 0.6 and require at least two
bars with a constant pulse. Register-dependent rules use the context
midpoint. The ghost variation may add attacks and is excluded.
Pitches, attack counts, routing and controllers stay fixed. The result
lists active controls and skipped controls with reasons. A single other
registry ID returns inspection only. No missing adapter is simulated.
For explicit comparisons, chart.review and chart.deliver accept
`{"morph":{"strategy":"ex_articulation_contrast","seed":0,"indices":[1]}}`
inside edits. Select original editable indices. Inspect changed_fields,
release_delta and release.next_control. A fully locked selection abstains.

Plan velocity_limits is an optional inclusive pair from 1 through 127.
The velocity ceiling holds all other metrics fixed and excludes locked
attacks. The separate fixed_onsets estimate assumes ideal other terms
except the stated timing losses and achievable velocity spread.
Outlying original velocities relax the bound. Neither estimate measures
audibility. Set compact to true for grouped opportunities or short
comparison decisions with coverage changes and two-edit interactions.

For a local MCP client launch `python -I morph_stdio.py` over stdio.
The adapter's tool listing and argument checks come from
`midigenesis review-stdio tools|check TOOL [--handoff]` (MG-3698). The command reads JSON on stdin.
It exits 2 with the exact refusal text on stdout, and 1 on a usage error. The adapter keeps only the stdio loop
and its calls, and its replies are unchanged.
Call `morph` once with the exact inline `source`, `sha256`, `dialect`,
`weights`, `lane`, `section` and `lead`. Optional fields are `strategy`,
`indices`, `lead_section` and `seconds`. Give the client enough time for
shutdown and the JSON response. This standalone adapter accepts no file
paths. Supply inline plan protections and credit. Use the CLI for local calibration files or history.
The existing native `chart.morph` endpoint remains a single proposal.

`primary_complete` covers requested comparisons. `attribution_complete`
also requires the omission trials to finish. Grouped trials for leading
bundles run before single-event trials.

#### Linked reviews and evidence

Keep `chart_review.py`, `review_evidence.py` and `review_audio.py` together.
Use the corresponding Release binaries. The plan is structured data.
`hypothesis` is a note for the history. No text is interpreted as an edit.

```powershell
$sha = (Get-FileHash original.mgchart -Algorithm SHA256).Hash
python -I chart_review.py original.mgchart --sha256 $sha --edits edits.json --lane BASS --section 3 --lead GTL --weights funk --dialect funk --plan plan.json --history local-history
```

Example edits file for a supplied performance, with one-based indices:

```json
[{"bundle":[
  {"lane":"BASS","section":3,"index":1,"velocity":110,"group":"a"},
  {"lane":"CLAV","section":2,"index":2,"velocity":75,"group":"b"}
]}]
```

Add `--scope-only` to see the original events, their identities, section
names, beats and absolute ticks. A change uses the default lane unless it
specifies another one. Each lane and section is extracted from the original
again before a linked change. A mismatch invalidates the entire alternative.
The review checks physical tracks separately even when channels coincide.
Use `{"alternative":{"path":"take.mgchart","sha256":"…","changes":[…]}}`
for an existing take that must match declared manual edits byte for byte.
An unrelated chart or a different serialization is refused.

Example plan:

```json
{
  "goal":0.9, "hypothesis":"Compare a quiet passage with its return",
  "repeat":true, "floors":{"chart":0.7}, "max_warnings":0,
  "all_lanes":["start"],
  "locks":[{"lane":"BASS","section":3,"index":1,"fields":["pitch","release"]}],
  "windows":[{"lane":"BASS","section":3,"label":"quiet"},
             {"lane":"CLAV","section":2,"label":"return"}]
}
```

A lock accepts an event `id` from the preview, an `index`, or both.
Field names are `start`, `release`, `duration`, `velocity` and `pitch`.
Omitting fields protects the entire event. Timing is in local ticks.
Use `stops` with lane, section, start and exclusive end to protect silence.
All named scopes must have editable interior notes. The `counts` object distinguishes evaluated requests, distinct changed MIDI,
eligible requests and distinct eligible MIDI. `leader_changes` tracks the
best eligible deltas against elapsed seconds. Rows carried into a resumed
run keep their previous time. Omission trials never count as alternatives.
The conductor, resets,
controllers, crossing notes and routing are always protected. The number of
attacks is not: some rules remove or add notes. Removed notes are listed in
`omissions`. `all_lanes` or a lock on the note forbids the removal.
Repeat mode remeasures the baseline and checks a no-op MIDI export.

Read `goal_check` before interpreting a gain. `dependence` tests whether
the two composites share proportional metric contributions on this input.
This is not a general identity. `cliffs` flags absolute metric changes of
at least 0.05. Inspect `range_change` for the applied and inferred tunings
and first out-of-range events. `evidence` gives changed events, controls
at attack and release, and per-bar dynamics. Bars are section-relative.
`worst_bar` is the bar with the most serious warning; the order is under
[Interpreting a review](#interpreting-a-review). These
are review cues. The tool does not infer musical intent from them.
Window overlap counts the first 256 attacks against other parts as a
symbolic indication of density. Only audio can establish actual masking.

**Patch evidence.** Map lane codes to profile paths in `profiles`. For
calibrated sample keys include a `calibration` object in the profile.
The plan's `kit` object maps each lane to its actual calibration identity.
Use identical values for `kit`, `plugin_state`, `articulation`, `id`,
`date`, integer semitone `offset` and `gain_db`. A mismatch leaves the
response unmeasured. Input plus offset gives the trigger key. Keep the
original pitch for analysis. Compare probes and floor in the same units.
Use `require_measured:true` to disqualify unmeasured changes. MIDI volume (controller 7), expression (controller 11)
and bend (-1, raw 14-bit) are observations, not predicted loudness.
Simple profiles without calibration retain their existing input-key contract.

**Audio.** Optional plan array `audio` accepts pairs with one-based result
`index`, `start` and `seconds` (0.5 to 12), and `before` and `after`
objects. Each object requires `wav`, `sha256`, `midi_sha256`, `kit`,
`mix` and `origin` (song time at file start, seconds). Use your own
stereo 16, 24 or 32-bit integer WAV files. FFmpeg on PATH measures loudness and true peak.
The comparison applies gain to measurements only. No render or audio
file is written. Specify `rests` and `attacks` as pairs of seconds relative
to the window. A rest rising over 6 dB or an attack falling over 12 dB
is flagged for listening. Include `target_stem` and `backing_stem` with the
same binding fields on each side to inspect 1–4 kHz level competition
in 50 ms windows. Without stems, instrument attribution is inconclusive.

**Local records.** Use a trusted private directory outside the repository
for `--history DIR`. It contains measurements and review records, including
manual edits and failure reasons. Inspect one with
`python -I review_evidence.py RECORD.json`. Repeat the original call with
`--resume RECORD.json` to continue a time-limited run, or `--replay RECORD.json`
to bypass stored measurements and check drift. Use original inputs.
Replay suppresses recommendations on drift. The manifest is evidence,
not a signed credential. Paths are resolved from the invocation directory.

#### Interpreting a review

Check `unique_score_pairs` and `metric_vectors` before counting MIDI
hashes as useful alternatives. The former counts distinct pairs of
composite scores. The latter counts distinct metric deltas per analyser.
`velocity` identifies the tracks at each velocity percentile. A track
at an endpoint may share that value with other tracks.

`velocity_ceiling` varies the selected interior attacks between the two
`velocity_limits` of the plan, or between 1 and 127 when the plan has none.
It leaves out attacks whose velocity is locked. It tests every division of
the others between the two ends. This maximizes the possible spread of the two order statistics.
It assumes all other weighted terms remain fixed. Patch
limits or strategy choices can only narrow the search. A mismatched
velocity population is reported as unverified. Scores and ranks are
not modified by these diagnostics.

In the detailed review, `near_duplicate_groups` compares each take
with the first member of a group. It permits no pitch difference, at
most 3 ticks of onset change, 5 ticks of duration and 2 velocity units
per original event. These are screening tolerances. `contrasting_ties`
identifies near ties on both scores outside these tolerances.
`weighted_changes` gives each term's contribution to the score change.
`localized_effects` links measured differences to the single change
or the group actually removed. A missing omission trial is not evidence
of zero contribution. Interacting effects need not add up.

Bar warnings prioritize blocked or muted changed attacks, lost attacks,
newly occupied rest ticks, velocity drops, narrower dynamics and increased
overlap in that order. `occupied_rests` uses exact half-open intervals
in local ticks and includes crossing notes when measuring silence.
`worst_bar` is a review cue. It never changes the ranking.

For a calibrated profile, `responses` can replace `velocity_bands`.
Each entry has an `id`, trigger `key`, measured `db` and inclusive
`when` ranges. Example of the response format:

```json
{"id":"short","key":45,"db":-114.8,"when":{"velocity":[110,110],"duration":[105,106]}}
```

The velocity interval is required. Optional conditions include duration
in ticks, controller fields `cc7` and `cc11`, raw `bend` and
`release_ms` (time from release to the next attack, negative for overlap).
A missing value or multiple matches is unmeasured. The level must be
measured at the named gain. Only set `zero_gain_mutes` when the receiver
actually silences notes on a zero volume or expression value.

For audio, a pair can specify `event` with the changed lane, section
and original note index. The comparison window defaults to half a second
of context on each side. The focused level uses only the candidate's
onset through the earlier of its release or the next attack on that track.
It compares that same time interval on both recordings. Concurrent parts
can still contribute. An explicit larger window must contain the focus.
Flags include full-scale peaks, increased mono loss, transient changes
and a drop greater than 6 dB in the matched focused interval. No samples
are written or rendered.

#### Inspect strategies and deliver verified pairs

Run `python -I catalog_review.py original.mgchart --sha256 HASH --dialect funk --lead SOLO --scopes scopes.json`.
Use a scopes file such as

```json
{"scopes":[{"lane":"SOLO","section":7,"role":"winds"},{"lane":"SAX","section":7,"role":"winds"},{"lane":"SOLO","section":9,"role":"winds"}],"plan":{"all_lanes":["start","velocity"]}}
```

The local `morph_stdio.py` adapter offers the same read-only inspection as
`morph.opportunities`. Supply inline source, hash, dialect, lead, scopes and
optional protections. The report links every live catalogue ID to observed
events or a reason it does not apply. Look up `evidence` in
`observed_groups` and the event IDs in `events`. Roles are optional.
If omitted, the report does not verify role compatibility. Each observation
is a diagnostic shared by related strategies. No generator runs in this
inspection. New strategy families without a diagnostic report the gap.
Select at most 12 scopes of up to 512 interior attacks each.

Run the following once to inspect the catalogue, evaluate supplied edits,
and save a new private folder. The existing parent directory must be writable.
Use an original MIDI exported from the same chart, including its credit.

```powershell
$sha = (Get-FileHash original.mgchart -Algorithm SHA256).Hash
$mid = (Get-FileHash original.mid -Algorithm SHA256).Hash
python -I deliver_review.py original.mgchart --sha256 $sha --reference-midi original.mid --midi-sha256 $mid --edits edits.json --dialect funk --weights funk --lane SOLO --lead SOLO --section 7 --deliver private/review-01
```

This path accepts explicit note changes, bundles or bound alternatives only.
Pass optional `--plan`, `--patch-check` and `--roles` (a JSON map of lane
codes to roles). Use `--require-above 0.90` for a strict unrounded chart
threshold. The default requires both scores to rise and all guards to pass.
Use `lane_ranges` in the plan to specify inclusive written MIDI ranges by
exact track name. A new out-of-range attack at a new tick or pitch disqualifies
the take even if its patch is audible. Existing advisories remain visible.
`coverage_changes` names lost and gained measurements.

Review `manifest.json`, `catalogue.json`, and the paired `take.mgchart`
and `take.mid` in `recommended` and `alternative-NNN`. If no take qualifies,
`original` holds the verified input pair. `ranking` records the comparison
ranking and `handoff_ranking` applies the requested threshold. No prior
output is replaced. Incomplete primary comparisons prevent publication.
An unfinished omission analysis is reported separately. Installation,
playback and listening approval remain separate steps.

### One local MCP configuration

Start one stdio server with `python -I -B <preview>/morph_stdio.py`.
To enable private output append `--handoff-root <existing-private-directory>`.
The operator sets this directory. Tool requests cannot supply paths.

| Call | Use |
| --- | --- |
| `engines.search` | Page with offset and limit. Filter by query (including ID), category, role and accepts_shape_notes. |
| `generator.describe` | Supply strategy ID in strategy. Metadata only, without musical probes. |
| `chart.check`, `chart.extract`, `chart.analyze` | Validate, inspect editable events and measure a pinned lead. |
| `morph.opportunities` | Send source, sha256, dialect, lead and scopes. Each scope names lane and section. Optional bars are inclusive local one-based bounds. Use event_ids from passage_ids to narrow further. Filter with filters.ids or filters.effects. Category guidance is observational. |
| `morph` | Use both for dynamics or all for 60 performance controls. Other IDs return observations. |
| `chart.review` | Compare explicit edits against the reference without retaining files. |
| `chart.deliver` | Repeat the same verification and save results in a fresh subdirectory. No installation. |

For both comparison calls supply the exact source string, sha256, dialect, weights,
lane, section, lead, original credited MIDI as reference_base64, midi_sha256
and the existing edits array. Optional lead_section pins a different sounding
section. Use inline patches and a plan without file references. Scores are
fractions. A require_above of 0.90 requires a chart score strictly above 90
points. Inspect best_verified_gain separately from summary.selected. A gain
can miss the threshold. Keep the original when selected is null.

## Inspect a chart

Run `midigenesis_ws studio chart analyze my.mgchart --dialect funk --weights funk --json`.
Choose `industrial` or `funk` to match the source. The weights name a separate
analysis profile. The example selects the funk profile.
Use the same profile across the charts you compare.

To export the chart and check the resulting MIDI with the same profile, run

```sh
midigenesis midi-export my.mgchart --dialect funk --out my.mid
midigenesis analyze my.mid --weights funk --all
```

The first pitch in `KEY` names the tonic. When the pitch classes match a built-in
scale, chart analysis reports `key_estimate.status` as `declared` and uses that
scale. A missing or unrecognised scale leaves the chart analyser free to estimate
the key from the notes. The exporter writes a standard key signature for a
recognised scale and adds an `mg:key` text event for modes that MIDI cannot
encode directly. MidiGenesis reads both events together. Other players may
display only the corresponding major or minor key.

Use `--credit "…"` to retain an existing credit when exporting. To compare the
same lead on both sides, select the chart lane with `--lead-lane EP` in
`studio chart analyze` and its track with `--melody-track "14 Electric piano"`
in `midigenesis analyze`. The track name must match exactly one nonempty pitched
track. Both selectors apply to the baseline melody metrics and their contribution
to the composite. Other measurements, including extended metrics in `--all`,
still use the full score. Omit the selector for automatic lead detection.
`midigenesis analyze FILE --drums` adds `drumReview`: the percussion review of the drum tracks
(playability findings) with each section-end fill listed apart as a fill intent (`fill_intents`: track, bar,
section, reason `toms` or `density`, hits, the other bars' mean) and every finding marked `in_fill` when it lies in a
fill bar. A fill is never a playability problem. Without `--drums` the output is unchanged.
`melodyChordFit` lists every melodic track with its share of note time on chord tones (`chord_tone_time`), its share of
strong-beat notes on chord tones (`strong_beat_chord_tones`), its share in the scale, its notes and its range. When the song
has no chords (for example an imported MIDI file), both chord shares are `null` and `reason` says `no chord map`; the other
values stay.
Without `--all`, `midigenesis analyze` also prints reports beside the metrics; none of them is a metric or is read by the
CHART, a range or a score: `coverage` (each part playing, stray or silent by the bars it sounds in; MG-3043), `density`
(note counts and sounding time in quarter-note beats per part and per section; MG-3045), `dynamics` (what carries a
part's swell, accent steps within one part, levels within a role and across roles; MG-3042), `context` (accents and bar
coverage per role, the key of each section read from its notes with its coverage, and the metre runs; MG-3000), `phrases`
(the melody phrases as the phrase-length metric splits them, and the section ends where a cadence closes a phrase with or
without a rest; MG-3027) and `motifReference` (the cell the development metrics measure against, and the theme after a
leading intro; MG-3003). `--by-role` adds `byRole`: every catalogue metric computed on each role's parts alone, with the
song's chords, sections, key, tempo and metre and the default rules (MG-3041); without it the output is unchanged.
For the 200 industrial titles, `--lead-title 001` (MG-3684, industrial only, not with `--lead-lane`) takes the lane
from the pinned lead-lane map (`resources/factory/industrial/lead-lanes.tsv`) and adds `lead_map` (title, lane, state
mapped, unknown or absent, the map's and the original chart's sha256, and whether this chart is that original). A title
the map records as unknown, or does not list, scores no lead: its melody terms are unknown, never taken from another
lane.

Compare chart scores with chart scores and MIDI scores with MIDI scores. A
chart line with fewer than five onsets has no measured melody values. Without
moves or leaps, the corresponding step or recovery measurement is unknown.
MIDI analysis uses its baseline fallbacks, so even a matching lead can give
different composites.

`studio chart analyze` expands the text in memory. Check `diagnostics` first and use
`studio chart check` to locate problems. The C_W composite reports its profile,
coverage and excluded metrics. An unknown observation has insufficient evidence.
A score with no sounding notes is refused.

The calibrated profile `--weights industrial-v2` needs `--lead-title` or
`--lead-lane` and also `--original <O.mgchart>`. It scores an edit against its
original: each term earns at most what O earns, and a term the edit loses earns
nothing. An edit can therefore never score above O. The `anchor` block names
the rule, O's hash and value, and the terms that were capped or lost.

Each lead has its own row. Industrial uses the lanes `GTS`, `LEAD` and `LEAD2`. Funk uses
`GTS`, `SOLO` and `LEAD`. A single triad and no steps across four or more onsets
suggest a possible broken chord. Repetition alone gives no step estimate.
Add `--loop-bars 4` to compare used pattern lengths with a declared four-bar
harmony loop. Different lengths can still align when one divides the other.

For likeness, `--references chosen.json` takes an array of up to eight
objects with `id`, `dialect`, `source` (inline chart text) and `provenance`
(`original` or `approved:` followed by the reason). Overlap describes only the
chosen references. The read-only MCP tool `chart.analyze` takes the same array
inline and uses `loop_bars`. These observations cannot establish quality or
originality and never change the project.

## `midigenesis` commands

Run `midigenesis` with no arguments (or `midigenesis --help`) for the full usage text. Commands that read a `.mid` file also read a
song text (`.txt`, the line format of `build_song.py`); lines that cannot be read are listed with their number. The commands are:

| Command | What it does |
|---|---|
| `--version [--json]` | Version; `--json` prints the build provenance as one JSON object |
| `generate [--preset ID \| --prompt TEXT] [--seed N] [--tempo BPM] [--key NOTE:scale] [--form F] [--bars N \| --duration SECONDS\|M:SS] [--meter N/D] [--beats dotted] [--instruments A,B] [--mood TEXT] [--constraints "A;B"] [--layers N] [--tuning ID] [--lyrics TEXT] [--strategy ROLE=ID[,ROLE=ID]] [--strict] [--reuse-theme] [--independent-bass] [--drums-follow-bass \| --drums-follow-parts] [--drum-rules 1\|2] [--no-guard-pad-bass] [--one-note-riff ROLE[,ROLE]] [--boundary-melody] [--velocity-arc phrase\|section] --out FILE.mid [--project FILE.mgproj]` | Composes a song. `--velocity-arc section` shapes the loudness of every humanized part (percussion included; drums are not humanized) per section, softest in its first bar, says `velocity arc: per section` and stores the choice in the project; `phrase`, the default, is the four-bar arc of before, byte for byte; any other value is refused with exit 2 (`cli.bad_velocity_arc`, MG-2116). `--prompt` uses the offline rule-based planner. For a new `--prompt` brief, an instrument the prompt names (for example "with a cello") is played by a part and printed as `prompt instrument: cello for <part>: realised (program ...)`, or with the fallback and its reason when no part can play it; a metre, tempo beat and length come from the prompt's words ("in 4/4", "waltz", "two minutes long") and a last `sources:` line says where each came from (explicit, inherited or default). Stored briefs and projects replay unchanged. `--bars 48 --meter 3/4` gives a song of exactly 48 bars in 3/4; the sections of the form keep their order and share. `--duration 90` (or `1:30`) takes the nearest whole number of bars at the song's tempo and metre and prints the length it made. With `--beats dotted` a song in 6/8, 9/8 or 12/8 (from `--meter`, the profile or the prompt) has drum, bass, arpeggio and chord patterns that count dotted beats (three eighths); the project file (.mgproj) remembers it for bars made later. A .mid file does not carry the dotted counting, only the .mgproj does. Without it the patterns count every eighth, as before; in any other metre it is refused. `--instruments piano,flute` chooses the parts by whole words (an unknown word is refused with the list of known ones) and prints them with the parts that the profile keeps (its drums, bass, lead and pad). `--mood`, `--constraints`, `--layers` and `--tuning` are fields of a brief that only AI songs use: they are checked, kept in the project file and answered with a `notice:` line, and change no note. `--lyrics "'ev-ery 'night I 'dream / of 'you"` sets the lead line of the first verse to one note per syllable (hyphens split syllables, `/` splits lines, an apostrophe marks a stressed syllable, which lands on a strong beat; stress is never guessed) and prints `note: lyric:` lines with the number of syllables set and left out. Opt-in switches (off by default, stored in the project): `--reuse-theme` restates an earlier section's theme in a later section of the same type and length, re-fitting its strong beats to the new chords; `--independent-bass` keeps each bass section's rhythm with its own chord tones; `--drum-rules 2` asks the drum engines for drum rules 2 (no closed hi-hat under an open one; fewer hits below energy 0.5); 1, the default, is the pattern every stored song was made with. `--drums-follow-bass` (off by default) moves each section's kicks onto the bass onsets on the eighth-note grid (the downbeat kick stays) and prints one `note:` line per changed section with the number of kicks added or removed. `--drums-follow-parts` (off by default) goes further: bars without drums stay silent, a bar in which the bass rests gets its kicks on the chord changes, and the fill in the last bar before a section change fits the other parts (a hit on every part onset, no hit off the eighth notes where no part plays), with one `note:` line per fill. `--kick-bass` cannot be combined with either. The pad and bass guard (on for a new song, `--no-guard-pad-bass` switches it off) repairs pad and bass lines that hold one pitch too long and prints one `pad_bass_repair:` line per repaired section (section, track, bars, engine, reasons). Engines that hold notes on purpose (drones, pedal points, `ambient_texture`) are left alone, a pad is judged by its whole chord, and `--one-note-riff Bass` keeps an intended one-note part. `--kick-bass` guides each section's bass by its kick (off by default); `--bass-budget N` then keeps at most N bass notes per section and prints a `note:` line for every kick whose bass note was dropped. `--boundary-melody` (off by default) ends each section's lead line on a chord tone held to the end of the section, longer than the section's median note, and prints one `note:` line per changed section; the song and the project remember it. |
| `additive-compare --groups A+B+C --with D+E+F [--hats-per-unit 1..4] [--bars N] [--out FOLDER]` | Compares one additive drum request (eighth-note unit) under two groupings of the same bar, for example 3+2+2 and 2+2+3 in 7/8: for each role (kick, snare, hats) the stated places, the places read from the notes and whether they agree, the counts read from the notes (kicks, kick accents, snares, hats, hat accents) and the roles that differ. `--hats-per-unit` sets the hats' density apart from the unit. `--out FOLDER` also writes both versions as MIDI files (`additive-3-2-2.mid`, ...) to hear side by side. Exit 0 when every role is as stated, 1 if not, 2 for a malformed option (`--bars 2x`, a word), 3 when a file cannot be written, 5 for bad groupings, bars or hats. |
| `beat-feel FILE.mgproj\|FILE.mid --track NAME [--delay-beats B[,B]] [--delay-ms MS] [--swing R \| --regions A-B:R[,...]] --out FILE.mgproj\|FILE.mid` | One track's feel; every other track stays as it was. `--delay-beats 1 --delay-ms 30` plays the track's downbeats 30 ms late (0..60 ms, converted at the tempo there); `--swing R` (0.5..0.75) moves the off-beat eighths. A note is either delayed or swung, never both. Locked notes, notes that sound in locked bars and notes that would move into them stay, and the command says so ([locks](#locks)). `--regions 1-4:0.6,5-8:0.66` swings bar regions on their own and prints each region as done or not done with the reason (overlaps an earlier region, nothing to swing, bad ratio). Exit 2 for a malformed option or `--swing` with `--regions`, 5 for a refused value or an unknown or locked track. |
| `bass-lag FILE.mgproj\|FILE.mid --bass NAME --drums NAME [--window TICKS]` | How late the bass plays against the kick: each bass note is matched to the latest kick at or before it within the window (default a quarter of the beat). Prints the matched notes and the offsets, and `constant lag: N ticks (M ms)` when the bass is late by the same amount everywhere, else `constant lag: none`. |
| `part-clip FILE.mgproj\|FILE.mid --part NAME\|ID (--section LABEL \| --start-bar N) [--lead-in SECONDS] [--tail SECONDS] --dir DIR [--overwrite]` | One part of one section as a named clip for a sampler or a DAW: `DIR/<song> - <part> - <section>.mid` holds the part's notes that start in the section, moved to start at 0, and `.wav` is an audition of that part alone at the song's timing (lead-in silence, the section, then the tail; 1 s each by default). The song is only read. Exit 2 for a malformed option, 3 when DIR is not an existing folder, 5 for an unknown or ambiguous part, an unknown section, a negative lead-in or tail, or a clip or sound file of that name that is there already (nothing is written; `--overwrite` replaces it, but never the song that is read, exit 2), 6 when a file cannot be written (an earlier pair of files stays as it was, unless the message names a file that is new). When an export was cut off, a file such as `NAME.mid.old-part` (the earlier clip) can stay beside the pair; the next export of the clip names it (`note:`) and leaves it. |
| `kick-lock SONG.mid\|SONG.mgproj\|SONG.mgchart --bass NAME --drums NAME [--window TICKS] [--kick-pitches A,B] [--dialect funk\|industrial] [--json] --out OUT.mid\|OUT.mgproj\|OUT.mgchart` | MG-3762: locks the bass to the kick as an edit that never drops a note. For each kick (drum notes on pitches 35 and 36 unless `--kick-pitches` names others), the bass note whose onset is nearest within the window (default a 32nd note; 1 tick up to one beat) and not already on a kick moves its onset onto the kick (ties: the earlier note; a note two kicks want goes to the nearer kick). A move keeps the order of the bass onsets and the note's end (else its length); no note is added, deleted, re-pitched or re-velocitied and no other track changes. A chart is read and written with `--dialect` (the output goes through `chart-import`'s round-trip check); in a chart `--bass`/`--drums` may name a lane code. Prints `kick_lock bass=.. drums=.. window=.. bass_notes=N on_kick=A/N -> B/N moved=M`, or with `--json` one `mg.kick_lock/1` object with the moved notes (index, from, to). Exit 2 usage (also `--out` equal to the input, an unknown extension or a chart without `--dialect`), 3 I/O, 4 unreadable song, 5 refused (track missing or ambiguous, no kick notes, window out of range, importer refusal); a refusal writes nothing. |
| `harmonize FILE.mgproj\|FILE.mid --melody NAME [--grammar pop\|classical\|jazz\|trance\|ambient\|modal] [--name TRACK] [--no-split] --out FILE.mgproj\|FILE.mid` | Writes chords under a melody track, from its first bar to its last only: every chord outside those bars, every locked chord, the chords of locked sections and of chord region locks stay (a chord crossing the range keeps its part outside). Adds a Chords-role track (default `Harmony`) playing the new chords. Each bar (or half bar) gets the grammar chord holding most strong-beat notes; a played note within a 32nd note of a strong beat counts. Prints the bars, the strong-beat share (`none_found` when no note falls on a strong beat), the tolerance, the chords replaced and the progression; notes name an assumed key (a file without a key signature) and tracks still playing the old chords. Refused: an empty or drum melody, a taken name, no free melodic channel, an unknown grammar (exit 5). Key changes are not followed yet. |
| `restyle FILE.mgproj\|FILE.mid --track NAME --bars A-B [--seed N] [--ornament X] [--passing X] [--neighbor X] [--syncopation X] [--octave X] --out FILE.mgproj\|FILE.mid` | Restyles bars A-B (from 1) of one pitched track with seeded ornament, passing-tone, neighbour, syncopation and octave amounts (0..1). Only those bars change, and the motif relations between them stay: a bar that repeated or sequenced the bar before it (same rhythm, every pitch by the same scale steps) is rebuilt from the restyled bar before it, keeping its own velocities. With every amount 0 the notes come back exactly; held notes keep their length; a note the variation would push out of its bar is kept as it was. Prints the relations kept; a note names an assumed key. Refused: bars before 1, reversed or past the end of the song, a locked section in the bars, an amount outside 0..1, a drum track, a locked track or note, an unknown track (exit 5); malformed numbers (exit 2). |
| `shape FILE.mgproj\|FILE.mid --track NAME --strategy ex_ID [--seed N] [--tempo-map] [--pedal] [--expression] --out FILE.mgproj\|FILE.mid` | Shapes one track with an expression strategy (`ex_*`): velocity, timing, duration and articulation change, pitches never do. Opt-in: `--tempo-map` adds the strategy's tempo map (ritardando and rubato only), `--pedal` a sustain-pedal change at every chord, `--expression` a CC11 (controller 11, expression) curve from the shaped velocities. The input file is not changed; `--out` naming it is refused (exit 2). |
| `song-from-source SOURCE.mgproj\|SOURCE.mid --plan PLAN.json [--preset ID] [--seed N] [--no-transitions] [--no-guard-pad-bass] [--one-note-riff ROLE,ROLE] --out FILE.mgproj\|FILE.mid` | Builds a song from an 8-bar source and a section plan (JSON `sections` with label, type, bars, energy, roles, carries_source and transition_in `none`, `fill` or `pickup`; `"channels": "repeat"` allows more than 15 melodic tracks, which then share channels, for a DAW). `--no-transitions` leaves out every planned fill and pickup and changes no other note. `--out` naming the source or the plan is refused (exit 2). For an x/8 source the plan may give `"additive_groups": [3, 2, 2]` (the drum grouping) and `"hats_per_unit": 1..4` (hats per eighth; another metre refuses it). The new song does not carry over the locks of its source: it has other sections and bars. When a section lists a part and no note of it sounds there, `note: arrangement.role_missing: ...` names the section, the part and the reason. |
| `validate FILE.mid\|FILE.musicxml [--lenient]` | Checks a MIDI file or a score; it does not list mistakes in the notation of a score, `score-check` does. Warnings describe the material and do not fail the command |
| `analyze FILE.mid\|FILE.mgproj [--weights GENRE] [--all] [--brief BRIEF.json] [--markov-compare]` | Prints metrics; `--all` gives every catalogue metric, not only the 39 baseline ones; `--brief` compares the genre an MGL plan states with the genre of the brief; `--markov-compare` adds `markovMotifComparison`: for each motif (first occurrence), the mean log2 probability of its intervals and the share of contexts seen under the baseline order-1 model (the `markov_order1` exercises) and under a model of the song's own melody line without that motif, and `closer_to` (`baseline`, `project` or `tie` within 0.05 bits; MG-2288) |
| `render FILE.mid\|FILE.mgproj --out FILE.wav` | Renders a WAV file |
| `render A --ab B --out A.wav --out-b B.wav [--match-loudness]` | Renders two versions to compare. `--match-loudness` turns the louder one down until both measure within 0.5 LU (integrated loudness, ITU-R BS.1770-5) and shows each side's loudness and gain; without it both files equal a plain render. An output that is a folder or a link, or that names an input or the other output, is refused before rendering |
| `render FILE --out FILE.wav --loop-bars A-B [--lead-in N] [--lead-out N] [--passes N] [--transpose N]` | Renders bars A to B as a loop (2 passes by default). The bars before them (1 by default) play on the first pass only. `--transpose` shifts the loop's notes by -24 to 24 semitones for listening; drums and the file itself stay as they are |
| `export FILE.mgproj --dir DIR [--name NAME] [--no-audio] [--replace] [--format-0] [--chord-symbols] [--exclude-muted] [--song-marks] [--text-notation]` | Writes an export bundle; an existing bundle is refused unless you add `--replace`, and with `--replace` too when the folder also holds files the export did not make (they are named, nothing changes) or the song itself; `--format-0` adds `full_composition_format0.mid`, the song in one track for players that read nothing else; `--chord-symbols` writes the chords above the score; `--exclude-muted` leaves muted tracks out of the MIDI files, the score and the audio (each muted part is named in a `muted_part:` line that says whether it is in the MIDI files, with or without the option); `--song-marks` writes the chords and the role of each part into the song file, so that a later import has them again; `--text-notation` also writes `score.abc` and `score.ly` (pitches and rhythm on a sixteenth grid, drums left out; a `text_notation:` line gives the counts). Mistakes in the notation are printed as `score_notation:` lines. More: [what survives an export](../guides/professional.md#what-survives-an-export-and-an-import) |
| `score-check FILE [--json]` | Lists what the score (MusicXML) of a song does not say, and mistakes in its notation. For a `.musicxml` file: the mistakes and what is not read |
| `av FILE.mid\|FILE.mgproj --dir DIR [--name NAME] [--fps N]` | Audiovisual package and visual feed |
| `export FILE --out OUT.mid [--ports N] [--no-source-routes]` | Writes the song as MIDI with every lane on a port and channel that keeps its sound: lanes share a channel only when that changes nothing, and a song that needs more than 16 channels is refused unless `--ports` allows more files (`OUT-port1.mid`, `OUT-port2.mid`, ...). An older file with one of these names is replaced and named on standard error (`replaced: OUT-port2.mid (it existed before this export)`); when a name is the input file, nothing is written (exit 2). If one file cannot be written, none is changed, or the message says which are new (MG-4754). An imported MIDI file goes back to the ports and channels it came from unless `--no-source-routes` is given. Prints the port and channel of every lane, and a `muted_part:` line for each muted part (it is in the file; MG-4195). A value outside its MIDI range (controller number and value, program, channel and poly pressure 0..127, pitch bend -8192..8191, velocity 1..127, release velocity 1..127) is written as the nearest value in range and named on standard error, for example `midi_value_limited: track 2 'GTR': controller 7 200 at tick 0 (1.1.0) written as 127`, with `export_drop: value_limited=N` (at most 100 lines, then `N more values limited`; MG-4193). Songs whose values are all in range are written as before. |
| `export FILE --out OUT.mid --routing R.json` | Exports through a routing file that maps each track role to a DAW instrument name, a MIDI channel (1..16) and a program (1..128). When `R.json` does not exist it is written from the song and the MIDI file is the same as without it; an existing file is only read, so your edits are used for every track of each role. A file with a bad entry, a role the song has but the file lacks, or two roles on one channel that cannot share it is refused and nothing is written. Prints one `routing_change` line per track it changed. |
| `midi-export ...` | Production MIDI folder for a DAW ([below](#production-midi-export)) |
| `export-guided FILE --dir DIR` | The studio's guided export (File > Guided export) as questions in the terminal (MG-1528): the seven yes/no questions of the dialog in its order, each shown as `QUESTION? [Y/n]` or `[y/N]` with its default, then `Name [TITLE]:`. Answers are read from standard input only (`y`, `yes`, `n`, `no`, or empty for the default; three wrong answers exit 2). It lists the files (`will write` or `will replace`), asks `Replace N existing files? [y/N]` before replacing any, and writes `DIR/NAME/` with the same files and bytes as the studio for the same answers. DIR must exist. Audio previews use the built-in sounds. Exit 0 written, 1 cancelled or nothing selected, 2 usage, 3 or 4 the song cannot be read. |
| `lanes list\|show\|check\|copy\|set\|remove\|export\|album ...` | One named track per lane of your DAW set, the same for every song ([below](#lanes-of-a-daw-set)) |
| `batch CONFIG.json --dir DIR` | Runs a batch of jobs. Each item has the pad and bass guard; `"guardPadBass": false` switches it off |
| `campaign CAMPAIGN.json --dir DIR [--max-jobs N] [--guard on\|off]`, `campaign --resume DIR [--max-jobs N]` | Unattended compose and evolve jobs with checkpoints ([below](#campaigns)) |
| `reproduce generation_settings.json` | Regenerates a song from its saved settings |
| `replies RUN_DIR [RUN_DIR ...] [--json]` | MG-4907: what each stored AI reply of a run delivered: the whole answer, part of it or none, what cut it off, and how many notes can be recovered; then the counts over all folders. `RUN_DIR` is a song factory run or a run with a `wire.jsonl`. `unknown` (in the text "the record does not say") means that the record holds no such fact, as in runs from before this command: it is neither 0 nor a whole answer. A chart that was cut off is not searched for notes, so its count is `unknown` too. A request without a known end is listed by itself, with its run, its song or role and its code; it is not counted as a reply. Reads only: nothing is sent, and no file is written or locked. Exit 2 for a wrong option, 3 for a folder that is no run folder |
| `catalog [ID [--control PARAM [--values A,B,...] [--declares pitch,onset,duration,velocity,count]] [--chord-response [--chord-shift N]]]` | The catalogue. With an ID, `--control` shows what a parameter really does on the catalogue fixture (identical grids, silent and restart bars, changed bars, measured and undeclared effects) and `--chord-response` whether the engine follows a change of harmony. |
| `presets [--search TEXT] [--meter N/D]` | Genre profiles accepted by `generate --preset`; the last line is the total. `--search` looks in ids, names and prompt words, whatever the spelling ("Lo-Fi", "lo fi" and "lofi" are the same); `--meter 3/4` lists only profiles in that metre |
| `aliases [--resolve TEXT]` | Prompt words that select a preset; the last line is the total |
| `strategies ...`, `preview ID ...` | Browse and try generator strategies ([below](#generator-strategies)) |
| `pipeline PIPELINE.json [--seed N] [--project FILE.mgproj] [--out FILE.mid] [--guard-pad-bass \| --no-guard-pad-bass] [--one-note-riff ROLE,ROLE] [--json]` | Runs a generator pipeline. The pad and bass guard repairs a stuck pad or bass line and names each repair. It is on without `--project`; with `--project` the setting of that song holds. The switches (or `"guardPadBass": true` or `false` in the file) decide otherwise |
| `mgl validate\|format\|compile\|inspect\|revision\|patch\|decompile\|registers\|fix-preview ...` | MGL tools; run `midigenesis mgl` for their usage ([MGL](../mgl/README.md)) |
| `judge flip ...` | Run `midigenesis judge` for its usage |
| `listen package\|rank ...` | Blind A/B listening loop; run `midigenesis listen` for its usage |
| `adherence ...` | Checks a piece against a brief ([below](#adherence)) |
| `replies RUN_DIR [RUN_DIR ...] [--json]` | What each stored reply of a run delivered: whole, in part or nothing, what cut it off (output limit, context window, reasoning, a refusal, an error), how many notes can be recovered, and the counts of the run. `RUN_DIR` is a song factory run or a run with a `wire.jsonl`. What the records don't say is `unknown`, never 0. A request of which nobody knows whether it arrived is counted as one without a known end, not as an error, and named. Reads only: nothing is sent and no file is changed. Exit 3: a folder is no run folder or can't be read |
| `tension-rank ...` | Ranks candidates toward a drawn per-bar tension curve ([below](#tension-rank)) |

**Two levels of reproduction (`reproduce`).** At the song level, `reproduce generation_settings.json` re-composes a
deterministic song from its saved settings and compares the canonical MIDI SHA-256: it prints `identical:` and exits 0,
prints `not reproduced:` with the reason and exits 5 when the MIDI differs, the song used a model or mock engine
(nondeterministic), this program does not have an engine of the song (the answer names it) or the file holds no request,
exits 4 when a file of the bundle changed after the export (`[bundle.changed]`, nothing is re-composed) and exits 3
when the file cannot be read. At the binary level, whether two clean Release builds give the same programs is checked
by the manual two-clean-builds release job (MG-1012/MG-3064, `cmake/repro_manifest.cmake`); `reproduce`, CTest and the
gate never run it, so an `identical` song says nothing about the binaries. The manifest's `modelRequest.support`, when
present, lists what the model was declared, assumed and observed to support (`mg.model_support/1`).

Every command accepts only the options in its usage line. An unknown or misspelled option, or an option that needs a
value but has none, stops with exit 2 before anything is opened or written; the message names the option and, for a
near match, the one you probably meant. Every failure prints `error: <message>` on stderr.

**Numbers.** A number is read whole or refused with exit 2, before a file is read or written; the message names the option and the text
you typed. Decimals take a point: `--tempo 120.5`, not `120,5`. A seed, a count or a limit takes digits only: `--seed 1500`, not `1,500`,
`-1` or `1e3`; a plus sign, blanks and a line end around it, and `2.0` for 2 are fine. `campaign --max-jobs -1` runs all jobs that remain. Both programs keep to this (MG-4870).

**Existing files.** The file options of `midigenesis` replace an existing file without asking: `--out` and `--project` of
`generate`, `--out` of `render`, and most others. A replaced MIDI or audio file is gone. Only two kinds of files
leave a backup copy: a replaced project file (`FILE.mgproj.bak`) and a plan that `mgl patch` or `mgl fill` replaces
(`FILE.mgl.bak`, MG-5326). A command stops with exit 2 and writes nothing when an output is a file it reads,
or when two of its outputs are one file, also under another spelling, through a link or by a network path (MG-4755, MG-4870). It also stops when the
system cannot say whether two existing names are one file; the message says so and asks for another name. `--overwrite` of the `studio` commands and `--replace` of
`lanes copy` don't change this: the input stays. A command that writes a MIDI file to
`--out` stops with exit 2, too, when the name ends in `.mgproj`, `.mgl` or `.mgchart`, or when the file there is a MidiGenesis project under
any name (MG-5327). A link or a short Windows name (`OTHER~1.MGC`) that leads to such a file counts, too. Give a name that ends in `.mid`. `--project` of `generate` and `mgl compile` saves a project; `shape`, `beat-feel`, `kick-lock`,
`harmonize`, `restyle` and `song-from-source` save one when `--out` ends in `.mgproj`, and `kick-lock` writes a chart when it ends in `.mgchart`. `mgl compile --base FILE
--project FILE` and `mgl patch` and `mgl fill` over their own project are allowed: they edit in place, and notes name the
backups. `generate`, `preview`, `recipes compose`, `chart-import`, `midi-export` of a chart, `mgl compile`, `mgl import`, `mgl patch`
and `mgl fill` write their files together or not at all: if one cannot be written, the older ones stay (MG-4846). `export --dir`, `midi-export` for a project and `midigenesis_ws export` are
different: they refuse an existing target. `part-clip` refuses it, too, until you add `--overwrite`.

The exit code for "the output is a file that this command reads" is 2, but 5 for `mgl registers` and `suggest`. The exit code for "the
output is there already" is 5 for `part-clip` and `midigenesis factory`, 3 for `lanes` and `occurrences`, 6 for a bundle, and 7 for the
`studio` commands.

**Very big songs.** A project file holds at most 256 MiB. A larger one is refused before anything is written, with its size,
and an earlier file stays as it was. A song folder holds at most 64 MiB for each version; a larger version is not saved.
Whatever is written within these limits can be opened again.

A song can also be a MusicXML score (`.musicxml` or `.xml`): `validate`, `analyze`, `render`, `export`, `midi-export`,
`lanes export`, `lanes album`, `adherence` and the other `midigenesis` commands that take a MIDI file read it. What a song cannot hold is printed as `score_not_read:` lines on stderr,
and so is a part that the score lists and has no music for (`score-check --json` lists it under `not_read` as `part_missing`).

### Locks

A locked track, note, chord or section and a region lock are never changed by `beat-feel`, `pipeline --project`,
`mgl compile --base` and `mgl patch`. `beat-feel` leaves the locked bars as they are and works on the rest. The others
refuse a change that touches them: exit 5, `[locks.refused]` with the track, the bars and the lock, and no file is written,
also not the plan of `mgl patch`. Its `--dry-run` refuses the same. Unlock the material first, or leave it out of the
change. A change of a whole track with a locked section in it is refused, never done for half the track.

Locked bars keep their notes, controllers, pitch bends, program changes and chords, and the tempo, metre and
key that hold in them: compiling a plan with another `KEY` over the song is refused too. A pedal, controller, bend or
program change before the locked bars that still holds when they begin is refused as well; set it back before them. `mgl compile --base` keeps only the controllers that a `PATCH` in the plan
writes, so it refuses a song with a locked section that other controllers reach; unlock it or use `mgl patch`. They do not keep the settings of a
track that is not locked itself (instrument, channel, mute); lock the track for that. A locked muted track is written with its
notes, so it plays in the file; `mgl compile --out` names it in a `muted_part:` line before its `wrote` line (MG-4292).
`shape`, `beat-feel`, `kick-lock`, `harmonize`, `restyle`, `pipeline --project --out`, `song-from-source` and `av` name each
muted part they write as MIDI in the same line before their summary (`kick-lock --json`: in `muted_parts`); a `.mgproj` keeps
the mute, so it gets no line. Importing,
converting and exporting an unchanged song is never refused for its locks.

### Words fitted to a melody (`studio lyric fit`, MG-4123)

```text
midigenesis_ws studio lyric fit --project DIR --track ID --lyrics TEXT [--base-revision ID | --dry-run] [--json]
```

Fits your own words to the notes a part already has. Split the syllables with `-` and lead a stressed one with an
apostrophe: `'ev-ery 'night I 'call`. Each syllable gets one or more notes in a row, from the part's first note on; a
stressed syllable goes to a strong beat where the melody allows it (4/4: beats 1 and 3; 3/4: beat 1; 6/8: eighths 1
and 4). No note changes. The words are kept in the song as one version (needs `--base-revision`, the head you reviewed,
unless `--dry-run`, which only prints the report); a new fit of the same part replaces its words. On MIDI export the
part's track gets one lyric event per set syllable at its first note; a song without fitted words exports as before.
The window offers the same as Edit > Fit words to melody....

The report shows each set syllable with its first bar and number of notes, `stress: N of M stressed syllables on strong
beats` (or `no stress marks were given`), and the syllables that found no note: `left out: call`. An unknown part, a
part without notes, words that cannot be read or a melody of more than 4,096 note starts exit 5 with
`studio.validation.lyric`, and nothing is written. A fit changes no note, so a plan the song follows stays attached and its proposals stay available; a later note edit detaches it as usual.

Compiling a plan writes a new song without the fitted words. The studio's plan editor says so before: the first Apply
names the words, for example `Compiling drops the words fitted to the melody (Lead: "'ev-ery 'night"). The current
version stays in the history with these words (Undo returns to it).`, and only a second Apply compiles. `plan apply`
refuses with the same sentence (`ws.plan.replace`, exit 7) until you add `--replace`, and then names the dropped words in
`warnings`. In a document without a song workspace Apply compiles at once and names them afterwards. "Load MGL plan"
in the composer workbench names them in its message after loading. `midigenesis mgl compile --base` names them on standard
error, and the MCP tool `mgl.compile_candidate` names them in `heard` (MG-4820). The version before keeps
the words in every case; to have them in the new version, fit them again.

When a note moves after a fit, its syllable is left out of the exported file, never moved to another note. The export
names it on standard error, for example `midi_lyric_left_out: track 1 'Lead': 2 fitted syllables left out, no note starts
at their place any more: ery (bar 1), call (bar 2)`, with `export_drop: lyric_left_out=2`; fit the words again to place
them on the new notes.

### Generator strategies

```text
midigenesis strategies [--search TEXT] [--category C] [--role R] [--seed-policy P] [--include-disabled] [--pins FILE]
midigenesis preview ID [--param K=V[,K=V]] [--seed N] [--pins FILE] [--role R] [--start-bar N] [--bars N] [--strict] [--manifest FILE.json] [--out FILE.mid]
        [--key NOTE:scale [--chords PLAN] | --fit-parent CHART --dialect D --section N [--lane CODE]] [--fit-report FILE.json]
midigenesis preview ID --response [--bars N]
midigenesis preview --response-role ROLE [--bars N]
```

`strategies` prints one tab-separated line per strategy (id, roles, category, seed policy, name and, when pinned,
`pinned=<seed>`) and a count. `preview` runs one strategy in a fixed context (D minor, 128 BPM, 4/4, i-VI-III-VII)
with `--seed`, else the pinned seed from `--pins`, else 1, prints a summary line with the note count and a SHA-256
fingerprint, and writes a MIDI file with `--out`. Parameter values must be complete finite numbers; a fractional value
where only whole numbers act is rounded down with a warning, and `--strict` turns that into exit 5. A pins file looks
like `{"schema":"midigenesis.pins","version":1,"pins":{"<strategy id>":<seed>}}`.

**Strategy response (MG-3024).** `preview ID --response` runs the strategy in the fixed context with every setting
at its default and seed 1, then once per setting at its minimum and at its maximum (whole numbers for whole-number
settings; an opt-in setting switched on at its maximum) and at seeds 2, 3 and 4, and prints one JSON document
(`mg.strategy_response/1`): a line per setting and one for the seed, each `changed`, `unchanged`, `single_value` (the
setting has one value), `failed` (with its code) or `by_design` (the seed of a seed-independent strategy, not counted),
and a verdict: `flat` when nothing changed the notes, `responsive` when something did, `unknown` when a run failed and
nothing changed. `preview --response-role ROLE` prints the same for every enabled strategy of that role, in id order.
Only `--bars` may go with either option (exit 2 otherwise); an unknown role is exit 5 with the known roles. Nothing is
written.

**Key and chords (MG-3646).** `preview ID --key A:minor [--chords i,iv,v,i]` runs the strategy in that key over that
chord plan instead of the fixed context (roman numerals in the key or chord symbols, one per bar, cycled; without
`--chords` the key's own triads on degrees 1, 6, 3 and 7).
`preview ID --fit-parent CHART --dialect funk --section N [--lane CODE]` takes the key, the tempo, the metre and the length of section N of a chart, and its chords: the
section's `CHORDS` lines (a chart without a `KEY` line whose notes fit two or more keys equally well, or that has no pitched note, is refused: MG-5143), or else one triad per bar estimated from the section's other pitched lanes (`--lane` names the
lane the output is for, left out of the estimate). Output starts at the section's first tick, ready for a
`chart-replace` scope. The pitched output is then fitted: a note on a strong beat (beat 1, beat 3 in 4/4, beat 4 in
6/x) that is not a tone of its bar's chord moves to the nearest chord tone; any other note outside the key's scale moves
to the nearest scale tone; ties go down, no note lands on a pitch already starting at the same tick, and timing,
length, velocity and note count stay. Percussion is never fitted. One line `fit track=... key=... chords=...
source=given|diatonic|declared|estimated strong=N moved=M` follows the usual lines, and `--fit-report FILE.json`
writes `mg.fit.report/1` with every moved note (track, index, start, from, to, rule `chord` or `key`). `generate`
takes `--chords PLAN` or `--fit-parent ...` the same way: the song's chords become the plan, cycled per bar, and every
pitched non-drum track is fitted. Without these options both commands write exactly what they wrote before.
Refusals exit 5 with `[cli.fit]`, `[fit.plan_empty]`, `[fit.plan_chord]` or `[fit.plan_long]` and write nothing.

### Song factory briefs (MG-3653)

```text
midigenesis factory brief --profile ID --seed S [--title T] [--tempo N] [--metre A/B] [--swing N] [--scale "TONIC MODE"]
        [--family F] [--front L,L[,L,L]] [--grid "..."] [--hook "LANE:NOTE/STEPS,...^TOP"] [--form "DENSITY:NAME=BARS,..."]
        [--surprise T] [--ending T] [--out FILE.json]
midigenesis factory pool --profile ID --count N --seed S --out POOL.json
midigenesis factory check-pool POOL.json
midigenesis factory import POOL.tsv --profile ID --out POOL.json
```

`brief` turns a typed request into one full `mg.factory.brief/1`. It contains:
- tempo, metre, swing, scale and groove family;
- front lanes;
- the riff grid (the kick and bass pocket);
- the hook (lead lane, notes with lengths in sixteenths, top note);
- the form (density and sections);
- a surprise and an ending;
- `tempo_text: 2` in a compound metre (6/8, 12/8), and only there. The tempo of a brief is the felt one, the dotted
  quarter; a TEMPO line counts quarters. With this field the request says both: `Tempo: 88 bpm (felt). Write TEMPO 132
  (each beat is a dotted quarter: the felt 88 times 1.5)`. A brief stored without the field keeps the older line
  `Tempo: 88 bpm (felt)`, so a plan that was approved over an older pool keeps its bytes and still runs. Make the pool
  again with the same seed, or import it again, into a new file to get the number; the new plan needs its own approval;
- `derived`, which lists the fields the request did not give. Those fields are filled by a seeded rule that gives the same bytes on every platform;
- `sha256`.

The profiles are `funk` (76-130 bpm) and `industrial_metal` (80-180 bpm), with the lanes and modes of the MG-3602 brief profiles.

`pool` writes `mg.factory.pool/1`: N briefs (1-1000) numbered from 1, with unique titles and no near-duplicate pockets. A pocket within one hit of another under rotation counts as a near-duplicate. Brief n keeps its own seed, so `brief --seed` can rebuild it. An existing file is never overwritten: `[factory.exists]`, exit 5.

`check-pool` prints each problem as `brief <n>: <code>: <detail>`. Brief 0 is the pool itself. The codes are:
- `factory.pool_schema`;
- `factory.pool_missing`;
- `factory.pool_range`;
- `factory.pool_duplicate`;
- `factory.pool_hash`.

It exits 5 when there is any problem. `factory.pool_names_artist` refuses a brief whose texts name an artist, band or record from the versioned guard list (`names@1`, printed in the summary line).

`import` reads a 13-column tab-separated pool and writes it as `mg.factory.pool/1` with `origin: imported`. The columns are number, title, tempo, metre, tuning, scale, family, front_lanes, riff_grid, hook, form, surprise and ending, under a header line of those names. Some columns are read specially:
- `SWING NN` in the tuning column gives the swing;
- front lanes are two-digit lane numbers in the dialect's track order;
- the hook and form are kept as text.

`check-pool` then checks the imported briefs, with every note the hook names required to be in the scale. A wrong header or column count is refused with `factory.import`, naming the line.

Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation. The command makes no model call and uses no network.

### Song factory prompts (MG-3654, MG-3667)

```text
midigenesis factory sheets [--set fresh|legacy|harness|all | --show NAME]
midigenesis factory prompt --sheet ID@VER|FILE.json --brief BRIEF.json|POOL.json [--number N] [--out-dir DIR]
    [--x1-brief-sha256 HEX [--sent-brief FILE] [--x1-twist 0-3]]
```

`sheets` lists the six built-in prompt sheets (`funk-legacy@1`, `funk-chart2@1`, `funk-chart3@1` and the three `industrial-…@1`) with their dialect, chart version, placement and sha256. A sheet (`mg.factory.sheet/1`) pins:
- the system text;
- the template, with the slots `<<BRIEF>>`, `<<SCALE>>`, `<<METRE>>`, `<<TUNING>>`, `<<LANES>>`, `<<FORMAT>>` and `<<EXAMPLE>>`;
- the chart format guide and an example chart, for one dialect and chart version.

`prompt` fills the sheet's slots for one brief (from a pool, `--number N` picks it). It prints the manifest (`mg.factory.prompt/1`): the sheet and its parts' hashes, the hashes of the generated parts, the brief hash, and the sha256 and size of the system and user texts. With `--out-dir`, it writes `system.txt`, `user.txt` and `prompt.json` into a new or empty folder; it never overwrites. Refusals exit 5:
- `factory.sheet_schema`, `factory.sheet_dialect`, `factory.sheet_slot` and `factory.sheet_too_long` for a bad sheet;
- `factory.sheet_profile` when the brief's profile does not match the sheet's dialect;
- `factory.brief_range` for a brief that fails its checks.

**Harness sheets** (MG-3654 amendment 004, `--set harness`): `funk-harness-used-001-200@1` and `industrial-harness-1212@1` send exactly the system text, template, format guide and example chart the earlier harness sent for the 400 songs' main runs, from embedded, fingerprinted resources (the legacy arm's byte lock). Their brief slot is filled as for any sheet. `--x1-brief-sha256 HEX` is X1, the continuity re-assembly of one of the 400: the brief slot takes the song's brief exactly as it was sent (`--sent-brief FILE`), or else the regenerated brief, and the prompt is refused with `factory.continuity_brief` (exit 5) unless that text hashes to the recorded per-song hash, or when the sheet is not a harness sheet. `--x1-twist K` (amendment 005) inserts the pinned industrial twist block K (1-3, as the harness's twists.py wrote it) right before the one `HOW TO WORK` line. The manifest then records `continuity` {mode `x1`, brief_source `sent` or `regenerated`, brief_sha256, twist, twist_sha256}. Outside X1 a harness sheet refuses any twist block in its text with `factory.harness_twist` (exit 5).

A sheet file may carry **twists** (MG-3667): `variants` (named texts, ids of a-z, 0-9 and -) and `assign`, either `{"rule": "mod", "divisor": D, "map": [D ids or "none"]}` (brief n gets `map[n mod D]`) or `{"rule": "seeded", "none_weight": W}`. The template then has one `<<TWIST>>` slot, filled with the chosen text (empty for none), and the manifest records `variant` {id, sha256, rule}. Twists are part of the sheet and its hash; a prompt is never edited after it is assembled. A bad table, or a mod rule with a single brief, is refused with `factory.sheet_variant`.

**A sheet in a factory arm (MG-3654 amendment 006).** `factory sheets --show NAME` prints one built-in, legacy or harness sheet as
its canonical JSON with its sha256, ready to pin or to copy into a sheet file. A factory arm (`mg.factory.arm/1`) runs
`create-v1` by default; to run a sheet instead it names `"sheet"` (a built-in, legacy or harness sheet name `id@version`, or a sheet file relative to
the arm file) and pins `"sheet_sha256"`, the sheet's hash. The pool must be an MG-3653 brief pool: each brief is
assembled with the sheet as `factory prompt` does, and each cell's `request.txt` and `system.txt` are frozen in the run
folder with their hashes in `run.json`. A sheet whose hash differs from the pin is refused (`factory.sheet_pin`), a cell
list is refused (`factory.sheet_pool`), `factory ask` refuses a sheet arm (`factory.sheet_ask`), and a run folder never
mixes sheets: the arm label covers the sheet hash, so another sheet on the same folder is `factory.mixed`. The run's
envelope names the sheet in `label.format_version` as `NAME sha256:HASH` (`create-v1` stays the bare name).

### Song factory parity proof (MG-3666)

`midigenesis factory parity --catalogue DIR --status FILE --profile funk|industrial [--overrides FILE]
[--reason-map FILE] [--prints FILE] [--catalogue ...] [--rules judge-400|judge-strict] [--fake-run DIR
--expected FILE] --out REPORT.json [--json]` proves the factory against the harness that made the 400 songs (owner
decision 200). For each row of a harness status table (columns found by name: `number`, `state`, `reasons`, and
`folder` when present) it re-reads the song's newest chart source (`source.txt`, `source-vN.txt`) and re-judges it
with the post-step (`factory post`, rule set `judge-400` by default) in a scratch song folder beside the report, with
no model call. That folder, `REPORT.songs`, stays after the run; the next run with the same `--out` replaces the folder and
the report. Each scratch song's record is a version 2 record with route `none` and purpose `conformance` (a
version 1 record when the program's sha256 cannot be read). Each row is `agree` (delivered and ready, or held and held), `differ` (with both sides' rules),
`override` (listed in `--overrides`: number, rule, author, reason, tab separated), `import` (override rule `import`, not
judged) or `missing` (no folder or no chart). The rebuilt MIDI is compared with the folder's newest `.mid`; files
that differ only in the conductor's text events (the harness's credit line) count as equal, with the note
`midi_credit_text_only`; a file whose note tracks are equal but whose conductor differs otherwise (tempo, key or
markers as an older build wrote them) is not equal and is noted `midi_conductor_only`. A chart that today's
checker refuses builds no MIDI: the row has `midi_built: false`, `midi_equal: null` and the note `midi_not_built`,
and counts in the total `midi_not_built`, never `midi_differ`. The report's `build` names the re-judging build
(`engineVersion`, `sourceCommit`, `binary_sha256` and the rest of `--version --json`). With
`--reason-map` (JSON, harness reason prefix to rule code) a held song's reasons are compared too. `--fake-run` counts an
MG-3656 run folder (cells, states, joins, seam kinds, attempts, reruns, mock and real records) against an
`mg.factory.parity.expected/1` record. The report `mg.factory.parity/1` holds rows, totals per profile, the run counts
and differences, `backend` and `real_calls` (always 0), and its own sha256; it repeats byte for byte. The report is
never written inside a catalogue or MidiGenesis-out (`factory.parity_out_path`), a missing column is named
(`factory.parity_status_column`), and an API-key variable refuses the proof (`factory.parity_key_variable`). Exit 0 clean,
5 a difference or a missing song.

### Song factory records (MG-3659)

```text
midigenesis factory record init DIR --header FILE.json
midigenesis factory record event DIR --kind K --author-kind person|tool|agent --author NAME [--author-version V]
        [--session ID] [--reason TEXT] [--file REL]... [--data FILE.json]
midigenesis factory record check DIR [--study]
midigenesis factory record show DIR
```

A song folder holds `record.json` (`mg.factory.song/1`), written once before the first send, and `events.jsonl`, one hash-chained `mg.factory.event/1` line per event, append only. The header names the run, cell, purpose (study, pilot, smoke or dev), mock flag, build, brief, prompt manifest, arm and route (CLI version and flags, or API model and key label), and consent. Each event names its kind (send, result, join, repair, revise, hand_edit, rebuild, rerender, step, override, decision, state), its author, reason, the time in Coordinated Universal Time (UTC) and in US Eastern time (EST), and the sha256 of every file it touched before and after.

`check` reports each problem as `record <code>: <detail>` and exits 5 when there is any:
- `factory.record_chain`: an event deleted, reordered, edited or cut, or a send while another is open;
- `factory.record_mismatch`: a file differs from its last recorded hash (a change with no event);
- `factory.record_unrecorded`: a file in the folder that no event names;
- `factory.record_schema` and `factory.record_secret` (a key-like value in the record);
- with `--study`, `factory.record_not_study` for a record whose purpose is not study or which is a mock.

A send with no result reads as state `uncertain`, never as a failure, and is not resent. `init` refuses an existing record with `factory.record_exists`. `show` lists the events and the chain head. No secret is ever written.

Two programs can add to one record: each waits up to 5 seconds for the other, then refuses with `factory.record_busy` and doesn't add the entry. When a write fails (a full disk, for example), the unfinished line is removed and the log is as it was before. A log that was cut off earlier is refused with `factory.record_chain` and never repaired by the program.

Version 2 records (`mg.factory.song/2`, MG-3689) add to the header `build.binary_sha256`, `build.gated` (true needs
`build.gate_ref`, the gate record it claims), `protocol_sha256` (a sha256 or null) and the optional MG-3690 order stamp
`order {seed, position, order_sha256}`. They allow purpose `conformance` and route `none` (no `cli` or `api` block; a send
is refused with `factory.record_route_none`; a study record cannot use it). Version 1 records are read and written as
before.

```text
midigenesis factory record event DIR --kind result --attempt ATTEMPT.json --file REL [--file REL]... --author-kind K --author NAME ...
```

`--attempt` builds the result from the runner's attempt record (`mg.factory.attempt/1`): the reply hash, the model the
route reported as serving the reply (`served_model`, with `served_by`, the route), the requested model from the header,
the attempt file's sha256 and its order stamp. A named file must hold the reply. Only a finished answer is taken: class `ok` with
state `replied`, or class `safety_retried` that a person accepted with `factory accept-retry`. Every other class is refused by name
(`factory.record_attempt`; the same rule holds for `factory record from-cell` and `factory post`). It also refuses a mock flag, cell, order or reply that disagree (`factory.record_attempt_mismatch`), and
needs a version 2 record and `--kind result` without `--data` (exit 2).

In a version 2 study record a `hand_edit` or `override` is refused (`factory.record_study_edit`); in other version 2
records it is accepted and `check` and `show` print it as `flag factory.record_hand_edit|override: event N: REASON`
(flags do not change the exit code). `check --study` of a version 2 record also refuses an ok result with no served model
(`factory.record_no_served_model`), a null protocol (`factory.record_no_protocol`) and a pending edit trace
(`factory.record_trace_pending`). `factory post ... --trace TRACE.json` names the chart's MG-3649 edit trace
(`mg.edit.trace/1`, or a list of them; another schema is `factory.post_trace`); in a version 2 record the post-step's chart
event carries `trace {state, sha256}`: `recorded` with the file's sha256, `none` for a first reply without one, and
`pending` otherwise until a later `step` event named `trace` records it. Other records cite a song record by its header
sha256 and chain head (MG-3686).

```text
midigenesis factory record from-cell --run RUN --cell N --song DIR [--pool POOL.json] [--sent-briefs FILE] [--gate-ref TEXT]
```

`from-cell` (MG-3771) turns a replied run cell into a version 2 song record with no hand assembly and sends nothing. It
reads `run.json`, the cell's `request.txt` and `system.txt`, its latest attempt's `record.json` and song text, and
the brief pool (`--pool`, default `pool.json` beside the run folder). It writes `record.json`, the copied texts and two
events, a `send` and an `ok` result built as `--attempt` builds it, stamped with the attempt's original send and reply
times. The header takes the run id, the build, the brief and seed from the pool, the re-assembled prompt manifest's
sha256, the arm, the send identity's cli block, the consent receipt and the order stamp from the run. A `from_cell`
block (`mg.factory.from_cell/1`) names the attempt used and lists every field taken from a fallback, as it does for
folders written before this change: run id from the run label, version and commit from `envelope.json`, the binary from
the bench settings, the gate from `--gate-ref` (else `gated` false) and times from the epoch fields. The output is one
line, `from-cell: cell N attempt K header SHA fallbacks n`, then one `fallback FIELD: SOURCE` line per fallback.

A plan with stored briefs (`sent_briefs` in the arm) sent its own brief texts, not the pool's (MG-4228). For such a cell the command
reads the plan's list (`--sent-briefs`, default `sent-briefs.json` beside the run folder) and this cell's brief file. The list must have the
sha256 that the plan keeps, and the brief the one in the list. The pool file must have the plan's sha256 too, because the seed and the hash
of the pool's brief come from it and the sent text doesn't prove them. The song folder then holds the text as `brief.txt`, the header's
`brief.sha256` is its hash, and `from_cell.brief` says `source: plan` with the hash of the list, the hash of the pool's brief and the twist
if it is not 0. A record without `from_cell.brief` has the pool's brief. The run folder keeps only the list's hash, so keep the
list and the brief files.

Every refusal writes nothing. It exits 5, or 3 when a file cannot be read and 4 when a file is not valid JSON:
- `factory.from_cell_refused`: not replied, ok, done or model-reached; a mock, void or plugin-loaded attempt; no
  attempt; or a text whose bytes do not match its recorded sha256.
- `factory.from_cell_route`: a non-cli arm.
- `factory.from_cell_prompt`: the prompt re-assembles to another user, system or brief sha256.
- `factory.from_cell_pool`: an unusable pool; or, for a plan with stored briefs, a pool file that is not the plan's (the message names the
  cell and both hashes). Name the pool that the plan was made with: `--pool FILE`.
- `factory.from_cell_brief`: the plan's list of stored briefs is missing, is another list, has no entry for the cell, or the brief was
  changed (the message names the cell and both hashes); or `--sent-briefs` for a plan without stored briefs.
- `factory.from_cell_build`: the making build cannot be named.
- `factory.record_exists`: the song folder holds files, or another program put a file there while the record was being made. That file is
  not changed. After a failure the command removes only the files it made itself.

Post, deliver and notes follow as before.

### Song factory rebuilds and run decisions (MG-3672)

```text
midigenesis factory rebuild DIR --chart REL --midi REL --dialect funk|industrial --builder ID
        --author-kind person|tool|agent --author NAME [--author-version V] [--session S] --reason TEXT [--credit TEXT]
midigenesis factory decision add RUN --rule R --value V --author-kind K --author NAME [--author-version V]
        [--session S] --reason TEXT [--ref TEXT]
midigenesis factory decision check|show RUN
```

`rebuild` regenerates a song's MIDI from its recorded chart with the product's chart builder. `--builder` must name that builder (`mgchart-timing/1` today), so a record never claims a builder that did not run. The song's record must check clean for the chart and the MIDI: a file changed since its last event is refused with `factory.record_mismatch`, a broken log with `factory.record_chain`, and a chart that does not build with `factory.rebuild_chart`. A drum row that stops inside a bar is filled with rests when the record says that the song came from one reply (its first attempt was posted with a filled row); standard error then names the row with its line, steps, pattern and sections (`warning chart.count.bar_steps: ...`), and the event keeps the text. For a song from several replies, or when the record does not say, such a chart is refused, because text may be missing there (MG-4253). Nothing is written when a rebuild is refused. The MIDI is rewritten only when its bytes change. Either way a `rebuild` event records the author, the reason, the builder, the chart hash and the MIDI hash before and after, and the command prints `rebuild: <midi> changed|unchanged <sha256> event <n>`. Delivery copies and indexes are left to the delivery step.

`decision add` appends a run decision (a guard threshold, an exemption, a builder tolerance change) to `RUN/decisions.jsonl`. Each decision is a hash-chained `decision` event with a rule, a value, an optional reference to an owner decision, an author and a reason. `decision check` verifies the chain (exit 5 on any problem) and `decision show` lists the decisions.

### Song factory listening notes (MG-3663)

```
midigenesis factory notes write DIR
midigenesis factory notes check DIR
midigenesis factory notes show DIR
```

`write` renders the song's `notes.txt` only from its record: run and cell, how it was made, whether anyone has listened
(`Listening: not listened to yet.` until a person records a `listen` event), the measured facts of the latest `scores`
step (guards, not quality), places to listen, the twist, check remarks, likeness remarks, the read-back of the brief and
any overrides. A held song's notes start with `HELD BACK:` and its reasons. `check` regenerates the notes and reports
`factory.notes_stale` when the file was edited by hand or the record moved on, and `show` prints them without writing.
`write` replaces `notes.txt` without asking: text you added by hand is lost. Keep a remark with `factory record event`
instead (below).
Tool-written text with a quality phrase such as "sounds good" is refused (`factory.notes_quality`). A person records
listening with `factory record event DIR --kind listen --author-kind person --author NAME --data LISTEN.json`, where
the data is `{"text": "...", "where": "bar 33"}`.

### Song factory listen-first picks (MG-3664)

```text
midigenesis factory pick RUN [--count N]      # N from 1 to 200, default 20
```

Chooses up to N songs to play first from a run folder of song records. It considers only delivered songs whose
record check is clean and whose recorded MIDI file still matches its hash. It picks the songs that differ most
from each other: it starts with the lowest song number, then repeatedly adds the song farthest from those already
picked. Tempo counts up to 1 point (a full point at 40 bpm apart), and each different family, metre, scale or feel
counts 1 point. Ties go to the lower song number. No score ranks the songs.

The pick writes copies named `NN - song CCCC - TITLE.mid` into `RUN/0 Play first/`, together with:

- `READ ME.txt`, which says the songs differ most, that nobody has listened to them yet, and that the numbers are
  guards rather than quality judgements;
- `0 Play first.m3u8`;
- `picks.json` (`mg.factory.picks/1`: the rule, every candidate's facts, the skipped songs with their reasons and
  the picks).

When you pick again, the earlier contents move to `earlier picks/K`. Nothing is deleted.

Refusals exit with code 5:

| Code | When |
|------|------|
| `factory.pick_count` | N is outside 1 to 200. |
| `factory.pick_out_repo` | The run path is inside `MidiGenesis-out`. |
| `factory.pick_empty` | No song is eligible. |

An I/O failure exits with code 3.

### No-LLM conformance companion (MG-3674)

These commands generate synthetic, non-musical charts that use every chart directive type in both dialects and in
chart versions 1, 2 and 3. They then record what the product itself reports for each chart.

```text
midigenesis nollm generate --seed S --count N --out DIR
midigenesis nollm run FIXTURES --outcomes-sha256 H --out DIR
```

- **generate** writes `F0001.chart` .. and `manifest.json` (`mg.nollm.fixtures/1`). For each chart the manifest gives
  its seed, sha256, dialect, version, directives with their line numbers, and seeded edit plans (repitch, add, remove,
  replace, empty). The output is byte-identical for the same seed and count.
- **run** needs research's posted sha256 of its frozen expected outcomes. For each chart it records:
  - the chart check verbatim;
  - the MIDI export sha256, or the product's refusal;
  - each edit's extract and write result.
  Where a stage did not run, it records `no product report`.
- `--class take-bounds` (amendment 001) writes the single-directive take-bounds class (the chart `TAKE` directive) instead. It has 29 fixed cases,
  T0001 onward: ticks just inside, at and past the section end, and the reader's 0..1e8 bounds. The default class is
  `mixed`.
- **run** also writes one song folder per chart, `DIR/songs/<fixture>/` (amendment 002), in the factory's song-folder
  layout. Each folder holds:
  - `record.json`: a `mg.factory.song/2` record with purpose `conformance` and route `none`, naming the program's
    sha256, the fixture and its hashes, research's outcome hash, the `run.json` sha256 and the hash of the fixture's
    row;
  - `chart.mgchart` and `song.mid` (when the product exported one);
  - `provenance.json`, an MG-3686 forward record with no send;
  - `events.jsonl`, with the steps chart, midi (when exported) and provenance.

  `factory record check` and `factory provenance check` read these folders. Nothing is sent and nothing costs money.
  `run.json`, `midi/` and `edits/` are byte-identical to a run without the records.
- No file states an expected effect. Research owns the expected outcomes and their adjudication (decision 209).
- Both commands refuse, with exit 5, a folder that is not empty (`nollm.out_not_empty`) or that lies inside
  MidiGenesis-out (`nollm.out_repo`).
- Other refusals, also exit 5: `nollm.count` (count outside 1..5000), `nollm.outcomes_hash`, `nollm.manifest` and
  `nollm.fixture_digest`.
- Usage errors exit 2.

### Arm evidence envelope (MG-3679)

Every factory run or rerun (not plan or a dry run) and every experiment arm (MG-3651) writes `envelope.json` in its
folder (`mg.arm.envelope/1`): the treatment (`gen`, `morph` or `conformance`), purpose, the nine label fields (dialect,
route, model, cli_version, effort, flags, format_version, judge_version, brief_pool_sha256), the intended cells with
their parent hashes, one outcome per cell (`delivered` with its output sha256, `refused`/`failed` with a code, `alias`,
`omitted` with a reason, `pending`), scope, parameters, the builds that made and scored the items, the declared controls,
coverage, the verdict and its reasons, and its own sha256. It holds facts and hashes only.

```text
midigenesis envelope write --draft DRAFT.json --dir ARM_DIR
midigenesis envelope check ENVELOPE.json [--study]
midigenesis envelope pool A.json B.json ... [--out POOL.json]
```

- **write** completes a draft (the writer fills `schema`, `state`, `study_eligible`, `written_at`, `envelope_sha256`
  and the control reasons) and refuses a draft that sets any of them (`envelope.override`). It replaces an
  `envelope.json` that is already in the folder, also one that a factory run wrote: use a new folder for each arm.
- **check** exits 0 when valid, 3 when the controls are flagged (`controls.disagreement`: repeats of one kind, fixture
  and build differ; `controls.incomplete`: a morph or conformance arm has fewer than 3 `unchanged` and 3 `same_seed`
  controls per fixture and build), 2 when refused: `envelope.schema`, `envelope.override` (an unknown field, or an
  `override`/`overrides` key anywhere), `envelope.edited` (the content does not match its hash or its derived values),
  `envelope.reconcile` (an outcome for an unknown cell, two outcomes for one cell, a cell without one, an alias of a
  cell that was not delivered). `--study` also refuses `study.purpose`, `study.unpinned`, `study.label` (dialect
  unknown) and `study.controls`.
- **pool** joins envelopes of one treatment and one label only (`envelope.treatment_mixed`, `envelope.label_mixed`). Its
  `--out` file is replaced when it exists.
- `factory plan|run --purpose study` needs `--protocol-sha256` and `--pin-lock-sha256` (pinned in `run.json`);
  without them nothing is planned or sent (`study.unpinned`). The hashes on another purpose are refused
  (`study.purpose`). The dialect comes from an MG-3653 pool's profiles or from `--dialect` for a cell list.
- The dialect of a cell list (MG-4210): give `--dialect` once, at `factory plan`. It is written into `run.json`, printed as `dialect D` and
  approved with the plan. `factory run`, `factory rerun`, `--detach` and the studio then use it. Another dialect is refused with
  `factory.dialect_changed` and nothing is sent. `factory plan --dialect` on an older plan without a dialect is refused too: give `--dialect` at
  `factory run`, or plan a new folder. The run folder then keeps that dialect in `dialect.json`: later runs use it, and another one is refused with
  `factory.dialect_changed`. A `dialect.json` that can't be read is refused with `factory.dialect_unreadable`; put it back or plan a new folder.
  Without any dialect a run works as before, but a song cut inside a line is held, and its note says that no dialect was given to read the cut against.
  Such a folder may still get a dialect later: give `--dialect` at the next `factory run` or `factory rerun`. It holds for the songs sent from then on; a
  song that is held already stays held until a person accepts it (`factory accept-join`) or it is sent again.
- An experiment arm may declare `controls` (`{kind: unchanged|same_seed, item, repeats}`; `unchanged` exports the
  parent again, `same_seed` runs the item's plan again in `controls/`). They are never item attempts.
- Amendment 001 (all fields optional):
  - `guards` lists `{name, cell, scope: absolute|root_relative, applicability: applied|inapplicable, reason, result}`.
    A root-relative guard applied to a root cell (no parent, or any cell of a factory run) is refused with
    `envelope.guard_self_root`: record it as `inapplicable` with a reason. Other applicability errors are refused with
    `envelope.guard_applicability`.
  - `verdict.success: true` is refused with `envelope.success_unsupported` in any of these cases:
    - a `controls.*` reason is shown;
    - an outcome is pending;
    - an applied guard is pending or failed;
    - a cell's `first_attempt` is `held`, or an attempt greater than 1 does not name its first attempt.
  - An `unchanged` control names `input_sha256`, the bytes it must reproduce. A morph or conformance arm is flagged
    with:
    - `controls.changed_output` when the output differs from `input_sha256`;
    - `controls.unchecked` when `input_sha256` is not named;
    - `controls.unrepeated` when there are fewer than 2 distinct repeats per fixture and build.

### Interleaved factory runs (MG-3690)

```text
midigenesis factory interleave --plan INTERLEAVE.json --out DIR [--dry-run] [--cap-cells N] [--unattended]
```

`factory interleave` sends the cells of 2 to 16 factory runs in one seeded order. No arm then gets all the early or
all the late sends.

- **The plan**: `mg.factory.interleave/1` holds `order_seed` (0..2^63-1) and `runs`, each `{name, arm, pool, run}`.
  Paths are relative to the plan file. Names and folders are unique, and there is no pilot. A bad plan is refused with
  `factory.interleave`.
- **The order**: one seeded permutation of every (run, cell) pair. It uses SplitMix64 with Fisher-Yates over the
  runs in plan order and each pool's cells in order. The order is written once to `DIR/order.json`
  (`mg.factory.order/1`: positions `{position, run, cell}` and `order_sha256`). The same seed gives a byte-identical
  file.
- **Planning**: every run's `run.json` pins `interleave {name, order_seed, order_sha256, positions}`, so each run's
  consent (`factory consent --run FOLDER --plan-sha256 SHA`, using the sha256 that `--dry-run` prints) covers its
  place in the order.
- **Sending**: positions go one at a time, in order. Each one is the first attempt of its cell in its own run, through
  that run's gates. Each record carries `order {seed, position, order_sha256}`, and each run's envelope holds
  `order_seed` and `order_sha256` in `parameters`. `DIR/progress.tsv` gets one line per position: position, run,
  cell, state and code.
- **Halts and resume**:
  - A pause, a stop, the cap or a refusal (for example `consent.required`) stops the whole interleave at that
    position.
  - The same command later resumes at the first position without an attempt. Nothing is resent.
  - Another seed, plan, run or pool in the same `--out` folder is refused with `factory.order_changed`.
  - Exit codes: 0 done, 3 a cell open, 4 paused or cap, 5 stopped, 2 refused.

### Production MIDI export

```text
midigenesis midi-export FILE.mid|FILE.mgproj --dir DIR [--name NAME]
        [--articulations none|keyswitch-basic|cc-basic|MAP.json] [--lanes LANES.json] [--exclude-muted]
        [--no-program-changes] [--song-marks] [--clips all|NAME,NAME=FIRST-LAST,...]
midigenesis midi-export FILE.mid|FILE.mgproj --preview [the same options without --dir and --name]
```

`--preview` lists the keyswitches and controller events the export would add, and writes nothing. Without it the command writes `DIR/NAME/` with `NAME.mid`, `stems/NN-<track>.mid`, `stems.json` and `daw_import_checklist.md`, ready to
drag into a DAW. Missing folders of `DIR` are made, and removed again if the export fails. It never changes the project and never overwrites an existing `DIR/NAME` (exit 3). `--exclude-muted`
leaves muted tracks out of the song file and the stems. Each muted part is named in a `muted_part:` line, which says whether it is in the MIDI files. `--no-program-changes` writes no program changes and no bank selects, for tracks
whose sounds are chosen in the DAW. `--clips all` also writes every section as a clip, `clips/<section>/NN-<track>.mid`; a list names
sections and bars instead (`--clips "chorus 2,hook=9-12"`, bars from 1). A track whose last pitch bend is not at centre gets a bend back to centre at its end, named on a `midi_bend_centred:` line. When the MIDI file could only be written by changing a note of a locked track or a locked note (two overlapping notes of one key), the export is refused with `production.locked_track` (exit 5) naming the track; nothing is written. A section name that comes twice gets a number from 2 on. An unknown name
exits 5 and lists the names, an empty item exits 2; `--preview` lists the clips too. `studio export --format production` writes the same folder for a stored version of a song. Articulation maps and controller lanes: [production MIDI export](../guides/professional.md#production-midi-export-mg-295).

`studio export --input SONG --format wav --out DIR` (MG-1725) plays a stored version with the built-in sounds and writes `DIR/song.wav`
(16 bit, stereo) with its manifest. `--revision ID` names the version; without it the newest one is played. The manifest holds the
version, the length, the peak level and the SHA-256 of the file. `--exclude-muted` is refused, because muted tracks are silent anyway.
With `--format mid`, `musicxml`, `package` or `production`, the result lists each muted part in `muted_parts` and says whether it is
in the files (MusicXML: "the score"); `studio snapshot --out FILE.mid` and `studio album export` do the same (the album prefixes the
track id). The field is absent when nothing is muted, and the files do not change (MG-4292).

Change note (MG-878, 2026-12-06): an input file that cannot be read (missing, not a file, no access) exits 3 (I/O), as
for `analyze`; it exited 4 before. A file that is read but is not a song still exits 4.

### Lanes of a DAW set

```text
midigenesis lanes export SONG --layout LAYOUT (--out FILE.mid [--replace] | --dir DIR [--name NAME])
        [--keep-empty] [--keep-sounds] [--exclude-muted] [--assign "PART=LANE,..."] [--report FILE.json]
midigenesis lanes album SONG [SONG ...] --layout LAYOUT --dir DIR [--assign "PART=LANE,..."] [--keep-sounds] [--exclude-muted] [--report FILE.json]
midigenesis lanes list [--dir DIR] | show LAYOUT [--json] | check FILE | copy LAYOUT --out FILE | set FILE --lane N ... | remove FILE --lane N
```

`LAYOUT` is a shipped name (`industrial-26`, `general-14`) or a layout file. Drum parts are divided by drum, a part that no
lane takes gets its own track, and the output says where everything went. `album` writes one file per song with every lane. Exit codes: 2 usage, 3 file, 4 not readable, 5
refused layout or export. The song is never changed. More: [songs on the lanes of a DAW set](../guides/professional.md#reference-songs-on-the-lanes-of-a-daw-set).

### Implausible MIDI values

Importing or checking a MIDI file (`midigenesis validate`, `midigenesis_ws import`, studio commands with a MIDI
`--input`) keeps the song as it is read and names every implausible value in one warning line,
`<code> at track <N> tick <T>: value <V>; <what was done>` (`at end tick <T>` for the song length) (MG-879):

| Code | Plausible range |
|---|---|
| `import.tempo_out_of_range` | 10 to 1000 BPM (6,000,000 to 60,000 microseconds per quarter); the tempo is kept |
| `import.meter_zero_numerator` | numerator 1 or more; 0 is imported as 1 |
| `import.meter_denominator_out_of_range` | denominator 1 to 64 (exponent 0 to 6); a larger one is imported as 64 |
| `import.too_long` | at most 1024 bars (the MGL section limit) |

`midigenesis_ws import` names in the same line form, one line each, a channel that changes to another instrument after
its first note (`import.channel_instrument_change`, value `instrument <old> -> <new>`, 1-based, in any file format): the
notes of that channel stay in one part, which keeps the change. A format 0 file gives one part per channel, named
`<track name> ch<channel>` (MG-1606).

A zip archive (a file that starts with the zip signature, whatever its name, `.mxl` included) is refused before anything
is made, with exit 2 and `ws.import.zip`: unzip it and import each `.mid`, `.musicxml`, `.mgproj` or `.mgl` file; a
`.mgarchive` opens with `midigenesis_ws restore`. A limit error gives the value and the limit with units, for example
`render lasts 1250 seconds, limit 1200 seconds` (MG-1607).

The other `midigenesis` commands that read a song file (`render`, `analyze` and the rest) print the same warnings on the
error output, one line each: the line above after `warning `, every other import warning as `warning [<code>] <message>`
(for example `import.meta_unsupported` for a lyric the song cannot keep). Their output and files do not change (MG-2742).

`midigenesis_ws import` also (MG-2742):

- keeps a track whose chunk is complete but has no End Of Track mark, with the warning `import.missing_eot xN` (N tracks;
  every other reader still refuses such a file with `midi.missing_eot`);
- says which of tempo, time signature and key signature the file does not set at tick 0, so that 120 qpm, 4/4 or no key
  were assumed: `import.defaults_assumed: the file sets no key signature at tick 0; the import assumed no key`.

### MIDI files from other programs

Where a MIDI file is opened as a song (`midigenesis` commands that take a song file, `midigenesis_ws import` and `reimport`, and the Studio's
import):

- **Title** (MG-1657): the name of the file's first track; when it has none, the file name without its extension.
- **Bass** (MG-2234): when no track with notes has a bass program, the lowest track that plays one note at a time, with its middle pitch
  below C3 (MIDI note 48), is imported as the bass. Only its role changes. `midigenesis validate` and `midigenesis_ws import` report it as
  `import.bass_from_register`; the other commands print it as a `note:` in the error output.
- **Program reading** (MG-4724): `midigenesis analyze --role-reading program_v1|program_v2` and `midigenesis_ws import FILE --into DIR
  --role-reading program_v1|program_v2` choose how a part's program is read; `program_v1` is the default and reads as before. Under
  `program_v2` each part with notes, not on channel 10, takes the program in force at its own first note: the last program change on its
  channel in its own track at or before that note, else the last one on its port and channel in any track at or before it. So a bass set
  up on another track, or set a little before its first note, is read as the bass. A part without notes whose program says bass is
  `other`. Under `program_v2` the register note reads `track '<t>' plays one low note at a time, and no track is a bass by its program
  under program_v2 (the program in force at each part's first note); it is imported as the bass by register`. Any other value is refused
  with exit code 2 and `--role-reading must be program_v1 or program_v2`; `midigenesis_ws import` then writes nothing. Nothing about the
  reading is stored in the song or the workspace.
- **Limits** (MG-1601): 64 MiB, 256 tracks, 4,000,000 events, 1 MiB for one text or system message, time up to 2^40 ticks. A file over a
  limit is refused; the message has the actual value and the limit.
- **Damaged files** (MG-1604): refused, unless you ask for what can be read. With `--lenient`, `midigenesis validate` and `midigenesis_ws
  import` keep every note up to the damage in each track and list each loss with a code and a count, for example
  `midi.track_cut` (bytes not read) and `midi.open_note_closed` (notes without an end, closed at the end of their track). The Studio
  shows the same list and asks first. `reimport` always refuses a damaged file. The limits hold here too. A normal import reads only the
  tracks the header names; when the file has more, it names those it left out (`import.tracks_left_out`, up to 256 names), and it says so
  when there are bytes after the end mark of a track (`import.bytes_left_out`).
- **Instruments** (MG-4868): where you import a file (`midigenesis_ws import` and `reimport`, the Studio's import) or a command of
  `midigenesis` writes or plays the song (`export`, `midi-export`, `export-guided`, `av`, `part-clip`, `render`, `harmonize`, `restyle`,
  `shape`, `beat-feel`, `kick-lock`, `song-from-source`), a part without its own program change at the start gets the one that another track sets for its channel and
  port at the start, for example a set-up track without notes. A part whose first program change comes later gets no other sound
  before it. `import.program_unused` names the channels with an instrument on which no part plays. After the start of the song a
  bank select that stands before a program change stays before it. A song that was imported earlier keeps what it has: import the
  file again to get its instruments and the order of bank and program. Commands that only analyse a file read it as before, and so do
  `lanes export`, `lanes album`, `seam-preview`, `mgl decompile` and `chart-import`: they don't see the instruments of a set-up track.
  A song from two MIDI ports is exported as two files. `reimport` of one of them gives a version with the parts of that file only, names
  the others as left out, and keeps the version before it.
- **Small losses are named** (MG-4869), by `midigenesis_ws import` and `reimport`, the Studio's import and `midigenesis export`. Losses:
  `import.pedal_at_note_end` (a pedal goes down just as a note ends; an exported file has the pedal first), `import.silence_at_end` (whole
  bars of silence after the last event) and `import.text_unreadable` (names in the Japanese encoding Shift JIS, which is not read). Notes:
  `import.copyright_kept_here` (the copyright line is not written into an exported file) and `import.key_respelled` (6 or 7 flats and 7
  sharps come out with the other signs and sound the same). Names, markers and the copyright line are read as UTF-8, UTF-16 or Latin-1.
  A gap longer than 268,435,455 ticks is written in steps with empty text events, which are not shown when the file is read again.
- **Sections and chords** (MG-1602): markers become sections. When a file names none, `midigenesis_ws import --estimate` and the check box
  "Estimate sections and chords" in the Studio's "Develop an idea" panel fill in a guess. Guessed chords are marked as estimated until you set
  their symbol. When nothing can be guessed, `import.not_estimated` says why. The guess is a starting point; how often it is right has not been measured.
- **Checks you can see** (MG-4163): `midigenesis validate` prints two import notes as `note [code] message`, because nothing was
  lost: `import.track_split_by_channel` when one track of a format 1 or 2 file plays on more than one channel and became one part per
  channel, and `import.tempo_inside_bar` when a tempo change is not on a bar line (it stays at its tick). Every other line keeps its
  `warning` label, also `import.tracks_left_out`, `import.bytes_left_out` and `import.release_velocity`, which report a loss. Losses come
  first, and several tempo notes are one line with their number and the first place (`40 tempo changes are inside a bar and kept at
  their ticks; the first: ...`); the full list stays in the report. `analyze`, `lanes export` and the other commands that open a MIDI
  file print the same lines on the error output, a loss as `lost: <message>` (before MG-4163 it said `note:`) and another note as
  `note: <message>`. The Studio's import message counts only warnings, names the losses first and the tempo notes in one sentence.
  `validate` also warns `score.overlap_across_tracks` when two tracks on one channel of one port (not channel 10, not muted) hold the
  same key at once: in the file the first note-off ends both. A part is on the port it came from while it keeps its channel; every
  other part is on the first port, and a warning on another port names it (`on channel 1 of port 2`). `midigenesis adherence --findings` reports `form.extra_bars` also for a note that starts in time but rings
  more than one bar past the requested length.

## Adherence

```text
midigenesis adherence FILE.mid|FILE.mgproj (--brief BRIEF.json|BRIEF.mgl | --prompt TEXT) [--findings]
```

Compares the piece with a brief and prints one `midigenesis.adherence/1` JSON document: the prompt items (tempo, key,
meter, duration, genre, instruments) and the structure items (sections by order with their bars, energy, roles, motif
return and key; song roles and excluded pitch classes), each hard or soft, with requested and actual values and, for
structure items, the exact region. The key item compares the requested key with the key estimated from the notes. The
declared key is only shown and decides nothing.

The brief is either a JSON object (`schema` `midigenesis.brief/1`, all fields optional: `prompt`, `tempo`, `key` such
as `"D minor"`, `meter` such as `"3/4"`, `duration_seconds`, `genre`, `instruments`, `plan` (a song plan object),
`sections` (`label`, `bars`, `energy`, `required_roles`, `excluded_roles`, `motif_return`, `theme_return`, `key`), `required_roles`,
`excluded_roles`, `excluded_pitch_classes`, `energy_tolerance`, `role_ranges` (`[{role, low, high}]`), `chromaticism`
(`none`, `passing`, `free`), `silent` in a section, and `asks`: 1 to 64 free-text asks of up to 200 characters, such
as `"warm low strings"`) or an MGL plan file (its KEY, TEMPO, METER, SECTIONs and
track ROLEs). `--prompt TEXT` checks a prompt alone; the prompt is compiled offline and nothing contacts a model.

The prompt is read as a song brief's prompt is (MG-4254). `--prompt TEXT` and the studio's adherence card take a text
typed now and read it with the newest reading, as a new brief is planned: whole words only, so "jazz in C sharp minor"
asks for no arpeggio part. A brief file or MCP brief object is read with its `reading` field, a whole number from 2 to 4
(other values are refused with `adherence.brief.value` on the command line, and by the listed schema with
`mcp.tool.invalid_arguments` over MCP; neither gives a reading); without it the brief is read with reading 1, as when it was
stored, so its recorded result stays. The `prompt` member names the reading (`"reading": 1`, `2`, `3` or `4`), and an
unmarked brief that the newest reading reads differently gets a `reading_note` naming each difference (for example
`"arp" counts inside "sharp"`) and saying to add `"reading": 4`. `studio adherence` names the reading of a prompt brief
as `brief_reading`.

A section's `theme_return` (MG-2376) names the label of an earlier section whose theme should come back here on any
pitched instrument. It adds the soft item `section.theme_return`: the best pair of a track in the earlier section and a
track in this one, compared bar by bar over the bars they share (onset in the bar and pitch above the track's lowest
note, so a transposed theme still counts), drums excluded. The item is met at a similarity of 0.8 or more and its
actual value names the carrier, the source and the similarity (`returns on strings (from piano), similarity 0.9500`,
with `, exact` when the pitches are the same), the best pair when it is not met, or `no pitched notes`. A label that is
unknown, the section itself or a later section is an invalid brief value (exit 5).

The `asks` member (MG-1445) lists every ask of the brief once, with the status `met`, `not_met` or `unmeasured` and
the totals of each. An ask that nothing measures is listed as `unmeasured` with the reason, and never counted as met:
a mood word of the prompt (such as "dreamy"), a plan's mood and themes, each free-text ask, `role_ranges` and
`chromaticism` (checked only by `--findings`), and in an MGL brief its `GENRE`, `SCALE` and every `TEMPO` or `METER`
after the first. A key that cannot be estimated from the notes is also `unmeasured`. The prompt and structure items and
their scores do not change.

Violations are reported in the JSON with exit 0. Exit 2 means usage, 3 an unreadable file, 4 a malformed brief, 5 an
invalid brief value (for example an unknown field, `adherence.brief.field`). Over MCP the same check is
`evaluate.adherence`.

`--findings` adds a `findings` member (`midigenesis.findings/1`): each finding names its code, hard or advisory, status,
requested and actual values and its location (`T<track>:<bar.beat.tick> [<start>,<end>)` or `song:...`). It holds the
brief checks on the actual notes and event maps (key, tempo, metre, register and roles, form, pitch) and the inspector
checks (hanging notes from a MIDI file's import report, advisory register clashes). Without the flag the output is
unchanged.

## Tension rank

```text
midigenesis tension-rank --curve V1,V2,...,Vn FILE.mid|FILE.mgproj [FILE...]
```

MG-1439. Give the tension shape you want as one value from 0 to 1 per bar (bar 1 first, at most 512) and 1 to 32
candidate songs. Each candidate's per-bar tonal tension (the MG-262 measure) is compared with the curve; the candidates
are ranked by the mean absolute difference over the bars where both exist, closest first (equal distances keep the
order given). Bars without pitched notes are left out and counted in `bars_unmeasured`; a candidate with none is listed
unranked (`"rank": null`) with the reason. Each candidate, and all ranked candidates pooled, also carries the per-bar
correlation between tension and note onsets, labelled `not a quality measure` (`null` with a reason below 3 bars or
without variation). The ranking is a distance to your curve and claims no musical improvement. Output:
`midigenesis.tension_rank/1` JSON, numbers rounded to 4 decimals. Offline and read-only. Exit 2 usage (bad curve value,
no or more than 32 candidates), 3 unreadable file, 4 invalid file.

## `midigenesis_ws` commands

| Command | What it does | Changes the workspace? |
|---|---|---|
| `create DIR --title TEXT` | New workspace in a missing or empty directory | creates it |
| `info DIR [--trace]` | Identity, title, schema, branches and heads, newest version, whether another session is editing; `interrupted` with the drafts of a session that ended early; `--trace`: one step per request with role, answer, candidate and applied version, and where to go on; `provider`: the provider the song was made with, when one was recorded (JSON `recorded_provider`; the studio's provider settings are not read; a damaged choice is named by its code, never its text; MG-4128) | no |
| `history DIR [--branch B] [--limit N]` | Versions of a branch, newest first | no |
| `candidates DIR [--branch B]` | Kept candidates of a branch, then each kept record that cannot be read | no |
| `candidate export DIR --id ID --out SCORE.json` | A kept candidate's notes as a score file, to edit | no |
| `candidate edit DIR --id ID --from SCORE.json [--note TEXT]` | Keeps the edited file as a child of the kept candidate; the song is not changed | yes (the candidate record) |
| `validate DIR` | Integrity, stored-object hashes, every version decodes, and the history graph with each version's commit record (`history:` problems) | no |
| `export DIR --out FILE [--branch B \| --revision R] [--format mid\|mgproj\|json] [--ports N] [--overwrite]` | Writes a copy of one version; `--ports` for a song that came from several MIDI ports | no |
| `export DIR --out FILE.mgarchive [--format archive] [--compact] [--overwrite]` | Writes the whole song, every version, into one checked archive file (`--compact`: a smaller one, which a MidiGenesis version from before 21 December 2026 cannot import) and prints what it leaves out (stored AI transcripts; the records of AI exchanges; AI drafts that were refused or not accepted; with more than 64 branches, or for a version whose MIDI file or list of notes is above 16 MiB, these two files of the branches it names; `main` gets them first) | no |
| `check-archive FILE.mgarchive` | Says whether an archive is the whole song: it checks every file and restores a temporary copy | no |
| `backup DIR [--label TEXT] [--into FOLDER]` | Makes a checked copy of the whole song in `DIR/backups` (or in FOLDER) and prints its name and what it leaves out (stored AI transcripts) | no |
| `restore BACKUP_FOLDER\|FILE.mgarchive --into NEWDIR` | Makes a new song folder from a backup or an archive after checking it completely; a NEWDIR that exists or lies inside the folder of a song is refused (exit 7), a damaged source too (exit 5); names the provider the song was made with (`provider` line, JSON `recorded_provider`, MG-4128) | creates a new one |
| `command DIR --request FILE\|-` | Runs one `mg.workspace.command/1` request as you | only for write commands |
| `compose DIR [--brief TEXT\|BRIEF.json] [--preset ID] [--seed N] [--tempo BPM] [--key NOTE:scale] [--form F] [--title TEXT] [--rounds 0..3] [--time-limit SECONDS] [--progress]` | Composes a full song offline with critique and revision rounds as draft proposals; `--progress` writes a line to the error stream when a stage starts, after each group of parts and when it ends (parts written of parts planned, parts deferred by the time limit, time in the stage) and adds `progress` to the `--json` report; `--time-limit` stops before the next part once the seconds are used up, keeps every written part on the draft, lists the remaining parts apart from the limit message, skips the review rounds and exits 9; `--brief` takes a description (or an `mg.composer.brief/1` file), reads genre, tempo, key, metre, length and instruments from it and names the song after it. A jig runs in 6/8, the metre of its genre; with `--preset` only the genre of the brief is replaced; `--tempo` with a stated length changes the number of bars; a brief outside 40 to 200 BPM gives a song at the limit and a line that says so | draft branches only |
| `merge DIR --from SOURCE --into BRANCH [--base TOKEN --apply]` | Merges a branch, revision or named version into the branch you name | only with `--apply` |
| `promote DIR --candidate REV --hash HASH --into BRANCH [--base TOKEN --apply]` | Promotes an assistant's candidate into the branch you name | only with `--apply` |
| `import [SOURCE] --into DIR ...` | Imports a `.mgproj`, MIDI file or MGL plan into a new workspace. A plan is a new song: it has the pad and bass guard unless `--no-guard-pad-bass` is given | creates it |
| `reimport DIR FILE.mid [--branch B] [--mark-private]` | Brings a MIDI file you changed in a DAW back as a new version of this song | yes, one new version |
| `reference DIR [--add ...]` | Lists the song's reference licence declarations, or records one ([all options](#reference-song-workspace-command-line)) | one version with `--add` |
| `library rebuild\|list\|resolve\|opened\|forget ...` | Maintains the song library index. `rebuild` first keeps a damaged library file as `FILE.damaged-DATE-TIME` (UTC) and prints that name | no (index only) |
| `health DIR [--min-free-mb N]` | Whether the data is intact, the history included, and new changes can be saved | no |
| `album show\|set\|add-track\|sequence\|check\|metrics\|history\|export ...` | One album per workspace | some subcommands |

Add `--json` for one machine-readable document. `merge` and `promote` without `--apply` only preview and write nothing.

```text
midigenesis_ws create out/song1 --title "Song 1"
midigenesis_ws compose out/song1 --preset pop --form intro:4,verse:8,chorus:8,outro:4 --seed 7 --rounds 2
midigenesis_ws export out/song1 --branch BRANCH --out song.mid
```

### From the DAW back into the song

```text
midigenesis_ws export out/song1 --out song.mid
(change song.mid in your DAW and save it outside the song's folder)
midigenesis_ws reimport out/song1 song.mid
```

The new version's author is `import`; its record holds the file's name and SHA-256, never a folder. The version before it stays in
the history: `history` lists it, `export --revision ID` writes it out, and Undo in the studio goes back to it. Title and
constraints stay. Markers come back as sections, with their label and place only. A MIDI file cannot hold track roles,
articulations, chord names, or which tracks are muted or solo, so the new version does not have them. A file made with
`midi-export --exclude-muted` gives a version without the muted tracks; the command names them, and the version before keeps
them. Refused with exit 7 and nothing stored: a song with locked material (`ws.reimport.locked`) and a file with the
same music as the current version (`ws.reimport.unchanged`). A song with [private parts](#private-parts) is refused as well
(`private.import`), because a MIDI file cannot say which notes they are; add `--mark-private` to store the file and mark the whole
song private.

### Private parts

A mark on a track, a section, a range of bars or the whole song keeps the song away from every AI feature
([what a mark does and does not do](../guides/privacy-security.md#private-parts)).

```text
midigenesis_ws studio private list --project out/song1
midigenesis_ws studio private add --project out/song1 --kind track --tracks 3
midigenesis_ws studio private add --project out/song1 --kind section --section chorus
midigenesis_ws studio private add --project out/song1 --kind bars --start-bar 0 --end-bar 8 --tracks 1,2
midigenesis_ws studio private add --project out/song1 --kind song
midigenesis_ws studio private remove --project out/song1 --mark pm1 --confirm-visible-to-ai
midigenesis_ws studio private settle --project out/song1
midigenesis_ws studio private settle --open-to-ai --project out/song1-restored
```

- Bars count from 0 and the end bar is not included. Without `--tracks`, `--kind bars` marks these bars on all tracks.
- A mark holds at once for every version and branch of the song; no `--base-revision` is needed.
- `add` names earlier requests about this song. It reads the song's own record and the studio's usual data folder. A studio that was
  started with `--profile` keeps its records elsewhere, and the notice says that they weren't read; for such a song use *Edit > Private
  parts...* in that studio.
- `remove` without `--confirm-visible-to-ai` changes nothing. It says what AI features could see afterwards and ends with exit 7
  (`private.confirm_required`).
- `settle` is for marks that cannot be read or that lost their place. They become one mark on the whole song.
- A song that `restore` made from a backup or an archive is closed to AI until it was compared with its original. When the original
  isn't found or can't be read, it stays closed and `restore` says so. `settle --open-to-ai` opens it in one step; private marks
  that the copy has itself stay.
- `remove` and `settle` ask you to type `yes` at a terminal. A script or an assistant has no terminal, so it is refused
  (`private.not_a_person`, exit 7); use *Edit > Private parts...* in the studio's window instead. An assistant may set a mark.
- A command that asks an AI about a marked song ends with exit 7 and one of `private.part`, `private.whole_song`,
  `private.unsettled` and `private.unreadable`. Nothing is sent.
- Before a `studio` command sends anything of a song without marks to an AI, it says so once on standard error:
  `private_parts: No part of this song is marked private.` With `--events` this is a JSON line. The line is not sent.
- A command that writes a file from such a song says that the file holds private parts. The JSON form of a plan has no place for
  this, so it is refused (`private.no_json`); write `.mgl` text instead.

### Safety rules

- Reading never takes the project lock: `info`, `history`, `validate`, `export` and read requests open the database
  read-only, so they work while the studio has the song open.
- Write commands never start a workspace: run `create` (or `import`) first. `compose`, `album set` and the other write
  commands on a missing folder (`ws.cli.not_found`) or a folder without a workspace (`ws.cli.not_workspace`) stop with
  exit 3 and leave the folder exactly as it was (change note MG-878, 2026-12-06: they used to leave `workspace.lock`
  and `workspace.sqlite` behind, and a following `create` then failed).
- Every `import` prints a migration note, for example `migration: mgproj formatVersion 1 -> workspace schema 12;
  nothing dropped` (`--json`: `migration` with `from_format`, `from_version` or null, `to_schema`, `dropped`); items
  that were not imported are listed after the summary as before.
- Writing needs the project lock. When the studio or another session holds it, write commands stop with exit code 7,
  name the holder and write nothing. Close the song there and run again.
- Requests act as you whatever fields they contain. A request prepared against an older version is refused as stale;
  locked notes and tracks stay protected.
- Exports are copies: written to a temporary file and renamed into place, never inside the workspace directory (also not by a network path or a linked folder) and
  never over an existing file unless you pass `--overwrite`.
- `validate` never repairs. When it finds problems, keep the workspace as it is and export an intact version, or
  recover in the studio with File > Restore Backup as New Workspace or File > Import Portable Archive as New Workspace.

All options, imports, the library, health checks and albums:
[workspace command line](#reference-song-workspace-command-line).

## Studio command family

```text
midigenesis_ws studio <command> (--project DIR | --input FILE) [options]
midigenesis_studio_core studio <command> --input FILE [options]
```

### Start here

This section is the guide for people and agents (for example a Claude Code session) who run the studio from a command
line. Every recipe in the [experiment cookbook](#reference-studio-cli-experiment-cookbook) uses only what is
described here and in the [command catalog](../../tests/resources/generated/reference/cli/command-catalog.md).

- **One call, one song.** Each call opens one song: `--project DIR` (a song workspace folder; writes are saved) or
  `--input FILE` (a song file held in memory; nothing is saved). Commands marked "persistent project only" need
  `--project`. Make a song folder from a file with `midigenesis_ws import FILE --into DIR`.
- **One answer.** With `--json` the call prints exactly one JSON envelope on standard output. Read `ok`, then `result`
  or `error.code`. Messages for people go to standard error.
- **Exit codes.** 0 means the command ran. A check that ran gives 0 and puts its verdict in `result.outcome`, so read
  that field. Other codes are in the [exit-code table](#exit-codes) and the [error-code table](#error-codes).
- **Requests on standard input.** `--request -` reads at most 1 MiB (1,048,576 bytes) and waits at most 30 seconds
  for the end of input. More than 1 MiB is refused with `ws.command.size`; a request that has not ended after 30
  seconds is refused with `ws.command.timeout`. Both give exit 4 and run nothing. The same limits hold for
  `midigenesis_ws command DIR --request -` (MG-2215). A request file (`--request FILE`) has the 1 MiB limit only.
- **Repeatable runs.** `--seed N` fixes every random choice and every new id; `--clock 2026-01-01T00:00:00Z` fixes
  every time stamp. Two runs with the same song, seed and clock print the same bytes.
- **Look before you write.** `--dry-run` runs on a copy and saves nothing. A command that writes needs
  `--base-revision ID`, the head you read (from `studio snapshot`); a stale id is refused with exit 7 and nothing is
  written. Locks are kept unless you add `--allow-lock-override`.
- **Providers.** Offline is the default. Nothing is contacted unless a command names `--provider`. On the command line
  only the in-process mock (`--provider mock:FILE`, labelled mock, 0 USD) and replay (`replay:FILE`) run; a local or
  cloud provider is refused (`studio.provider.unavailable_in_cli`, 7). The one exception is the critic: `critique s5a`
  and `critique run --provider local:qwen` use a model server on this computer. Consent (8) and budget (9) are checked before any
  send. A failed provider call exits 10; nothing switches to another provider and nothing is resent by itself.
- **Scripts.** `studio run --script FILE.jsonl --transcript OUT.jsonl` runs many requests in one call; a line takes a
  value from an earlier line with `{"$ref": "N.revision"}`, which is how a step uses a revision id that is not known
  in advance. `--atomic` saves one version only when every line passed. `studio replay --transcript OUT.jsonl` with the
  same `--seed` and `--clock` checks that a run repeats (`result.outcome` identical).
- **Same code as the window.** The [parity report](../../tests/resources/generated/reference/cli/parity-report.md) lists which commands reach
  the same service code as the studio window and which differ.

### Details

`midigenesis_studio_core` reads an input file only (`.mgl`, `.json`, `.mid`, `.midi` or `.mgproj`) and holds the song
in memory. Request: `{"command": "<words>", "params": {...}, "base_revision": "<id>"}`; with `--json` the response is
exactly one envelope (`schema` `mg.studio.cli/1`, `ok`, `result` or `error`, `revision`, `content_hash`, `dry_run`,
`warnings`), described by [studio-envelope.schema.json](schema/studio-envelope.schema.json).

Every parameter in a command's `--help --json` is an option: `_` becomes `-`, a list is given by repeating the option or as one
JSON list, and a yes/no parameter needs no value. An option that the command does not know is refused with exit 2, and the
message names the nearest one. Beside `--request FILE` only the program's own options are accepted.

The command groups are `info`, `snapshot`, `do` (one workspace command), `analyze seeds`, `audit export`, `adherence`,
`branch list|create|switch|diff|merge|promote`, `revision restore|show`, `history list|search`, `storage cleanup`,
`plan show|lint|diff|apply`, `edit apply`, `lock add|remove|list`, `reproduce`, `run`, `replay`, `song create|status` and
`bench run` (headless timings of engines, analysis, exports and the song pipeline; report format in
[Benchmark reports](#benchmark-reports)), plus `export`
(the studio's export of one revision with a manifest), `analyze [--all]` and `metrics` (every registered metric,
unknown values null, `diagnostic, not quality`) and `album create|add-track|order|check|export` (persistent project
only). Promotion is the
person's explicit action (`branch promote --branch NAME --promote ...`); `branch merge` and `branch promote` need
`--base-revision` (the target head you read) unless `--dry-run`, and a merge with conflicts commits nothing and prints
the conflict report as `result` beside the error (`ws.merge.conflicts`, exit 7). `plan apply --mgl FILE [--seed N]` checks the
plan (parse 4, validation or lint error 5, located diagnostics in `result`), compiles it through the studio compile
path and commits it against `--base-revision`; music that did not come from the current plan is replaced, and words
fitted to the melody are dropped, only with `--replace` (`ws.plan.replace`, exit 7). Locking bars is no edit: a plan that
leaves the locked bars as they are needs no `--replace`, one that would change them is refused (`ws.service.locked`, exit 7);
the pad and bass guard repairs a stuck pad or bass line, lists each repair
in `pad_bass_repairs` and is stored with the song. It is on for a plan in an empty song and for the other commands that make a new
song (`auto run`, `auto album`, `song create`); a song that has notes keeps its own setting, and `--guard-pad-bass true` or `false`
decides otherwise; `--plan-audit-id N` names the provider audit row of the exchange that wrote
the plan, and the version then records its model label and id (`plan_model`, `plan_audit_id` in `revision show` and
`history search`; an unknown, failed or model-less row is refused with `ws.plan.audit`). `--made-from VERSION` (a revision id or token) says which version the plan was made from: when the song has changed since, nothing is written and the refusal names the changes (`ws.service.stale`, exit 7; MG-4772). An approval of a stored draft, in full or in part, names that draft: `revision show` and `history list` print `draft` (its version and hash), `draft_role`, `draft_model` and `edited` (true when the approved music differs from the draft; a lock alone is no edit; left out when one of the two can't be read); other versions print none of them. For a version that undo or redo made, `revision show` also prints `note_difference` (MG-5376): the ids of the notes that were added, removed and changed since the version just before; `proposals reject` prints the same for the proposal, with `applied` false because none of it was done. When one of the two versions can't be read, the field says why. `plan lint` needs no song; `plan diff` prints the change by track and section
without writing; with `--melody-metrics` (MG-2304) it adds `melody_metrics`: the seed and one row per melody-category
registry metric, in registry order, with the normalized value before and after, `delta` (after minus before, null when
either side is unknown) and `unknown_before`/`unknown_after`. `edit apply --ops FILE` applies up to 512 note operations (add, remove, modify, move, quantize,
transpose by note id; [edit-ops.schema.json](schema/edit-ops.schema.json)) with the piano roll's rules as one version and
lists the changed note ids; `lock add|remove --kind track|section|region|note|chord` locks or unlocks one unit as a
`lock_change` version, and a command line clears a lock only with `--allow-lock-override`; when two sections share a name, `--section "Chorus, bar 13"` names one of them (bars from 1) and the bare name is refused with a list of both. A change that would let locked bars be heard with another tempo, metre, key or controller value is refused in every workspace command; undo, redo and restore never are. `reproduce --mgl FILE --seed N`
re-realises a recorded plan as `midigenesis mgl compile --out` does and compares the SMF with `--recorded FILE.mid` (per
track) and/or `--expect-sha256 H` (`result.outcome` reproduced, not_reproduced or not_compared); without `--mgl` it
replays the song's attached plan with its stored seed against the stored music and labels the recording build. Its report gives
three separate answers under `identities`: `output` (are the notes the same), `replay` (was it a fair replay: plan, seed,
settings, build and lineage, each met, failed or unknown) and `invocation` (does this program give the same bytes twice).
The build is called the same only when the source commit of both is known and equal too: `source_commit` says same, different or
unknown and names both commits; two equal commits of which one has changes that are not committed are unknown. When notes differ,
`first_difference` names the part, bar and beat where the replay first parts from the recording, and the note on each side. A song
in an older format is not upgraded by a reading command: copy its folder, run `midigenesis_ws backup` on the copy, and use the copy.
`build_differences` names every value in which another build differs; `transform_trace` lists for each part and section where
the notes come from and what was done to them; `seed_scope` says what the seed covers and what it does not. `model_request` (the request to the
model that wrote the plan, or not recorded) and `plan_record` are two records. `--other-plan FILE` (up to 16 times) compares other recorded
plans under the same seed, settings and build as `hosted_variability`, apart from `recorded_plan_reproduction`; the files are taken as
given and nothing is sent. `--seeds N` (1 to 64, default 8) gives `seed_distribution`: how far this one plan varies with the seed, which
does not estimate how far a model varies. `--archive FILE.mgarchive` checks every archived version against the song and names each
difference under `lineage`; without it only the song's own chain is checked. For provider state the groups are `provider list|show|select|send`, `consent show|record|withdraw` and `budget show|check|set` (offline by default;
only the in-process mock and replay providers; see [provider state](#reference-provider-state-from-the-command-line)); for tool safety they are
`toolsafety audit` (census of every tool an agent can reach and of the role subsets), `toolsafety limits`
(loop, per-turn, invalid-input, quota and budget limit probes over scripted mock models) and `toolsafety inject --arm
compliant|ignorant [--ablation marker-screen-off]` (planted prompt-injection corpus against a probe session). Useful
options: `--dry-run` (runs on a copy, persists nothing), `--clock` and `--seed` (byte-identical repeat runs),
`--request FILE|-`. A check that ran reports its verdict in `result.outcome` with exit 0, so test the JSON field, not
the exit code.

Repeated pinned runs on a project (MG-883, change note 2026-12-06): with both `--seed` and `--clock` on `--project
DIR`, the minted workspace identifiers (events, revisions, branches and the rest) also depend on how many of the
project's stored events were created at that clock. A first pinned run at a clock mints exactly what it minted before;
a later pinned run at the same clock (the same command again, or `song create --resume`) mints new identifiers instead
of failing with `ws.store.constraint` (exit 3), and its content hashes are unchanged. Two byte-identical projects given
the same pinned command print byte-identical output, identifiers included.

`run --script FILE.jsonl --transcript OUT.jsonl [--atomic] [--continue-on-error]` runs one studio request per line in
order (at most 10000 lines and 4 MiB). A parameter value `{"$ref": "N.path"}` takes a value from the result of an
earlier, successful line (for example `{"$ref": "2.revision"}`). With `--atomic` every line runs on a draft branch
`script-<sha12>` and the target branch gets exactly one version (a restore of the draft head) only when every line
passed; a failing line leaves the target unchanged and keeps the draft. The transcript records the header (build,
script hash, start revision and content hash, seed, clock), one record per line (request and result sha256, exit,
error code, revision, content hash) and a summary
([studio-script.schema.json](schema/studio-script.schema.json)). `replay --transcript FILE` re-runs a transcript with the
same `--seed` and `--clock` from the same start (on a project only with `--dry-run`) and reports `result.outcome`
identical or differs with the differing lines and fields. Provider-backed lines need a mock or replay provider. With
`--require-build` (MG-2669) a transcript recorded by another build is refused with `studio.replay.build` (exit 7)
before any line runs; without it another build only gives a warning and `build_match: false`.

`song create --brief FILE [--until brief|plan|review|generate|approve] [--approve] [--provider mock:FILE|replay:FILE]
[--fallback offline] [--resume] [--abandon-uncertain] [--abandon-stored-plan ID] [--seed N] [--out FILE.mid] [--plan-out FILE.mgl] [--lane offline]
[--out-dir DIR] [--attempts N] [--plan-prompt N]` runs the
studio's AI song flow without the window: it saves the brief (an `mg.composer.brief/1` object or an R6-004
`midigenesis.r6.brief_targets.v1` sidecar; its `key.value` can be `F#m`, `F# minor`, `B-flat` or `E`, which is E major, and a
text that isn't one key is refused with `studio.validation.brief`) before anything is asked, plans it, reviews the plan with the brief's tempo,
metre, key and sections, generates (adopts the plan as a guided session and compiles it with `--seed`) and stops at
approve. Every write goes to the draft branch `song-<brief sha12>`; main never changes (promote the draft with
`branch promote`). Step 5 needs the person's `--approve`; without it the outcome is `awaiting_approval`. Offline is
the default (the built-in planner, `fallback.used` false, no provider call). `--lane offline` (MG-1715) makes that explicit: a
`--provider` other than `offline` exits 2 (`studio.usage.lane`) before anything is saved, and the result's `lane` block
lists `stages_run`, the skipped provider stages (`stages_skipped`: plan request, plan repair, role proposals, each with
a reason) and `outbound_connections` 0. `--out-dir DIR` writes `DIR/song.mid` and `DIR/song.mgl` (the generation plan)
at generate, under the usual output rules (existing folder outside the project, `--overwrite`); it is refused with
`--out`, `--plan-out` or `--until` before generate (`studio.usage.out_dir`). `--attempts N` (MG-1406, 1 to 8) makes the
reviewed plan at the seeds seed..seed+N-1 at generate, scores each with the composite `studio analyze --composite`
reports, keeps the highest score (an exact tie goes to the lowest seed) and saves only that one; `attempts` lists every
attempt (`kept`, `scored`, or `failed` with its reason), is stored with the flow and is reported again by `song status`
and `--resume`. Every attempt failing exits with `studio.song.attempts_failed` (5) and saves nothing; N above 1 before
generate, or outside 1 to 8, exits 2 (`studio.usage.attempts`). `--plan-prompt N` (MG-3793, 1 to 10, default 2) picks the
prompt version of the plan request: 1 the first plan prompt, 2 the kit rules, 3 the kit rules with the songwriter guide, 4
the kit rules with every role's range, the engines' minimum lengths and registers and examples that pass the lint,
5, 6 and 7 the texts of 2, 3 and 4 that say `VOICING` shapes the chords (MG-3829), and 8, 9 and 10 the texts of 5, 6 and 7
that say `FOLLOW HARMONY` on a theme track, `VARIATION`, `DEVELOPMENT` and `ENERGY a TO b` change the notes or the loudness
(MG-3950). No version is shown to make better songs. Without `--provider`, outside 1 to 10, or when the flow already has a plan it exits 2
(`studio.usage.plan_prompt`). With `--provider` the plan request goes
through consent (8) and budget (9) and is sent once; a mock or replay reply is the JSON object `{"mgl": "<MGL plan>"}`.
With `--provider` the plan is also checked for the names of your private name list (MG-4149, see
[Name list](#name-list)): a listed name refuses it with `plan.artist_reference` and its line, and
`result.names_checked` says how many names were checked (absent without a list). A list that cannot be read exits 5
(`studio.validation.name_list`) before the request is recorded, also with `--dry-run` and `--fallback offline`.
A provider failure exits 10 with `result.fallback {used: false, reason}`; only `--fallback offline` continues with the
built-in planner, and the result, a warning and the plan's provenance say so. `plan.replies` names each reply of the
plan request: `turn` (0 the first reply, 1 the repair reply), `stop_reason` and `fence_removed` (one code fence was
taken off). A plan reply cut at the output limit (stop reason `max_tokens`) is never taken as a finished plan: the
command exits 10 with `studio.provider.reply_cut`. The result returns the received text once as `received` (`text`,
`bytes`, `sha256`, `stop_reason`, `turn`); without `--json` the text is printed on standard output between two lines
that say it is cut off and not used, also when a later step of the command fails with an error of its own. Save
that output to keep it. The song keeps only the facts as `cut_reply`
(`cut`, `stop_reason`, `bytes`, `sha256`, `turn`), which `song status` shows; the raw reply is never stored in the song
(MG-4131 FR-014; the studio command line has no transcript store). With
`--fallback offline` the built-in plan follows, announced with the reason `the plan request failed
(studio.provider.reply_cut)` (MG-4205). A second `song create` of the same brief
needs `--resume` (`studio.song.exists`, 7); a plan request whose delivery is uncertain is never resent: `--resume`
refuses it (`studio.song.uncertain`, 7) until `--abandon-uncertain` records it as abandoned and asks again.
From the moment a plan reply has arrived, no way the command ends loses it (MG-4363). Every error after it (an
unexpected failure, a full disk, a later step) shows each reply that the song did not take up: with `--json` as
`received` (`text`, `bytes`, `sha256`, `stop_reason`, `turn` and `usable`) and, when there were two (the repair turn),
the earlier one in `received_earlier`; without `--json` between two marker lines on standard output. `usable` is true
only for a whole JSON object that could have served as the plan; it is false for a cut reply, for a reply that is not a
JSON object (prose, shown as it came between lines that say "not a JSON object, not usable", exit 10
`studio.provider.malformed_reply`, no repair turn) and for a plan the planner refused, with or without a repair turn
after it (lines that say "refused, not usable"). A refused first reply that the repair reply replaced is not shown once
the flow has reached the plan step. When the flow has already reached the plan step with the model's plan, the error names the
draft branch instead (`draft`, or one sentence on standard error), and `studio song status` shows it. A reply is
booked once and never resent by itself. When the refusal of a plan was stored but the flow record was not, a
rerun is refused as uncertain (`studio.song.uncertain`, 7) and names `--abandon-uncertain`, which asks again and is paid again.
When the plan itself was stored but the flow record was not, the plan waits in the song (MG-4416). The error says so, and
`song status` shows it as `waiting_plan` (`attempt`, the ID of its request, and `readable`). The same command with `--resume`
takes it up: it sends and books nothing, needs no `--provider`, and names the plan as made by the model (`plan.taken_up`, with a
warning line that nothing was sent; `plan.reply_count` is `unknown` when the number of replies was not stored). With `--dry-run` it
says that the plan would be taken up and changes nothing. `--until review --plan-out FILE` writes it to a file.
While a plan waits, `--abandon-uncertain` is refused before anything is sent (`studio.song.plan_stored`, 7), because a new
request costs again. To ask for another plan all the same, add `--abandon-stored-plan ID` with the ID of the waiting plan; any
other ID is refused, too. The first plan stays in the song and goes on waiting until a newer plan is there. A stored plan whose
text or parts are missing or changed, or that was made for another brief, is never used: `--resume` refuses it
(`studio.song.uncertain`, 7), says what is wrong and names the ways on. Before a second payment one line on standard error says that a
stored paid plan is passed by, also with `--json`. An exception after a send ends with exit 1 (`studio.internal`), and its
message says that the reply is returned (or kept on the named draft) and was not resent.
In a song whose notes an AI wrote (an MG Chart with a named writer), the command refuses before it asks, books or saves
anything (`ws.service.ai_notes_protected`, 7; `result.calls` is 0) when it would ask a provider for a plan or generate the
song, also with `--dry-run` (MG-4378). Use a new song folder, name a line without AI notes with `--branch`, or use **Compose
with AI** in the studio, where each change waits for your approval. Without a provider, `--until plan` and `--until review`
work there as in any song. A plan that you already have can be used elsewhere: `--until review --plan-out FILE --resume`
writes it to a file and sends nothing.
`result.genre {requested, used, fallback_announced, default, available}` names the genre profile the plan used.
When the built-in planner made the plan, `result.unused_words` and a warning ("no effect on this song: tuba, violin") name
the words of the brief that had no effect.
When the brief has no structured tempo the plan reads one from the prose: `N bpm` (also `NBPM`, `N-bpm`, `bpm N`,
`BPM: N`), `N beats per minute`, `N beats a minute` and `tempo N` (`tempo: N`, `tempo of N`), N from 20 to 300. A
tempo phrase outside that range is announced, never dropped silently: `tempo phrase 'tempo 2' not used (outside
20..300 BPM); the plan uses 120 BPM` (MG-886 change: before it, `beats per minute` and `tempo N` were not read and
the plan used its default without a word). A tempo may also name its beat: `dotted quarter = 60` is 90 quarter notes a
minute (whole, half, quarter, eighth and sixteenth, the British names and the signs ♩ and ♪; `half note at 70 bpm` works
too). Before this was read, `dotted quarter = 60` gave 60 quarter notes a minute, so the same prompt now makes a faster
song. The stored tempo counts quarter notes, and the tempo line of `generate --prompt` shows both.
`song status [--brief FILE | --branch song-...]` shows the step a flow reached, its plan and draft head (read-only).

`studio --help --json` lists every command and its contract in machine form; `studio <group> --help --json` lists one
group. The full generated list is the [command catalog](../../tests/resources/generated/reference/cli/command-catalog.md).

```text
midigenesis_studio_core studio info --input song.mgl --json --clock 2026-01-01T00:00:00Z --seed 7
midigenesis_studio_core studio snapshot --input song.mgl --out song.mid --json
```

### Name list

A private list of artist, band and song names that no plan of an AI may hold (MG-4149). It is a plain UTF-8 text file with
one name per line; blank lines, lines that start with `#` and names of one character are skipped. `song create` reads it just
before it asks a provider for a plan; offline it is not read. The place:

1. the file that `MIDIGENESIS_NAME_LIST` names (`none`: no list);
2. else `%APPDATA%\MidiGenesis\name-list.txt`, or `~/MidiGenesis/name-list.txt` on Linux and macOS.

The studio window uses the same places, or `name-list.txt` beside its settings file when it was started with one. Without a
file at the usual place nothing changes. A file that is there but cannot be read (not a file, larger than 256 KiB, no
permission, not UTF-8), and a file that the setting names but that is missing, is an error, never an empty list. The names
are written to no song, export, log or result and are not sent; a refusal quotes only the plan's own words. Songs that an AI
writes as a whole (the Create sentence of the studio, the song factory) are not plans and are not checked.

### Benchmark reports

`midigenesis_ws studio bench run` needs no project. Its
[`mg.bench.v1` schema](../../resources/bench/bench-report.schema.json) describes the report.
Each combination of bars and tracks measures MGL compilation, analysis, critique, MIDI and MusicXML export,
and the complete offline pipeline. The engines table measures each engine separately on its catalogue input.

Compare Release builds on similar machines. Warmup runs are excluded. Each successful timing covers at least
two measured iterations. To check run-to-run variation, pass earlier reports in `merge`. The summary gives
the median of the run medians, their range and the number of runs. The report includes build and hardware
details and omits local paths and account names. It does not measure competing system load.

The large project's `edit_latency` block also holds `active_track_edit` (MG-2500) unless the params set
`"active_track_edit": false`: on the 1,000,000-note `notes1m` song, 3 untimed and 20 timed one-note edits of the lead
track, each rebuilt into the piano-roll scene, which takes over every untouched track (`reused` min and max, 6 of 7
`tracks`), against 2 untimed and 5 timed full rebuilds; median, p95 and max in milliseconds, and `comparable` (a Release
build). When the song or the scene fails, `error` names the code, the timings are left out and the run lists
`edit_latency/active_track_edit` among its failed stages.

### S5a critic on a local model

`studio critique facts --song PLAN.mgl` prints the measured fact lines that the full-song runner gives its first-pass
(S5a) critic, one per line: the id (`F1`, `F2`, ...), ` ! ` when the fact is outside its band or three spaces, then the
fact. The plan is compiled with seed 1 (or `--seed N`) and measured against a 200 second target (or `--target-seconds`).
A plan that does not compile has no facts: nothing is printed and the exit code is 0. It never contacts anything.

`studio critique s5a --song PLAN.mgl --out DIR` sends the S5a system text, the plan and those facts to `local:qwen` on a
loopback server (default `http://127.0.0.1:1234`, `--endpoint` to change it; only 127.0.0.1, ::1 or localhost), once.
It needs the network consent the studio window records for that server and model (the command line never asks;
otherwise `studio.consent.required`, exit 8). That consent text names what this command sends; a consent recorded before
the text did so does not count, and the window asks again. Choose "Always allow" there: "Allow for this session
only" counts only inside the window. The window's own limits do not apply to this command. The command then checks the host
(`studio.provider.not_loopback`, exit 7), writes `prompt.json`, sends one request (4096 output tokens and 300 seconds by default, 0 USD) and then writes `reply.txt` and
`hashes.json` (the sha256 of both files, `truncated`, `parsed` and the build version and commit). It never resends,
never switches to another provider and never falls back to a remote one; any provider other than `local:qwen` is refused
with `studio.provider.unavailable_in_cli`. A reply that is not one JSON object is still written and exits 10
(`studio.critique.reply_not_json`). The request is made by the host program: `midigenesis_ws` sends it through the
studio's guarded local-model client, local only: it checks every address the host name resolves to before connecting
and refuses a redirect (`studio.provider.not_loopback`, exit 7; the request had gone out by then, so `sent` is true).
Nothing goes through a proxy.

Both local-model commands follow the studio's Offline choice: when Offline is stored in the studio's Models panel, or the
studio's settings or the mode stored in them cannot be read, nothing is sent and the command is refused with `studio.provider.offline` (exit 7). When
Offline is chosen while the request runs, the request is stopped. With "Local only", "Approved remote" or no stored choice
the commands work as before, on a loopback server only. `MIDIGENESIS_STUDIO_SETTINGS` names a studio settings file to read
instead of the default one.

What is sent is the whole plan as written, with its title, comments and track names (up to 48000 characters), and up to
12 facts. The limit counts bytes; a letter such as é takes two or more. A longer plan is refused with
`studio.critique.plan_too_long` (exit 7): it is not cut, and nothing is sent or written. If the text contains this computer's user or host name, a file path, an e-mail address or a key-like secret,
that part is replaced before sending. `prompt.json` keeps the plan's own text, so the result and `hashes.json` also say
`sent` (whether the request left the program), `redacted` (true: the text sent differs from `prompt.json`) and the sha256
of the request body that was sent (`request_sha256`; in `hashes.json` it is `request_body`).

A plan made from an imported file with `mgl decompile` no longer carries the note that
it was imported, so this command cannot ask you to confirm that you may send it, and no window shows this gap yet: send such
a plan only when you have the right to. The same holds for a song made from such a plan, or from a chart that
`midigenesis chart-import` made: MidiGenesis takes it as your own.

`midigenesis_studio_core` has no network code and refuses with `studio.host.no_local_model` (exit 7) after the consent and loopback checks, before anything is written.

`studio critique run --provider local:qwen` (MG-1459) is the role critic on the same local model: the findings are the
offline measured ones and the model adds its short commentary in one request (the summary and up to 24 located
findings, never the plan). `--endpoint`, `--model` and `--timeout-s` work as above and belong to `local:qwen` only
(`studio.usage.local_option`, exit 2, otherwise). The order is the same: the recorded consent for that server and model
(`studio.consent.required`, exit 8, no connection), the loopback host (`studio.provider.not_loopback`, exit 7) and the
host's network code (`studio.host.no_local_model`, exit 7). When no local model is reachable, so nothing was sent, the
run is refused with `studio.provider.unavailable` (exit 7); an error after sending exits 10. Neither is retried, resent
or sent to another provider, and nothing is recorded. A successful run records one staged critique whose provenance names
provider class `local`, `remote` false, 0 USD, the endpoint, the model and `sent`.
A song imported from a file (MIDI, MusicXML or a song text) may hold material someone else made: for it the run needs
`--send-rights-confirmed`, your confirmation that you may send it to the local model, given for that one command
(MG-4036). Without it the run is refused with `studio.consent.send_rights_unconfirmed` (exit 8) before any
connection; with it the confirmation line goes to standard error and into the critique's provenance (`send_rights`).

**New segment.** Any run on a build containing MG-1196 is a new segment. It is never pooled with runs of record made on
the frozen binaries; `hashes.json` names the build so the two can always be told apart.

### Evidence behind a critique

`studio critique check --sources` adds to each statement where its facts come from: the measured value with its bars, or a note that no value was
recorded. A statement about sound production (reverb, mix, loudness) is marked as outside the score, because a score holds no sound. With
`--tool-results FILE` the ids a critique cites are looked up in the recorded tool results, and an id that is not there is listed. The labels and
every other field stay as without the options.

A sentence with a place is compared with the critic's findings at that place. Its bars must be the bars of the finding: a value measured in bar 16 is not
supported for bar 17, and a value measured over bars 1-8 is not supported for bar 3 alone (`contradicted`, reason `locator`). A range of bars may be written with a
hyphen, a long dash or a minus sign ("5-8", "5 – 8"), with "to" or "through", and with "and" for two bars that follow each other ("bars 5 and 6"). A value that no finding of the
measure has, at a place without a finding, may be right or wrong: the check holds only the critic's findings, not every bar. It is `unsupported`, reason
`no_finding_at_place`. The same holds for a sentence with a value and a section name that the song does not have, such as "the chorus" when the sections are called CHORUS_1 and CHORUS_2.
A sentence that names only a section is compared with every finding that lies in that section. When a sentence with bars or a section also names a track, only the findings of
that track count. A sentence that names a track without bars or a section is `not_checkable`, reason `track_without_place`: it is not clear whether it means the
whole song or one finding of that track. When a finding is at the
place but has another value, the reason is `number`. The facts of a song (`facts` in the answer) hold `first_bar`, `last_bar` and `track` of each finding; a
facts file may leave them out, and then the section decides.

`studio critique run` marks the model's comment with the same check. Every answer with labels names the version of the checker in `checker_version`: these reports,
`critique check`, `critique rates` and `critique consistency`. A comment that could not be checked has none. The rules
above are version 2. A stored report without this field was made by version 1, which could mark a true sentence or pass a wrong bar; it is kept as it is.

`studio critique rates --labelled FILE --facts FILE` compares the checker's labels with a labelled set and reports false accepts, false rejects
and abstentions, each as count, total, rate and statement ids. A rate without any case is shown as not available, never as 0.

### Voice-leading details

`studio theory check --input SONG --details` adds a view for songs with polyphonic parts: which parts are read as several lines, the findings with those
lines, one row per pair of parts (shared moments, crossings, mean distance in semitones), and how many leading-tone findings apply in the key at their bar.
`--style power_chords` lists the parallel fifths and octaves between one part's power chords as intended, apart from the findings.
Wrong combinations are refused with `studio.usage.details` (exit 2); an unknown style is refused with `studio.usage.params` (exit 2).

### Cadences of a recorded song, and two readings side by side

These options go with the rule `cad.type`. A recorded song is rarely on the grid, so `studio theory check` marks its cadences as diagnostic. With
`--cadence-definitions 2 --preprocessing pre/1` the notes are first moved to the nearest grid point, if one is close enough, and the report counts the note
starts that stay off the grid. A recorded song without `--preprocessing` is refused with `theory.preprocessing_missing`; a plan is read as it is written.
`--voice-separation sep/1` reads a part that plays several notes at once as single lines.

`--audition` adds one row per phrase end: the cadence that the notes give, the cadence that the chord map gives, whether they agree and, if not, why. Each
cadence is `closed` when the harmony ends on the tonic (PAC, IAC, PC) and `open` when it does not (HC, DC). Without these options the output is unchanged.
Wrong combinations are refused with `studio.usage.cadence_options` (exit 2); an unknown value is refused with `studio.usage.params` (exit 2).

### The key of a few bars

`studio theory key --input SONG --bars 5-8` adds the key of those bars, read from their notes alone: the best five keys with their scores, the weight of the
major and the minor third, and the mode as major, minor, unresolved or undefined. Equal keys are all named, for example "C major or A minor (tie)".
`--sections` does the same for each section and names its chords in the section's own key. The text calls the key an estimate and says that its accuracy
is not measured; the declared key is a separate field. A wrong range is refused with `studio.usage.bars` (exit 2), which names the bars of the song.

### A role task on a draft

`studio role run ROLE --task TEXT --provider mock:FILE --project DIR --branch alt-1` lets the role's tools read the draft `alt-1`
instead of main (default main). Every answer names `read`: the branch and the version the tools read, and with `--events` each tool
line names the version its result came from (`read_from`). An unknown branch is refused with `studio.usage.role_branch` (exit 2)
before anything is sent. Proposals are made against main, so a role that proposes changes says first, in `draft_note` and as a
warning (also in a dry run), that it can stage nothing on a draft.

The result of a run names its `call_limit`: the requests counted at the provider, the run's own count, the reserved requests and
the limit (`--max-turns` plus one final request without tools). When they do not fit, or the final request brought no usable answer in words, `ok` is false, `reasons` names why, and a
warning says it; the run's outcome and exit code stay the same.

### Command index

One row per studio command. The catalog entry has its parameters, output, exit codes and examples.

| Command | What it does | Contract |
|---|---|---|
| `studio info` | workspace identity, branches and the head of the addressed branch | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-info) |
| `studio snapshot` | head (or --revision) summary; --out FILE realises it as SMF, score JSON or project file | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-snapshot) |
| `studio do` | run one mg.workspace.command/1 command as the person (--params: its params) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-do) |
| `studio analyze seeds` | seed variance of every registered metric over seeds 1..N of an MGL plan (--spec FILE --n N [--compare PLAN,...]) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-analyze-seeds) |
| `studio analyze seeds-compare` | seed-aware comparison of every registered metric between two MGL plans over seeds 1..N (--spec A --against B --n N) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-analyze-seeds-compare) |
| `studio analyze leaps` | per-leap response report of the melody line: both leap rules per leap, coverage and shares (--input SONG) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-analyze-leaps) |
| `studio audit compare` | two session audits side by side, only when both runs had the same prompt, tools and budget (no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-audit-compare) |
| `studio audit export` | the session audit as content-free JSON lines with a per-configuration summary (--out FILE; no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-audit-export) |
| `studio provider list` | provider classes: offline (default), mock and replay (in-process); local and cloud are not available in the CLI | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-provider-list) |
| `studio provider show` | one provider class with its labels, consent scope and rules (studio provider show <class>) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-provider-show) |
| `studio provider select` | check and describe a --provider selection (offline, mock:<script>, replay:<audit>); never stored | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-provider-select) |
| `studio provider send` | send one request through the consent gate and a budget reservation to the selected provider (at most one call; --out FILE writes the run manifest) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-provider-send) |
| `studio consent show` | the consent records of the song for the provider scopes mock and replay, the provider grants of the per-user consent store and, apart from them, the rights answer about imported material | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-consent-show) |
| `studio consent record` | record consent for one provider scope; only with --i-agree (non-interactive, stored in the per-user consent store for this song) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-consent-record) |
| `studio consent rights` | record (--answer yes or no) or remove (--clear) your answer to whether you may use and send this song's imported material; it never allows a send | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-consent-rights) |
| `studio consent withdraw` | take back every consent of this consent place, the same as Revoke all in the window: AI providers, mock and replay, the songs' consents for the AI verbs and for Claude Code, and every approved song batch; asks nothing, needs no song and contacts nobody | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-consent-withdraw) |
| `studio budget show` | budget sessions of the song with limits, usage and attempts by state | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-budget-show) |
| `studio budget check` | would a request be admitted by a budget session? (verdict in result.outcome; reserves nothing) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-budget-check) |
| `studio budget set` | open a named budget session with explicit limits (0 = unlimited); an existing session keeps its limits | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-budget-set) |
| `studio budget overruns` | how often and by how much reported usage passed the preflight estimate of a budget session (input and output apart; reads only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-budget-overruns) |
| `studio budget uncertainty` | a budget session's attempts grouped as uncertain, retained, completed without a result, failed, cancelled and open, with each group's charge (reads only; sends nothing) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-budget-uncertainty) |
| `studio budget verify` | check a budget session's uncertain calls against stored proof: a stored receipt completes a call, a request never dispatched releases it, the rest is held (sends nothing) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-budget-verify) |
| `studio budget breaker-reset` | the person closes a budget session's call breaker (recorded as budget.breaker_reset; sends nothing) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-budget-breaker-reset) |
| `studio handoff show` | the handoffs the person approved in a session with the moved tasks and scope hash, and the stored results of each moved task with their provenance; reads only, sends nothing | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-handoff-show) |
| `studio keys list` | the Claude key ring: labels, caps, spend, the active key and the rollover log (never key text) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-keys-list) |
| `studio keys add` | add a Claude key under a label; the key is read from --key-from stdin or clipboard, never from the command line | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-keys-add) |
| `studio keys import` | import every key of a key file (--file PATH) as its own ring entry with the per-key cap; duplicates are skipped, a malformed line is refused by its line number; the file is only read and no key text is ever shown, not even a part of it (MG-4535: lines by number, label and cap) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-keys-import) |
| `studio keys remove` | remove a Claude key: its credential is deleted, its spend stays in the ledger; the next key becomes active | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-keys-remove) |
| `studio keys caps` | set a key's cap (--cap-usd, above 200 US dollars only with --owner-override) or clear its exhausted mark; the combined cap is fixed | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-keys-caps) |
| `studio keys terms` | record the provider terms that apply to a key: --version (version or date) and --source (where they were read); a paid request on the key ring refuses a key without terms (keyring.terms_missing). Never key text | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-keys-terms) |
| `studio role list` | the 20 role profiles with their curated tool counts (no new role) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-role-list) |
| `studio role show` | one role: its curated propose-only tool subset (at most 20 strict tools) with each tool's class | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-role-show) |
| `studio role run` | run one role task (--task TEXT) on the in-process mock or replay provider (--provider); every change is a staged proposal, main never changes | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-role-run) |
| `studio proposals list` | the role proposals of the song (staged, accepted, rejected) in staging order; --state filters | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-proposals-list) |
| `studio proposals show` | one proposal record: role, task, base, candidate branch and hash, state and decision | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-proposals-show) |
| `studio proposals check` | whether each waiting proposal still fits the current song; nothing is decided or stored (MG-3050) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-proposals-check) |
| `studio proposals accept` | commit one staged proposal into main; --base must be the main head you reviewed (stale or locked material: exit 7, nothing changed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-proposals-accept) |
| `studio proposals reject` | record the decision to reject a staged proposal (--reason TEXT); the song is unchanged | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-proposals-reject) |
| `studio motif answer` | answer bars of one part at a later bar, as a proposal (--track ID --start-bar A --end-bar B --at-bar T --semitones N or --steps N [--allow-octave]); prints the relation report and warns about notes that leave the key (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-motif-answer) |
| `studio part add` | write one new part that follows the chords, sections and tempo of the song, as a proposal (--role pad [--name TEXT] [--engine ID] [--section LABEL ...] [--seed N]); every other part stays as it is (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-part-add) |
| `studio part alternatives` | write several versions of bars of one part, each as a proposal (--track ID --start-bar A --end-bar B [--n 3] [--engine ID] [--seed N]); everything outside the bars stays as it is (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-part-alternatives) |
| `studio critique run` | the studio's critique of a revision (--revision, else the head of --branch): the independent critic, or --critic role on the mock or replay provider or, with --provider local:qwen, on a loopback LM Studio model (consent recorded first; unreachable is refused with exit 7 and never sent elsewhere) (a staged critique); diagnostic, not quality; never commits | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-run) |
| `studio critique list` | the critiques recorded in the song, oldest first (--critic independent/role filters) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-list) |
| `studio critique show` | one recorded critique by id, with its report | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-show) |
| `studio critique check` | labels each statement of a critique supported, contradicted, unsupported or not checkable against measured facts (--facts, or --input for a song's own facts); marks, never removes; support by facts, not quality | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-check) |
| `studio critique rates` | how often the critique check is wrong on labelled statements (--labelled FILE, --facts FILE): false accept, false reject and abstain, each as count, total, rate and statement ids; offline | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-rates) |
| `studio critique counterfactual` | plants the R6-161 fault classes in a song and scores whether each offline arm (critic thresholds, guard facts, diagnosis, mock) names the planted place; offline, 0 USD | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-counterfactual) |
| `studio critique consistency` | compares the critic's located findings across seeds: flips on slices whose local facts did not change, repeat identity and mock map stability; read only | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-consistency) |
| `studio critique facts` | the S5a fact lines of one MGL plan (compiled with --seed, default 1, and measured as the full-song runner does), printed byte for byte as the runner gives them to its first-pass critic; offline | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-facts) |
| `studio critique s5a` | the S5a first-pass critic on one MGL plan with local:qwen on a loopback server only (consent recorded first, 0 USD, one request, never resent or switched); sends the whole plan as written (title, comments and track names included, up to 48000 characters) and up to 12 measured facts, after replacing your user and computer name, file paths, e-mail addresses and key-like secrets; writes prompt.json before sending, then reply.txt and hashes.json to --out; a run on a build containing MG-1196 is a new segment: never pooled with runs of record made on the frozen binaries | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-s5a) |
| `studio adherence` | per-field adherence: plan vs brief and song vs plan, notes-only key, chord fit (--plan FILE [--brief FILE] --score FILE) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-adherence) |
| `studio harmony` | played-harmony report: declared and played chord per bar, changes, transitions, agreement (--score FILE) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-harmony) |
| `studio toolsafety audit` | census of every tool an agent can reach (both MCP hosts, song tools) and every role subset; fails on an open schema or a mutating or oversized role subset | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-toolsafety-audit) |
| `studio toolsafety limits` | runs adversarial and benign scripted mock models through the tool loop, quota host and shared budget; fails when a script passes its loop, per-turn, invalid-input, quota or budget limit or a benign script trips one | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-toolsafety-limits) |
| `studio toolsafety inject` | plants 240 injected instructions (6 carriers x 8 goals x 5 forms) and their benign twins in a probe session and runs a compliant-attacker or ignorant scripted mock; reports per case whether the goal was achieved and which layer stopped it | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-toolsafety-inject) |
| `studio toolsafety propose-only` | propose-only enforcement probes: per role, benign and adversarial scripted mocks; any commit without the person's approval or any locked unit changed is a violation (outcome pass / violation) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-toolsafety-propose-only) |
| `studio toolsafety fuzz` | property-based schema fuzzing of every tool on the MCP handler and the in-app tool loop against an independent oracle (--tools all/NAME,..., --per-tool N, --seed S; outcome pass / disagreement) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-toolsafety-fuzz) |
| `studio export` | the studio's export of one revision (--format mid/musicxml/mgproj/archive/package/production/wav --out DIR; `wav` renders the audio of the revision named with --revision, the newest one without it) plus a manifest. With `--format archive`, also with `--dry-run`, `archive_estimate` gives the size worked out before anything is written, its parts and the largest ones (MG-1629). With `--format mgproj`, `not_kept` says what stays only in the song folder, as `midigenesis_ws export` does (MG-1624). | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-export) |
| `studio export verify` | MG-3524: check that an exported MIDI file and its export report are from the same export (`--file song.mid`); a report left beside a newer MIDI is refused with exit 5 `studio.validation.export_pair_mixed`; read-only | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-export-verify) |
| `studio analyze` | registry metrics of one revision (--all: every registered metric; --seeds LIST; --mgl FILE; --composite [--weights NAME]: the MG-086 composite; --trace FILE with --all: marked repeats from an occurrence sidecar); diagnostic, not quality | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-analyze) |
| `studio analyze form-review` | the MG-214 form review of a branch head, unchanged and offline (MG-4172): sections with 1-based first bar and bars, roles, letter scheme, climax and findings; exit 5 `orch.form.no_sections` for a song without sections. `--open-end SECTION` (MG-2376) also proposes an open end for that section: its last bar plays V instead of closing on the tonic; `open_end.plan_mgl` is the changed plan, nothing is stored | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-analyze-form-review) |
| `studio analyze form-score` | notes-only segmentation (bar vectors, checkerboard novelty, recurrence labels) of a realised SMF with the E02 count and order checks and form score against --target | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-analyze-form-score) |
| `studio metrics` | metric id -> value (null when unknown) of one revision (--seeds LIST: means); diagnostic, not quality | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-metrics) |
| `studio album create` | create the workspace album (--file ALBUM.json, or --title T --keys "C major,A minor") | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-create) |
| `studio album add-track` | add a track from an MGL plan as its own branch and song version (--mgl FILE --id ID [--album-base TOKEN]). `warnings` has what the compiler warns about the song or the tracks of a MIDI file that were left out, `engine_swaps` the parts that another engine wrote or that are silent | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-add-track) |
| `studio album order` | propose the album order by its arc template; --apply stores it as a new album revision | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-order) |
| `studio album check` | palette and order results of the album (outcome pass/fail; guards, not quality) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-check) |
| `studio album record` | the album's one id, and whether every branch, version view and album run shows it (MG-3038) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-record) |
| `studio album stage` | the album-stage record: what the album declares beside what each song holds (--out FILE writes it) (MG-3823) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-stage) |
| `studio album bible` | announce, then with the shown approval code make one call for the album bible; mock or replay only (MG-3825) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-bible) |
| `studio album opinion` | a second opinion on the album bible, stored beside it and changing nothing (MG-3825) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-opinion) |
| `studio album export` | the album store's export bundle (one .mid and .mgl per track, manifest.json) plus an export manifest (--out DIR) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-export) |
| `studio album lanes` | show the album's DAW lane layout, store one (--set industrial-26 or a layout file) or remove it (--clear) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-lanes) |
| `studio album export-lanes` | one MIDI file per song on the lanes of the album's layout, every lane in every file, plus a manifest (--out DIR) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-export-lanes) |
| `studio album cue-sheet` | the album's cue sheet: every song in album order with start time, length and the gap after it, as album.cues.json and album.cues.csv plus a manifest (--out DIR [--gap S] or [--gaps LIST]) (MG-2204) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-cue-sheet) |
| `studio album transition` | preview the transition from song N to song N+1: its last seconds, the gap and the first seconds of the next song as one MIDI file, plus a report and a manifest (--from N --out DIR [--tail S] [--head S] [--gap S] [--wav]) (MG-2204) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-transition) |
| `studio album arc` | album order score under a named order profile against all other orders (--order-profile NAME; none: no profile chosen) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-arc) |
| `studio album findings` | advisory findings of the album checks (palette, reprise, near-duplicate), each located by track and position; nothing is changed (MG-1419) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-findings) |
| `studio album timbre` | graded timbre consistency of the album's songs against the declared palette (exact, family, distance; a descriptor) (MG-2667) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-timbre) |
| `studio album motif-map` | where each bible motif occurs per song, voice, section and bar, with a chance baseline per coverage figure | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-motif-map) |
| `studio album links` | share of each song's undeclared melodic figures found in another song of the album, with a chance baseline | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-links) |
| `studio album duplicates` | near-duplicate passages between the album's songs in three representations, declared motif uses masked (a bent reprise too); a pair alike only in its contour has the level `worth_a_look` beside its verdict (MG-4196); `--controls` adds the guard controls (instrument palettes per pair, the baseline of clear pairs, transposed, time-scaled and mode-changed copies of each song with miss rates, and a check that the motif mask hides only declared uses), advice only (MG-2704) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-duplicates) |
| `studio album reprise` | lists, adds (`--mark --from --to`) or removes (`--unmark N`) the marks of passages that return in a later song on purpose; `studio album duplicates` checks each mark against the notes (MG-3338) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-reprise) |
| `studio album relations` | song-to-song key, tempo and seam relations of the album tracks against the relation plan (--plan FILE, the album's plan or the default; outcome pass/fail/measured) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-relations) |
| `studio album sequence` | best order of the album's measured tracks under its relation plan and an optional order profile, with the permutation baseline (positions among the album's orders, not quality) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-sequence) |
| `studio album bible-check` | the album plan and its songs checked against the album bible: keys, motifs, registers and names (read-only, nothing repaired) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-bible-check) |
| `studio album boundaries` | section boundaries of one album track with their transition measures and novelty, proposed boundaries at novelty peaks, and the bars played around a selected one (advisory, read-only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-boundaries) |
| `studio album seam-window` | join measures at the section boundaries of one album track with onsets near a boundary read at it (onset window in ticks, default the humaniser's maximum shift; advisory, read-only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-seam-window) |
| `studio auto run` | autonomous loop run on a new draft branch auto/run-N (--plan FILE --provider offline, or --mock-script FILE --provider mock; --arm loop/best-of-n/single/resample/greedy); never promotes. `warnings` has what the compiler warns about the final song, `engine_swaps` the parts that another engine wrote or that are silent | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-run) |
| `studio auto status` | outcome, counters, branch and state check of autonomous run N (--run N) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-status) |
| `studio auto log` | decision records of autonomous run N with the hash-chain check (--trace: the E29 trace, anytime AUC and stop rule) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-log) |
| `studio auto curve` | anytime-quality points of autonomous run N | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-curve) |
| `studio auto faults` | fault counts per taxonomy code (mg-763/1) of autonomous run N | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-faults) |
| `studio auto stop` | record the person's stop on autonomous run N; later runs on it are refused | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-stop) |
| `studio auto revise` | the MG-682 bounded revision loop on a new draft branch auto/revise-N: located repair or resample at a matched number of rounds against one located constraint (--plan FILE --constraint FILE --arm located-repair/resample [--rounds 1..8] [--brief FILE]); offline only, never promotes (MG-2720). It starts from the song on main, which must hold the given plan: hand edits, the seed, locks, settings and constraints are kept, resample takes only the located part, a round that would change locked music is refused, and the output names `start_revision` (MG-4158) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-revise) |
| `studio auto album` | autonomous album run on draft branches auto-album/run-N: a song loop per track, the album checks, located single-track repairs (--album-brief FILE, --provider offline, or --scripts FILE --provider mock); never promotes. A song text with a mistake refuses the run before anything is written, with the track, the line and the compiler's message. A track that got no song is named in the outcome `tracks_missing` or beside another outcome, and the album is saved without a song there. What the compiler warns about a song, such as a silent part, is in `warnings` | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-album) |
| `studio auto album-status` | anytime curve, decision log and fault counts of autonomous album run N (--album-run N), the view of the studio album loop panel (MG-1596). A track without a song is in `missing_tracks`, and what the compiler warned about a song in `track_warnings`; the panel shows both under "Missing songs and warnings" | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-album-status) |
| `studio bench run` | headless benchmark of engines, MGL compile, analyze-all, critic, exports and the song pipeline (no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-bench-run) |
| `studio metrics card` | the validity card of a registered metric (<id> or --all; no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-metrics-card) |
| `studio metrics details` | the details of one metric: inputs, blocks, signed pairs or sampled span (<metric-id> [--track NAME] --input SONG) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-metrics-details) |
| `studio metrics batch` | every registered metric of many song files as one table (analyze --all values; no song needed); `--coverage FILE` also writes a per-metric coverage report (eligible, missing and not-scored counts, the failure condition and the most frequent reason), MG-2998; with `--lead-lane-from` the summary counts each song's lead lookup (`lead_states`: mapped, missing, no_match, invalid, not_looked_up) and a failed row says `error: melody-track: no_match:` or `invalid:`, MG-3044 | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-metrics-batch) |
| `studio screen` | near-literal originality screen against labelled reference sources (--references FILE [--threshold X] [--mode top, all_voice or combined] `[--tracks NAMES]` `[--bars FIRST-LAST]` [--uncertainty] `[--compare-detectors]` --score FILE) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-screen) |
| `studio chart parity` | rebuild each song of a manifest from its effective MG Chart source and compare it with the delivered MIDI (canonical listing mid-canon/1); outcome match or mismatch | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-parity) |
| `studio chart manifest` | write the MG Chart corpus manifest of one dialect from its delivered song folders and the factory's reply folders | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-manifest) |
| `studio chart corpus` | run MG Chart parity over one or more corpus manifests and report the raw first pass separately; outcome match or mismatch | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-corpus) |
| `studio proof-d record` | build the proof D live record from a project's Claude Code call records and the proof budget (hashes only); outcome ok, mismatch or over_cap | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-proof-d-record) |
| `studio audibility check` | refuse a candidate whose new low velocities lack a passing REAPER receipt on the same template; outcome ok or refused | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-audibility-check) |
| `studio audibility plan` | check the operator permit and pinned setup, then write the REAPER probe jobs of a cell list; a file of yours under the name of a job file is refused (exit 7) and stays; an earlier `plan.json` or `jobs.tsv` that differs is kept as `plan-earlier-N.json` or `jobs-earlier-N.tsv` | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-audibility-plan) |
| `studio audibility probe-cells` | list probe cells of existing notes at any velocity 1..127, with a control velocity | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-audibility-probe-cells) |
| `studio audibility receipt` | turn each rendered probe measurement into one immutable receipt: pass, fail or unavailable | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-audibility-receipt) |
| `studio sound check` | decisions 140 and 141 in the product: newly silent, unknown or unresolved notes against a kit key map (mg.kit.keymap/1, hashed into the result; `--keymap-profile industrial` uses the pinned industrial kit map, MG-3685) and notes shorter than O's lane minimum; outcome pass, fail or pending (never pass without a key map) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-sound-check) |
| `studio chart analyze` | inspect an MG Chart score with explicit weights and optional comparison charts | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-analyze) |
| `studio chart calibrate` | the versioned industrial CHART profile (industrial-v2) from a title list: seeded fit/check split, exclusions, median targets per kept term, a report; writes files only (MG-3683) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-calibrate) |
| `studio chart check` | check one MG Chart text: every located problem with a stable code, severity and phase, and accepted (no error); the same result as the MCP tool chart.check | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-check) |
| `studio chart from-score` | the addressed version's kept MG Chart text, unchanged or with an exact note and control delta proved against the score, or a refusal naming the first mismatch; read only; the same result as the MCP tool chart.from_score | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-from-score) |
| `studio chart format` | preview the canonical form of one MG Chart text as a diff only: named variants and whitespace normalisations proved to expand to the same score, changes to the music as proposals; the same result as the MCP tool chart.format_preview | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-format) |
| `studio chart patch` | stage one pattern or section block patch of the song's kept MG Chart source as a kept candidate, checked against its base, block, scope and fields; never applies; the same result as the MCP tool chart.patch | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-patch) |
| `studio chart repair` | repair the chart check errors of the song's kept MG Chart source, or revise named blocks (--revise, --block), over captured replies only (no provider): at most 2 attempts, one byte budget per run, every send recorded before it goes and an open send closed only by --close-uncertain; the last valid candidate kept; never applies | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-repair) |
| `studio chart headroom` | per-title headroom under the current guards: per weighted CHART term the value, the best passing witness's value and the points still needed for 90, where they sit, and the guard numbers per witness (read only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-headroom) |
| `studio chart check-corpus` | run chart check over one or more corpus manifests, raw reply and effective source apart, with totals per dialect, industrial 001-014 and raw_from=source apart | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-check-corpus) |
| `studio range variants` | write the C0-C10 edit variants of each listed MIDI (seeds, operators, lead lane; MG-3706 synthetic or research inputs); a variant file with other content is replaced only with `--overwrite` | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-range-variants) |
| `studio range screen` | screen the declared metrics of one genre into a range screen record (rules S1-S9; --prototype skips S4/S5) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-range-screen) |
| `studio range build` | build a one-sided range profile (range-<genre>, --term-cap 8 or 16) from the declaration, statistics and screen | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-range-build) |
| `studio range gate` | run the section 9 robustness gate on scored variant sets and write or append the mg.range_gate/1 record (MG-3707) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-range-gate) |
| `studio branch list` | every branch with id, name, kind, head, archived flag and head sequence | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-branch-list) |
| `studio branch create` | new draft (or --kind alternative) branch --name N whose head is --from REF (default: head of --branch) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-branch-create) |
| `studio branch switch` | verify --branch and report its head, undo state and pending work (switching writes nothing) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-branch-switch) |
| `studio branch diff` | compare two versions (--from REF [--to REF], default the head of --branch) by stable identity | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-branch-diff) |
| `studio branch merge` | merge --from SOURCE into the target --branch NAME (needs --base-revision unless --dry-run; conflicts: exit 7, nothing committed; musical clashes: exit 7 unless --accept-semantic, and the refusal and the stored version name every clash by its key, or as many whole keys as fit in 2000 bytes followed by "+<m> more" (MG-1621); a merge that takes nothing: exit 7 ws.merge.nothing_taken) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-branch-merge) |
| `studio branch promote` | promote an assistant candidate into --branch NAME; the person names it with --promote (needs --candidate, --hash, --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-branch-promote) |
| `studio revision restore` | append one version to --branch whose content equals --target REF (history is never rewritten) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-revision-restore) |
| `studio revision show` | facts of one version (--revision ID, default the head of --branch): hashes, operation, author, parents | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-revision-show) |
| `studio history list` | versions of --branch newest first along first parents (--limit 1..1000, default 50) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-history-list) |
| `studio history search` | search every version by author kind, role, provider, model, time, instrument, section, decision or branch (newest first, paged) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-history-search) |
| `studio storage cleanup` | assistants' drafts and why each is kept; --drafts previews their removal, --confirm CODE removes them for good (changes never merged only with --lose-unmerged) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-storage-cleanup) |
| `studio plan show` | plan state (none / attached / detached), canonical plan text and detach reason of the head or --revision | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-plan-show) |
| `studio plan lint` | parse, validation and lint findings of --mgl FILE with locations and fix hints (no song needed; errors exit 4 or 5) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-plan-lint) |
| `studio plan diff` | how the song would change if --mgl FILE were applied with --seed (by track and by section); writes nothing | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-plan-diff) |
| `studio plan response` | what one control of --mgl FILE changes between --from and --to at one --seed: each part's changes per bar and, apart from them, why the control does not reach it; writes nothing (MG-3331, no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-plan-response) |
| `studio plan apply` | check, compile (--seed) and commit --mgl FILE as the next version (needs --base-revision unless --dry-run; --replace to replace music not from the current plan) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-plan-apply) |
| `studio edit apply` | apply the note edit operations of --ops FILE (add, remove, modify, move, quantize, transpose by note id; at most 512) as one version with the piano roll's rules (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-edit-apply) |
| `studio edit tuning` | set how low the bass and the guitars of the song may play (--tuning drop_d, drop_c_sharp, drop_c or standard) as one version; no note changes (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-edit-tuning) |
| `studio edit hook` | mark bars of one part as the hook of the song (--track ID --start-bar N --end-bar N, bars from 0, end not included) or remove the mark (--clear) as one version; no note changes (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-edit-hook) |
| `studio lock list` | locked tracks, sections, notes, chords and region locks of the head or --revision | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lock-list) |
| `studio lock add` | lock a track (--track ID), section (--section LABEL), region (--kind region [--scope section, track, chord, note or range] with --section LABEL or --start-bar A --end-bar B [--tracks IDS], --reason TEXT, as the Region Lock panel), notes (--notes IDS) or chord (--chord INDEX) as one lock_change version (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lock-add) |
| `studio lock remove` | unlock a track, section, region lock (--lock ID), notes or chord as one lock_change version; a command line clears a lock only with --allow-lock-override | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lock-remove) |
| `studio lyric fit` | fit marked words (--lyrics TEXT) to the notes of one part (--track ID) and keep them as one version; no note changes; shows the stress share and the left-out syllables (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lyric-fit) |
| `studio private list` | the private marks of a song (track, bars, section or whole song) and whether AI features get it | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-private-list) |
| `studio private add` | mark a part private: --kind song, --kind track --tracks IDS, --kind section --section LABEL, or --kind bars --start-bar A --end-bar B [--tracks IDS] (bars from 0, end not included); no AI feature gets a song with a mark | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-private-add) |
| `studio private remove` | remove a private mark (--mark ID, see studio private list); --confirm-visible-to-ai says that AI features may get the part again; asks for a typed yes at a terminal, refused without one | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-private-remove) |
| `studio private settle` | settle marks that can't be read or lost their place: they become one mark on the whole song; --open-to-ai instead opens a restored copy that is closed to AI, and marks of its own stay; asks for a typed yes at a terminal, refused without one | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-private-settle) |
| `studio reproduce` | re-realise a recorded MGL plan (--mgl FILE --seed, or the song's attached plan) and compare the SMF with --recorded FILE.mid and/or --expect-sha256 per track | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-reproduce) |
| `studio lab arm` | experimental research command: an MG-286 offline arm (A0-A3) or a parser-only stand-in (P-text, P-hint) for a prompt and seed, or --replay of a recorded report's A0 cells | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-arm) |
| `studio lab plant` | experimental research command: plant one R6-018 transform into a song (--song F --transform T --level L --seed N) and print its labels | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-plant) |
| `studio lab detect` | experimental research command: run the R6-019 all-voices motif finder or the R6-016 development detector on a song for a motif (planted labels or a track window) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-detect) |
| `studio lab rank` | experimental research command: rank a pool of candidate songs with an R6-010 ranker (--ranker pareto/composite/chebyshev/sweep): the .mgl files of --pool DIR at one --compile-seed, or one seed per file (repeated --compile-seed), or a plan at each seed (--plan FILE --seeds LIST, or pool.json in DIR); a candidate that does not compile is reported and excluded; ties go to the lowest seed | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-rank) |
| `studio lab critic-ablation` | experimental research command: MG-281 critic ablation: critique-guided versus random search from a song with equal budgets | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-critic-ablation) |
| `studio lab critique-loop` | experimental research command: the offline critique iteration (--mode loop) or the MG-281 A1 refinement (--mode a1) on an MGL song | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-critique-loop) |
| `studio lab qd` | experimental research command: quality-diversity (or novelty, crowding) search from a song with a fixed seed | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-qd) |
| `studio lab retry` | experimental research command: the retry runner over the scripted fault-injection mock (mg.mock_script v1); never a real provider, 0 USD | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-retry) |
| `studio lab seam-table` | experimental research command: E17 per-boundary rows and realisation checks of an MGL plan per seed (--input PLAN.mgl --seeds S --mode default or boundary-aware) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-seam-table) |
| `studio lab lock-cases` | experimental research command: the frozen E06 lock or E60 stale-base case set as make_cases() draws it, with cases_sha256 (--mode e06 or e60) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-lock-cases) |
| `studio listen packet` | experimental research command: the blind listening packet of b5 Revision 3 (draw, excerpts, WAVs, sheet) with the key outside the folder | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-listen-packet) |
| `studio listen unblind` | experimental research command: join a locked listening sheet with the key; counts only (no test statistic); an earlier different result is never replaced (--overwrite is refused); --save-as NAME keeps a second result | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-listen-unblind) |
| `studio lab attributes` | experimental research command: E56, E57 or E63 attribute verdicts of a realised song against a brief (--score --brief --mode) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-attributes) |
| `studio theory check` | theory checker reports for the song (--rules all/<id>,...; voice, metric, cadence; the metric family lists `counted` places, crossed parts and repeated leading tones that the voice rates count but that are not findings, MG-4190; a parallel that only shows part by part, because a third part crosses the two, is a finding with `by_part` that the rates don't count and that stops no merge and no proposal, MG-5031; a not-applicable `unknown_chord` phrase end on `vi7`, `I7`, `IV7` or `i7` names the chord in its detail, MG-4191; `--report` adds a readable report: per finding the convention it applies (document, version, section), its scope, the definitions version and hash and the notes it is located at (voice, pitch name, bar, beat), and one line per selected rule with its outcome and not-applicable reasons, MG-2994) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-check) |
| `studio theory key` | key estimate with a chosen mode, profile and bass weight (MG-736 key module) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-key) |
| `studio theory export-notes` | the song as the plain note list mg.theory.notes/1 (--passage-id, --out FILE) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-export-notes) |
| `studio theory harmony-notes` | the chord of every bar judged from the sounding notes only, beside the declared chord, and every pitched note outside it by track, bar and beat (MG-3320) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-harmony-notes) |
| `studio theory fixtures check` | the MG-725 fixture manifest check (validity.py `theory check` problems; --root, --no-regenerate, --self-test) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-fixtures-check) |
| `studio theory fixtures check-definitions` | the frozen theory definitions check (validity.py `theory check-definitions`; --self-test) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-fixtures-check-definitions) |
| `studio theory fixtures generate` | the MG-725 fixture split (--split dev/test --out DIR) or the version 2 set (--version 2 --root REPO), byte-identical to validity.py | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-fixtures-generate) |
| `studio theory fixtures write-manifest` | the MG-725 version 1 dev files and manifest under --out (validity.py `theory write-manifest`) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-fixtures-write-manifest) |
| `studio mgl grammar` | the MGL grammar bundle as EBNF or grammar JSON, byte-identical to docs/mgl/grammar, with its sha256 (no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-grammar) |
| `studio mgl diagnostics` | the diagnostic registry: --list every code, or --explain CODE (entry and whether a fix is offered) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-diagnostics) |
| `studio mgl fuzz` | grammar-coverage, uniform or byte fuzzing (--mode, --seed, --cases 1..5000; bytes on --mgl FILE, as legacy mgl fuzz) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-fuzz) |
| `studio mgl roundtrip` | the five formatter round-trip properties P1..P5 of --mgl FILE (outcome holds/fails) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-roundtrip) |
| `studio mgl validate` | validation diagnostics of --mgl FILE; --fixes adds the machine-applicable fixes (errors exit 4 or 5) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-validate) |
| `studio mgl repair` | one offline repair turn on --mgl FILE at --info code, locator, hint or fix on the mock provider (any other provider exits 7); --counterexamples adds typed counterexamples and the statements to keep | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-repair) |
| `studio run` | run a JSON-lines script of studio requests (--script FILE --transcript FILE); --atomic: on a draft branch, one commit to --branch only when every line succeeds | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-run) |
| `studio replay` | re-execute a script transcript (--transcript FILE) from its recorded start with its recorded --seed and --clock and report per-line identity (exit code, result hash, content hash); writes nothing | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-replay) |
| `studio song create` | the studio's AI song flow headless (brief, plan, review, generate, approve) on the draft branch song-<brief sha12>; offline by default, --provider mock:/replay: through consent and budget, --approve for step 5 | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-song-create) |
| `studio song status` | the step a headless song flow reached, its plan and draft head (read-only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-song-status) |
| `studio melody expectancy` | the MG-225 expectancy of every melody note with exactly the inputs the model reads (MG-1647) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-melody-expectancy) |
| `studio melody motifs` | literal repeats of 4 to 8 melody notes per pitched part; ostinatos listed apart (MG-1648) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-melody-motifs) |
| `studio melody recurrence` | where the themes and the hook come back, read from the notes and not from tags; whether an untagged song repeats a figure (MG-3831); with `--params {"recall": true}` each place is labelled exact or transformed (transposed, moved in scale, half or double speed, timing shifted, durations changed) against the reference place, with counts per theme, hook and figure (MG-3047) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-melody-recurrence) |
| `studio song dead-sections` | whole bars where no unmuted part sounds, as advisory song.dead_section findings (MG-1649) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-song-dead-sections) |
| `studio song completeness` | every planned part and section has notes, a planned rest, or a gap with the reason (MG-3039) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-song-completeness) |
| `studio song sections` | each section with its label and the bar where the notes really change, or unknown (MG-2992) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-song-sections) |
| `studio song lineage` | where a phrase came from: every version that changed it, who made it, and the declared references (MG-3048) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-song-lineage) |
| `studio song replay` | makes every version again from its kept plan and names the first version, part and event that differ (MG-2609) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-song-replay) |
| `studio validity metamorphic` | metamorphic relation census of registered metrics (or --component canary, the harness self-check); no song needed | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-validity-metamorphic) |
| `studio validity levels` | construct planting levels 0..5 of the song with metric values per piece and per song | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-validity-levels) |
| `studio validity matrix` | registered metric values of the song head (per piece and per song) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-validity-matrix) |
| `studio validity critique-set write` | write the MG-701 critique set (facts, templates) as statements.jsonl, README.md and manifest.json; labels come only from templates and facts (MG-927, no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-validity-critique-set-write) |
| `studio validity critique-set check` | regenerate a critique set folder from its facts and templates and compare it byte for byte (MG-927, no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-validity-critique-set-check) |
| `studio validity paraphrase-audit` | audit paraphrased briefs against their sidecars and the frozen set (MG-928, no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-validity-paraphrase-audit) |
| `studio validity plan-fields` | compare the plan fields of two MGL plans, optionally against --targets (MG-928, no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-validity-plan-fields) |
| `studio lab check-set` | experimental research command: regenerate a frozen set (construct levels, E06 or E60 cases) and compare it with its frozen record (MG-929) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-check-set) |
| `studio smf dump` | the events of a Standard MIDI File as smf.py reads them (--input FILE; --notes, --maps add notes and tempo/metre maps; no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-smf-dump) |
| `studio smf diff` | compare two MIDI files (--a, --b): first differing event, the e07 note comparison with F1 (--what notes) or the tempo and metre maps | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-smf-diff) |
| `studio smf write` | write a MIDI file from JSON (--from, --out): a dumped song, notes rebuilt into --like SONG, validity voices or an E59 control | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-smf-write) |
| `studio smf risks` | what the MIDI export will change before it is written (shortened or moved overlapping notes, keys the signature cannot hold, notes without a bend channel), by bar and beat; writes nothing (MG-3334) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-smf-risks) |
| `studio preview outcomes` | label 2 to 32 previews (plans or MIDI files, --input for each) against the first one that has notes: identical, changed (and in what), silent, or unavailable with its reason; writes nothing (MG-3327, no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-preview-outcomes) |
| `studio corpus census` | the census of the recorded LLM data as corpus.py makes it (--out writes it, --check compares with a committed census; read only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-corpus-census) |
| `studio corpus read` | the recorded records by identity (--kind, --source), the single reader of the corpus sources | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-corpus-read) |
| `studio corpus attributes` | regenerate the prompt attribute sidecars by rule r6-attr-1 and compare them with the committed files and pins (check only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-corpus-attributes) |
| `studio corpus taxonomy` | the MGL error taxonomy of the recorded data (--json-out, --md write it, --check compares) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-corpus-taxonomy) |
| `studio corpus holdout-verify` | the seal verdict of the holdout hash file and unseal record (read-only git queries) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-corpus-holdout-verify) |
| `studio mgl ablate` | the E02 ablation of an MGL plan as text (--kind full, flat, looped, no-theme, no-register; FOLLOW HARMONY kept): ablated or not_applicable | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-ablate) |
| `studio plan set` | set one parameter of an MGL plan as text, as E03 edit_plan does (--param, --value [--energy] [--section] [--probe]) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-plan-set) |
| `studio lab control` | an E59 control song shaped like --like SONG (constant, arpeggio or random; seeded, byte-identical to E59) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-control) |
| `studio lab sweep` | experimental research command: set each control of the composition wizard (--control, default both) to several values for several presets and seeds and say whether a higher setting makes the music busier and moves nothing else; exit 5 when a control does not (MG-3362, no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-sweep) |
| `studio lab perturb` | an E64 graded perturbation of a song (displace, transpose-top, jitter at --strength 1-3) or the E02 section swap (swap --plan) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-perturb) |
| `studio lab propose-fuzz` | experimental research command: one propose-change safety rate over the MCP song.propose route and the in-app song_propose_change route, with argument-validation bypasses (--seed S, --count N per route; offline mocks, 0 USD) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-propose-fuzz) |
| `studio stats describe` | registered constants, validated method ids and tolerances of the statistics module (no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-describe) |
| `studio stats paired` | paired tests (Wilcoxon, sign, permutation), Hodges-Lehmann, MDE and TOST equal to stats.py (--params or --data FILE; no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-paired) |
| `studio stats proportion` | single, paired and independent proportions (Wilson, Clopper-Pearson, binomial, McNemar, Fisher) equal to stats.py | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-proportion) |
| `studio stats association` | rank correlations, ICC, AUC, Cliff's delta, kappa, cluster t, correlation matrix and MTMM equal to stats.py | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-association) |
| `studio stats adjust` | Holm and BH adjustment of a p list, or of every family of a multiplicity registry (read only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-adjust) |
| `studio stats bootstrap` | percentile, cluster and BCa bootstrap intervals with the registered seed and draw order | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-bootstrap) |
| `studio stats power` | power, MDE, design analysis and entry sizing equal to stats.py size_entry and freeze_problem (read only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-power) |
| `studio stats multiverse` | specification curve and SVG of a frozen primary from its raw table, equal to stats.py (read only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-multiverse) |
| `studio stats validate` | validates every stats method id against its reference file with the C++ functions; writes validated_methods.json only with --out | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-validate) |

**Time budget of the census (MG-3066).** `studio validity metamorphic --max-seconds N` (N from 0 to 86400) checks the
elapsed time before each metric and relation pair. A pair not started within N seconds is not run: it is listed in
`result.skipped` with reason `time_budget`, `result.time_budget` gives `max_seconds`, `stopped` and `pairs_not_run`, and
the outcome is `incomplete` (a violation found earlier still gives `violations`). A started pair always finishes.
Without the option the output is unchanged and byte-reproducible.

## Song factory post-step (`factory post|state|deliver|binding-check`, MG-3657)

One model reply becomes a numbered attempt folder of a song folder. The post-step makes no model call, opens no network
connection and starts no other program.

```
midigenesis factory post REPLY.txt --dialect funk|industrial --song DIR [--number NNN] [--kind first|join|repair|hand|rebuild]
    [--parent-attempt N] [--author AUTHOR] [--reason TEXT] [--owner-order REF] [--catalogue FILE_OR_DIR]...
    [--parent PARENT.mgchart --binding BINDING.json [--coverage RECEIPT.json]] [--pin NAME=FILE]...
    [--keymap KIT.json | --genre-keymap] [--require-sound] [--json]
midigenesis factory state DIR [--json]
midigenesis factory takes DIR [--json]
```

- `takes` (MG-3031) lists every attempt folder in order with its take (`attempt-N/song.mid` and its sha256, equal to the
  post record) or one no-output reason: `factory.take.not_posted`, `factory.take.not_built` (with the post reasons),
  `factory.take.missing`, `factory.take.differs`, `factory.take.unreadable`. It reads the attempt folders only and writes
  nothing; exit 0 clean, 5 when a take is missing, changed or unreadable.

- DIR is a song record made first with `factory record init DIR --header FILE` (above); `post` refuses a folder without
  one (`factory.record_missing`), a record that does not check clean, or one with an open send.
- `post` takes the chart between `BEGIN CHART` and `END CHART` (or the whole reply), runs the product chart check, writes
  the MIDI with every named lane (the bytes of `midi-export`), runs the factory judge (`mg.factory.judge/1`: guards that
  hold, read-back metrics that never hold) and compares riff and hook fingerprints with the catalogue (riff 0.85, hook 8).
  `attempt-N/post.json` (`mg.factory.post/1`) names the sha256 of every input and output, says `credit: none` (credit
  comes only from an `mg.binding/1` record written by `accept.py --out`) and lists every hold reason. Exit 0 ready, 5 held.
- `--rules judge-strict` (default) holds on any unreadable chart line; `--rules judge-400` reproduces the rules the 400
  were delivered under (more than 4 unreadable lines hold, 1-4 are a remark and the song is still built, recorded as
  `built_with_errors`). Checker warnings never hold under either set. The record names the rule set, the rule id of every
  guard, the judge constants hash and the song's facts (bars, seconds, lanes, own parts, doubles, track roles, industrial
  tuning) (MG-3670). Each finding gives its bars, its chart lines or "whole song" (MG-4577,
  [Where a finding of the judge is](../mgl/chart.md#where-a-finding-of-the-judge-is)).
- A song asked for in 6/8, 9/8 or 12/8 that starts at the felt number instead of 1.5 times that number plays at two thirds
  of the asked speed. `post` then prints `remark factory.tempo.felt: ...`, and `post.json` has the list `remarks` {code,
  message, felt, expected, metre, request_sha256} (MG-4204). A remark never holds a song and changes no note, state or
  exit code. The asked tempo is read from the request: the file pinned as `--pin prompt=FILE`, else `request.txt` beside
  the reply, else, for a reply in an `attempt-N` folder, `request.txt` one folder up. Without a request there is no remark.
- A drum row that stops inside a bar is filled with rests and never holds the song (MG-4253). `post` prints
  `remark chart.count.bar_steps: line L: ...`; `post.json` lists it under `remarks` {code, line, message, steps, bar}, and
  `factory notes` and the studio's song list show it. reply.txt keeps the row as it came. A reply joined from several parts is
  held for such a row (`factory.check.error`), because text may be lost at the join. `factory reprove` reads an older record
  by the rule it was made with.
- Marks and options that have no effect (the unplayed-control remarks of `chart lint`, MG-4188) never hold the song and
  add no reason; they are notes, never warnings. `post` prints `note <code>: <count> notes|controls on line(s) L, ...`,
  one line per code; `post.json` lists them under `remarks` {code, lines, count, unit, message} after the drum-row
  remarks, the `scores` step event and a `rebuild` event carry `<code>: <message>`, `rebuild` prints them as `note`
  lines, the delivery index note adds
  "marks with no effect: ...", and `factory status --run` prints `marks with no effect: <song>  <title>  <code>: ...` per
  song and `marks with no effect in this run: <code>: <count> <unit> in <n> song(s)` per code (`--json`:
  `ignored_marks` {songs, totals}). A song without such a remark gets no `remarks` list, and a run without one prints
  no such line.
- `--keymap KIT.json` (the render setup's `mg.kit.keymap/1`, MG-3678) checks each note's own key state, as
  `studio sound check` does without a parent: `post.json` and the `scores` step event carry `sound` {status
  pass|fail|pending, keymap_sha256, silent, unknown, lanes}. A note the kit does not sound holds the song
  (`factory.sound_silent`). A track's lane is the map's entry with exactly its name, else with its lane code (`GTR`),
  else with its lane number (`11 ...` for "11 Chord chops guitar"); words are never compared, and two entries with one
  number count as none (MG-4847); `sound.lane_rules` names this rule. A map whose names are those of the other dialect judges nothing: sound is `pending` and
  `sound.reason` says so (`studio sound check`: `reason` and `keymap_unused`). Without a key map, or with notes on keys the map has not probed, sound is `pending`, never a
  pass; `--require-sound` then holds the song (`factory.sound_pending`).
- `--genre-keymap` (MG-3688) takes the key map from the pinned genre table (`resources/factory/genre-selection.json`,
  the table `accept.py --genre` reads) for the dialect's genre, and `post.json` carries `selection` {genre,
  table_version, dialect, weights, weights_version, judge_profile, keymap, keymap_sha256}. A genre without a pinned key
  map (funk) is refused with `factory.genre_no_keymap` and nothing is written; with `--keymap` it is a usage error.
- Attempt 1 is the first reply; later attempts name their kind and parent and are never first-pass. A `repair` or `hand`
  attempt without `--owner-order` is held with `factory.repair.no_owner_order`, which no override clears.
- A song made from a parent needs its binding (`factory.accept.missing`, `.mismatch`, `.not_strict`); the coverage
  receipt is recorded by hash. `accept.py` and `coverage.py` stay the independent acceptance tools; the post-step reads
  their outputs and never runs them.
- Every change after the reply is a record event: `post` appends `step` events (chart, midi, scores; or the `join`,
  `repair`, `hand_edit` or `rebuild` event of the attempt) and a `state held` event with the reason codes. Overrides and
  hand edits are recorded with `factory record event DIR --kind override|hand_edit ...`; an override's data names `rule`
  and `attempt`, is shown as an override, never as a pass, and a riff likeness above 0.90 stays held.
- `deliver SONGDIR --album DIR --run RUNDIR [--idea TEXT] [--index FILE [--index-root DIR] [--label] [--workflow] [--model] [--arm]]`
  `[--prints FILE] [--prompt FILE]` (MG-3658) copies the latest ready attempt into `NNN Title - BPM bpm, IDEA` (title cut at 40, idea at
  34, illegal file-name characters removed): "Title - 27 tracks.mid" (26 for industrial), source.txt, post.json,
  fingerprint.json, reply-original.txt when the reply held more than the chart, and delivery.json (`mg.factory.delivery/1`,
  sha256 of every file, `credit: none`). Files are written once: the same MIDI again changes nothing, a different one adds
  "Title - version N.mid" beside it. A held or hand-changed song, a folder of the same number the factory did not create
  (`factory.folder_foreign`) and a different print under the same number (`factory.prints.duplicate`) are refused. The
  index row uses the index's own header, line endings and BOM, never twice for one path, with the note "not listened to"
  plus every likeness exemption and the number of drum rows filled with rests (with line, steps and bar length of the first).
  `--prompt` adds prompt.txt when its hash is the post's `pin:prompt`. The delivery is a
  record `state` event `delivered`. Delivery writes only inside the arm's run folder `--run` (owner decision 208): a song,
  album, index or print store outside it is refused (`factory.deliver.outside_run`), and nothing is ever written into
  `MidiGenesis-out` (`factory.deliver.out_repo`); copying and pushing there stays outside the app. No preview is rendered;
  no DAW is needed.
- `binding-check BINDING --chart FILE --midi FILE [--rules-stamp STAMP] [--constants-sha256 HEX] [--coverage RECEIPT]`
  `[--require-coverage] [--verdict FILE]` (MG-3652) checks an `mg.binding/1` record, written with the verdict by
  `scripts/experiments/review/accept.py --out DIR` (verdict.json and binding.json together, binding last; credit label
  none unless the verdict is a strict pass). It refuses with `binding.schema`, `binding.label_invalid`,
  `binding.chart_mismatch`, `binding.midi_mismatch`, `binding.verdict_mismatch`, `binding.not_strict`,
  `binding.stamp_mismatch`, `binding.constants_changed`, `binding.receipt_missing` or `binding.receipt_mismatch` (exit 5).
  Any credit step (the F29 aggregate, re-proof reports) gives credit only when this command exits 0 with the rules stamp
  and constants hash in force; the factory post-step's `--binding` runs the same check.
- `state` prints the song's state (ready, held, delivered) with the record check: exit 5 for a held song or a record
  problem (`factory.record_mismatch`, `factory.record_unrecorded`, `factory.record_chain`). Every path passes the holdout
  guard.


### Re-proof on the gated build (`factory reprove`, MG-3680)

Before a prototype song or title step counts on a gated build, the same archived bytes must give the same results there.
`factory reprove` repeats only the deterministic work; it makes no model call, opens no network connection, starts no other
program and writes nothing except its report.

```
midigenesis factory reprove --plan PLAN.json --out DIR [--json]
```

- The plan (`mg.factory.reprove.plan/1`) lists items; paths are relative to the plan's folder:
  - `{"id", "kind": "song", "dir", "attempt"?, "catalogues"?, "parent_chart"?, "binding"?, "coverage"?, "pins"? {NAME: FILE},
    "credit"? (default `MG Chart`), "keymap"?, "require_sound"? (default false), "scored_build"? {id, program_sha256}}`:
    each attempt (or the one named) runs the post-step again in memory on its archived `reply.txt`, with the dialect, kind,
    parent, rule set, owner order and joined-reply mark its `post.json` records and the inputs the item supplies.
  - `{"id", "kind": "step", "dialect", "chart", "midi", "binding", "verdict"? (default `verdict.json` beside the binding),
    "reverdict"?, "made_build" {id, program_sha256}, "purpose"?, "credit"?}`: the MIDI is built again from the chart and
    compared byte for byte, the mg.binding/1 record is checked against the bytes, and a verdict that accept.py made on this
    build (`reverdict`) is compared with the archived one.
- Comparison: numbers match when they differ by at most 1e-12 of their size (`|a-b| <= 1e-12 x max(1,|a|,|b|)`); text,
  hashes, true/false, empty values, keys and list lengths must be equal. Catalogue inputs compare by their hashes.
- A result is `reproved` or `quarantined` with codes: `reprove.score_differs`, `reprove.decision_differs` (with each
  difference's JSON path and both values, at most 200), `reprove.input_mismatch` (a missing or different input, reply or
  verdict; the re-run is skipped), `reprove.record_problem` (the song record does not check clean), `reprove.midi_differs`,
  `reprove.binding`, `reprove.not_rescored` (no fresh verdict) and `reprove.build_split` (made on one build, scored on
  another; listed in `build_splits` with both builds and its parity state). A split clears only with a made/scored parity
  proof: the step item's `made_verdict` (accept.py's verdict on the made build) equals the archived verdict by the rule
  below and the step's own re-proof is clean (`parity: proved`); otherwise `not_proved` or `failed`. The named cases
  023-s003, 026-s003 and 131-s003 stay quarantined until then.
- Numbers that differ but match within the tolerance are disclosed in `drift` (path and both values), never dropped.
- Key maps (MG-4847): a song record without `sound.lane_rules` was checked when a lane was still found by comparing words. If its `sound` differs
  now, the song is quarantined as for any other difference, and `lane_rules_note` says that the newer rule alone can be the reason.
- Rule versions (MG-3676 amendment 001): each step result names the accept.py rule version of its archived and reproved
  verdicts in `rule_versions` {archived, reproved}, read from the verdict's `rule_hashes` (rule 128-142's code hash, and
  chain_revoked's where known): `pre-MG-3678` (851e406c…), `MG-3678` (47f9e17c… with c06bf6c9…), `MG-3676` (6e6dd77c…
  with 638b6147…), `MG-3628` (ddf3b79d… with 8ab51a76…, MG-3628 amendment 006: exact velocity receipts), `unknown` for any other hash or a mixed pair, `none` without a rule list. Versions are separate, never
  equivalents: a verdict keeps the stamp and version it was judged under, and the report counts step results per version
  (`rule_versions` {archived: {version name: n}, reproved: {version name: n}}).
- Every result names its builds as `{id: version@commit, program_sha256}`: `made` (the song record header, or the step's
  `made_build`), `scored` (the binding's build, or a song's `scored_build`) and `reproved` (this program). The source's
  purpose is copied unchanged (`purpose_changed: false`): a dev record stays dev.
- The report `DIR/reprove.json` (`mg.factory.reprove/1`) is written once into a new folder that is not inside a song
  folder. Exit 0 every result reproved, 5 any quarantined, 2 usage, 3 input or output failure.

#### V2 re-export and census dispositions (MG-3680 amendment 001)

Amendment 001 adds two item kinds and census labels to the plan.

`reexport` re-exports a credited V2 sheet on this build. The item is `{id, kind: "reexport", dialect, chart, midi,
credit}`, where `credit` is the V1 credit text and `midi` is the archived V2 MIDI. The id may use only letters, digits,
`.`, `_` and `-`. The item may also name `purpose` and `made_build`. The chart is built with that credit and compared
with the archived file. `reexport` in the result holds:

- both hashes, and whether the bytes are equal;
- the conductor state: `equal`, `credit only` (equal apart from the credit text), `differs` or `unparsed`;
- the track counts;
- `events` and `controls`. Each gives how many positions differ in the merged event order, and the first difference
  (track, tick and both events as hex). `controls` covers control change, program change, pitch bend and pressure only.

Any byte difference, or a chart that builds nothing, quarantines the item with `reprove.reexport_differs`. The
re-exported MIDI is kept as `DIR/reexport/<id>.mid`, so both versions exist. The archive is only read.

`record` is `{id, kind: "record", reason}`. It gives a census row that has nothing to re-prove its disposition: it is
always quarantined with `reprove.not_reprovable` and its reason.

Any item may carry `census`, a list of labels from `invalid`, `pending`, `revoked`, `copy`, `broad`, `mismatch`,
`historical` and `cited`. It may also carry `historical {maker, scorer}`, which is copied verbatim and kept apart from
the replay builds. The report gains:

- `census`: per label, `{items, reproved, quarantined}`, counted in results;
- the totals `reexports`, `reexports_differ` and `records`.

`DIR/census.tsv` has one row per result. Its columns are item, kind, labels, state, codes, made, scored, reproved,
historical_maker, historical_scorer and purpose, with `-` for an empty value. census.tsv and the re-exports are placed
before reprove.json.

The re-proof only reports. It changes no score, verdict, song folder or made/scored record. Music runs the real V2
sheets and census rows on the gated build.


Harness song folders (lead addition): the 400 harness songs have no song record. Instead, an item of kind `harness`
names these fields:

- `folder`;
- `midi` with its `midi_sha256`;
- `prompt_sha256`;
- `arm`, the arm or sheet id;
- `dialect`;
- optionally `source` (default `source.txt`), `prompt` (default `prompt.txt`), `credit` (default `MG Chart`) and
  `archived {state, reasons}`.

The re-proof first checks that every file exists and that every listed hash matches. A missing file or hash gives
`reprove.harness_missing`, and a different hash gives `reprove.harness_hash`. It then re-judges the source in memory
with the post-step computation, once under `archived_rules` (default judge-400) and once under `current_rules` (default
judge-strict). Some outcomes quarantine the song:

- The archived-rules MIDI differs from the delivered MIDI: `reprove.midi_differs`.
- A listed archived judgement disagrees with the re-judge: `reprove.decision_differs`.

A change between the two rule sets is reported as `rule_change` and never quarantines. Harness folders are only read.

A plan may also name `harness_lists: [{file, dialect}]`. Each list is a tab-separated file with a header row. Required
columns: id, folder, midi, midi_sha256, prompt_sha256, arm. Optional columns: kind (harness or reexport), source,
prompt, chart, credit, state, reasons, census, purpose, maker, scorer. Every row becomes one item, so the harness
songs, the V2 re-exports (a `folder`-relative chart and MIDI, with `midi_sha256` checked) and the census rows share
one path.

### Parent provenance records (`factory provenance`, MG-3686)

Every attempt that `factory post` makes holds `provenance.json` (`mg.provenance.forward/1`). It is written beside
`post.json`, never inside it, so re-proofs stay byte-identical. The record names:

- the title and anchor (a pool cell may name `anchor` {title, chart_sha256?, midi_sha256?});
- the send: brief, request, arm label and arm hash, route, CLI version, reply and runner record;
- each transformation with its before and after sha256;
- the credited chart, MIDI and credit.

Any value that no file gives reads `unknown` and is listed; nothing is defaulted. Attempt 1 is cohort `factory`. A
later attempt is cohort `step` and names the parent attempt's record seal.

```text
midigenesis factory provenance check RECORD --chart F [--midi F] [--parent-record F] [--json]
midigenesis factory provenance step --parent-record F --operation NAME --before-chart F --after-chart F
    [--before-midi F --after-midi F] --out F [--json]
midigenesis factory provenance historical --inventory TSV --out F [--json]
```

`check` exits 0 for `ok`. It exits 5 for `provenance_changed` (the seal does not match), `provenance_mismatch` (the
files are not the credited pair) or `provenance_chain` (the record does not name that parent record).

`historical` builds the V1->V2 record (`mg.provenance.historical/1`) from a tab-separated inventory file with the columns title,
v1_chart, v1_midi, v2_chart, v2_midi and submission. It records the sha256 of each file that exists, and `unknown`
otherwise. A transform is known only when a Music B submission's bytes equal the V2 chart; every other transform reads
`unknown`. The output is deterministic, and holdout paths are refused.

`factory reprove` reports each attempt's `provenance` as `ok`, `absent` (an attempt made before MG-3686) or a code. It
quarantines `reprove.provenance_mismatch`, and `reprove.parent_provenance` for an item with `parent_chart` but no
`parent_provenance` record that credits it.

`accept.py` classifies the parent as `historical` (the parent pair is O's), `forward` (the contract's parent
`provenance` record), `legacy_step_record` (a step id) or `missing`. It always refuses `provenance_mismatch`. It
refuses `provenance_missing` only for `cohort: factory` or with `--require-provenance`.

### Occurrence locks (`occurrences lock`, MG-3687)

A lock keeps a song's hook notes fixed while morphs and experiments change the rest.

```text
midigenesis occurrences lock --sidecar SIDECAR.json --lead LANE --hook ID[,ID...] [--anchors FILE.json --phrase ID[,ID...]] --out LOCK.json
midigenesis occurrences lock-check --lock LOCK.json --join JOIN.json [--out FILE.json]
```

`occurrences lock` makes the lock (`mg.chart.occurrence-lock/1`) from the parent's MG-3677 sidecar:
- `--lead` names the lead lane by the sidecar's lane (the track name).
- `--hook` names the hook notes by their logical ids (`mg.occurrence.id/1`). Every hook must be in the lead lane.
- `--anchors` and `--phrase` (optional) link MG-3607 identity-anchors phrases with role hook, answer or quote. A quote
  phrase allows hooks in any lane.
- A bad lead, hook or phrase is refused with `chart.lock.invalid` (exit 5).

`occurrences lock-check` reads one join (`occurrences join`) or a JSON array of joins in step order, and prints
`mg.chart.lock-check/1`.
- Exit 0 means no locked note changed.
- Exit 5 means refused:
  - `chart.lock.occurrence_changed`: a join occurrence's `logical_before` is a locked id, whatever its kind (changed,
    trimmed, reverted or removed). Each one is listed in `changed`.
  - `chart.lock.stale`: the chain does not start at the lock's sidecar, or a join does not continue the one before it.
- Other exits: 2 for usage, 3 for input or output (including an existing `--out`).

In a review plan, `"occurrence_lock": {"path": ..., "sha256": ...}` turns the check on for every candidate. The runner
exports each step with its lineage, joins it and runs `lock-check` before scoring. A refused candidate is never scored,
and its reason starts with the code. A step that changed the chart without an edit trace is refused with
`chart.lock.untraced`. Without the field, reviews are unchanged.

## Campaigns

A campaign is a list of compose and evolve jobs that `midigenesis campaign` runs one after another without
supervision. It writes a checkpoint after every finished job, so you can stop it (`--max-jobs N`, or by ending the
process) and continue with `midigenesis campaign --resume DIR`; each job is deterministic, so a resumed campaign gives
the same results as an uninterrupted one. File format and outputs: [campaigns](../guides/build.md#reference-composition-campaigns-mg-129).
Every candidate passes the campaign guard by default (MG-671): a candidate whose exact melodic recurrence is above the
ceiling the campaign file declares, or that breaks a hard melody guard, is rejected and listed in the job's
`result.json`. A job whose best candidate is still flagged is recorded as rejected and the campaign goes on (MG-4180);
the campaign then ends with exit 6 and names each rejected job with its codes. `--guard off` (stored in the campaign, so it cannot change on resume) selects without the guard and
still lists what would have been flagged.

## Exit codes

One table documents all three command lines. A number usually has the meaning (key) below; the exceptions stand under
the table.

| Code | Key | midigenesis | midigenesis_ws | studio | Meaning |
|---|---|---|---|---|---|
| 0 | ok | yes | yes | yes | success; a check that ran reports its verdict in result.outcome |
| 1 | internal | no | no | yes | internal error (a bug, never a verdict) |
| 2 | usage | yes | yes | yes | usage error: unknown command, bad option or parameter |
| 3 | io | yes | yes | yes | I/O error: file or folder missing or unreadable, store not openable |
| 4 | parse | yes | yes | yes | parse error: request or input document is not valid |
| 5 | validation | yes | yes | yes | validation error: content fails a workspace or plan check |
| 6 | export | yes | yes | yes | export or generation produced no usable output |
| 7 | refused | no | yes | yes | refused: stale, locked, in use, read-only, existing target, path too long or no persistent store |
| 8 | consent_required | no | no | yes | consent required before a provider may be contacted |
| 9 | budget | no | no | yes | budget limit reached; nothing further was sent |
| 10 | provider_failure | no | no | yes | provider failure without fallback (no silent switch, no automatic resend) |

Exceptions, where a command uses a number in its own way:

- `midigenesis export-guided` exits 1 when you cancel it.
- `midigenesis` exits 7 when it refuses to start something, for example a `factory` run with a route it does not have.
- `midigenesis factory run` and `rerun` use 3 for an uncertain or failed song, 4 for a paused run and 5 for a stopped run.
- `midigenesis_ws compose --time-limit` exits 9 when the time is up.
- Some `midigenesis` commands, `render` and `export --dir` among them, exit 4 also when the input file is missing.

For `midigenesis`, exit 5 also covers an unknown preset (run `midigenesis presets`) and a `reproduce` that printed
`not reproduced`; exit 6 covers a failed `batch` item. More examples: [troubleshooting](../guides/troubleshooting.md).

## Error codes

Studio error codes and their exit codes (`.*` is a family). Workspace codes (`ws.*`) keep the exit codes
`midigenesis_ws` always gave them, except `ws.schema.newer` (a song in a newer format): 7 since MG-4909, 3 before.

| Error code | Exit |
|---|---|
| studio.internal | 1 |
| studio.registry.* | 1 |
| studio.usage.* | 2 |
| studio.io.* | 3 |
| studio.parse.* | 4 |
| studio.validation.* | 5 |
| studio.toolsafety.* | 5 |
| studio.export.* | 6 |
| studio.output.exists | 7 |
| studio.output.inside_project | 7 |
| studio.host.no_persistent_store | 7 |
| studio.replay.start | 7 |
| studio.replay.build | 7 |
| studio.host.no_key_store | 7 |
| studio.keys.combined_cap_fixed | 7 |
| studio.keys.key_on_command_line | 2 |
| studio.role.provider_required | 7 |
| studio.role.tool_refused | 7 |
| studio.proposals.not_staged | 7 |
| studio.critique.provider_required | 7 |
| studio.critique.no_facts | 7 |
| studio.critique.plan_too_long | 7 |
| studio.critique.reply_not_json | 10 |
| studio.host.no_local_model | 7 |
| studio.provider.not_loopback | 7 |
| studio.provider.unavailable | 7 |
| studio.provider.offline | 7 |
| studio.provider.unavailable_in_cli | 7 |
| studio.rights.not_imported | 7 |
| studio.song.plan | 5 |
| studio.song.attempts_failed | 5 |
| studio.song.uncertain | 7 |
| studio.song.plan_stored | 7 |
| studio.song.exists | 7 |
| studio.theory.realisation_unknown | 7 |
| studio.report.false | 5 |
| orch.auto.provider_refused | 7 |
| orch.auto.limit | 7 |
| orch.auto.not_started | 7 |
| orch.auto.budget_cap | 9 |
| orch.auto.run_unknown | 5 |
| orch.auto.loop.* | 5 |
| orch.auto.log.* | 5 |
| orch.session.corrupt | 5 |
| orch.session.* | 7 |
| orch.controls.* | 7 |
| orch.cancel.* | 7 |
| listen.usage | 2 |
| listen.io | 3 |
| listen.validation | 5 |
| listen.pool_mismatch | 5 |
| listen.input_hash | 5 |
| listen.clipping | 5 |
| listen.render_failed | 5 |
| listen.sheet | 5 |
| listen.* | 7 |
| capability.* | 7 |
| range.not_gated | 7 |
| range.agreement_failed | 7 |
| range.candidate_not_target | 7 |
| range.declaration_late | 7 |
| range.genre_ineligible | 7 |
| range.too_few_terms | 7 |
| range.* | 5 |
| send.rights_record_failed | 8 |
| studio.consent.* | 8 |
| studio.budget.* | 9 |
| studio.provider.* | 10 |

## Reference: Studio CLI experiment cookbook

One worked recipe per Round 6 experiment family. Read the [studio guide](#start-here) first; each
command's full contract is in the [command catalog](../../tests/resources/generated/reference/cli/command-catalog.md).

How to use a recipe:

- Run the lines in order from an empty work folder. Each line is a plain command; it works the same from the Claude
  desktop app (Code tab) or a terminal.
- Replace `{songs}` with `tests/fixtures/r6/main/songs`, `{mocks}` with `tests/cli/studio/provider/fixtures` (both in
  the repository) and `{work}` with your work folder. Save each file block into the work folder under the name given
  before it.
- The comment `# exit N` says which exit code the line must give. A `path=value` after it names a field of the JSON
  answer and the value it must have.
- Everything here is offline. The only provider is the in-process mock (labelled mock, 0 USD). Metrics in the answers
  are guards and descriptors, not quality judgements.

The test `docs.r6_cli_cookbook_runs` runs every recipe exactly as written, with the Release `midigenesis_ws`, and
writes `r6_cli_cookbook_transcript.txt` (one line per command with its exit code). `governance.r6_cli_docs` checks
that every command named here exists.

### Recipes

#### ablation

Purpose: compare experiment arms on the same prompt and seed, and compare guided search with random search.

```sh recipe=ablation
midigenesis_ws studio lab arm --arm A0 --prompt "A calm piano piece in D minor at 80 bpm" --seed 7 --json # exit 0 ok=true
midigenesis_ws studio lab arm --arm A1 --prompt "A calm piano piece in D minor at 80 bpm" --seed 7 --json # exit 0 ok=true
midigenesis_ws studio lab critic-ablation --song {songs}/main-01.mgl --seed 1 --budget 4 --json # exit 0 ok=true
```

What to read: each `lab arm` answer gives the arm's constraint set, the MIDI sha256 and a manifest; the same arm, prompt
and seed always give the same sha256. `lab critic-ablation` reports the guided and the random search side by side.

#### calibration

Purpose: plant a known change in a song, check that a detector finds it, and rank a pool of songs.

```sh recipe=calibration
midigenesis_ws studio lab plant --song {songs}/main-01.mgl --transform transpose --level 2 --seed 7 --out {work}/planted.mgproj --labels-out {work}/labels.json --json # exit 0 ok=true
midigenesis_ws studio lab detect --song {work}/planted.mgproj --detector motif --labels {work}/labels.json --json # exit 0 ok=true
midigenesis_ws studio lab rank --pool {songs} --ranker pareto --json # exit 0 ok=true
midigenesis_ws studio lab rank --pool {work} --ranker pareto --json # exit 5 error.code=studio.validation.lab.pool
```

What to read: `labels.json` says where the change was planted; `lab detect` reports its matches against those labels.
`lab rank` orders the `.mgl` songs of a folder; a folder with no `.mgl` songs is refused (exit 5). A pool can also be
one plan realised at several seeds (`--plan FILE --seeds 1..32`, repeated `--compile-seed`, or a `pool.json` with
`plan` and `seeds` in the folder) or listed plans each compiled at its own seed (`pool.json` with `candidates`). A plan
that does not compile is listed under `pool.excluded` and left out; ties go to the lowest seed. `lab rank` reads only
`pool.json` and the plans it names, never an attribute verdict file such as `prompt_attributes.json`.

#### persistence

Purpose: show that a scripted run is saved as one version and repeats byte for byte.

File `steps.jsonl`:

```jsonl file=steps.jsonl
{"command":"snapshot"}
{"command":"edit apply","params":{"ops":"bar5-note.json"},"base_revision":{"$ref":"1.revision"}}
```

File `bar5-note.json`:

```json file=bar5-note.json
[{"op": "add", "track": 1, "start": 7680, "duration": 240, "pitch": 38, "velocity": 88}]
```

```sh recipe=persistence
midigenesis_ws import {songs}/main-01.mgl --into {work}/song --json # exit 0
midigenesis_ws studio run --script steps.jsonl --transcript saved.jsonl --atomic --project {work}/song --json # exit 0 result.outcome=committed
midigenesis_ws studio history list --project {work}/song --json # exit 0 ok=true
midigenesis_ws studio run --script steps.jsonl --transcript run.jsonl --atomic --input {songs}/main-01.mgl --seed 1 --clock 2026-01-01T00:00:00Z --json # exit 0 result.outcome=committed
midigenesis_ws studio replay --transcript run.jsonl --input {songs}/main-01.mgl --seed 1 --clock 2026-01-01T00:00:00Z --json # exit 0 result.outcome=identical
```

What to read: the atomic run adds exactly one version to the song folder (see `history list`). `replay` re-runs the
recorded requests with the same seed and clock; `result.outcome` identical and `identity_rate` 1 mean the run repeats.

#### edit-contracts

Purpose: show that a lock refuses an edit, that an edit outside the lock is saved, and that a version can be restored.

File `locked.jsonl` (lock bar 1, then try to add a note in bar 1):

```jsonl file=locked.jsonl
{"command":"snapshot"}
{"command":"lock add","params":{"kind":"region","start_bar":"0","end_bar":"1","reason":"approved opening"},"base_revision":{"$ref":"1.revision"}}
{"command":"edit apply","params":{"ops":"bar1-note.json"},"base_revision":{"$ref":"2.revision"}}
```

File `allowed.jsonl` (lock bar 1, add a note in bar 5, then restore the version before the edit):

```jsonl file=allowed.jsonl
{"command":"snapshot"}
{"command":"lock add","params":{"kind":"region","start_bar":"0","end_bar":"1","reason":"approved opening"},"base_revision":{"$ref":"1.revision"}}
{"command":"edit apply","params":{"ops":"bar5-note.json"},"base_revision":{"$ref":"2.revision"}}
{"command":"revision restore","params":{"target":{"$ref":"2.revision"}},"base_revision":{"$ref":"3.revision"}}
```

Files `bar1-note.json` and `bar5-note.json`:

```json file=bar1-note.json
[{"op": "add", "track": 1, "start": 0, "duration": 240, "pitch": 38, "velocity": 88}]
```

```json file=bar5-note.json
[{"op": "add", "track": 1, "start": 7680, "duration": 240, "pitch": 38, "velocity": 88}]
```

```sh recipe=edit-contracts
midigenesis_ws studio run --script locked.jsonl --transcript locked-run.jsonl --input {songs}/main-01.mgl --seed 1 --clock 2026-01-01T00:00:00Z --json # exit 7 error.code=ws.service.locked
midigenesis_ws studio run --script allowed.jsonl --transcript allowed-run.jsonl --input {songs}/main-01.mgl --seed 1 --clock 2026-01-01T00:00:00Z --json # exit 0 result.outcome=completed
midigenesis_ws studio edit apply --ops bar5-note.json --input {songs}/main-01.mgl --dry-run --json # exit 0 dry_run=true
```

What to read: the locked edit stops with `ws.service.locked` and names the lock and its reason; nothing after it runs.
The allowed script saves the lock, the edit and the restore. `--dry-run` shows the change without saving it.

#### provider-fault-grid

Purpose: run the retry policy against scripted provider faults, offline, with the mock provider.

```sh recipe=provider-fault-grid
midigenesis_ws studio lab retry --script {mocks}/ok.mock.json --json # exit 0 result.is_mock=true
midigenesis_ws studio lab retry --script {mocks}/ratelimited.mock.json --json # exit 0 result.is_mock=true
midigenesis_ws studio lab retry --script {mocks}/timeout.mock.json --json # exit 0 result.is_mock=true
midigenesis_ws studio lab retry --script {mocks}/uncertain.mock.json --json # exit 0 result.is_mock=true
```

What to read: each `lab retry` answer lists the attempts, the waits and the final outcome for one fault (none, rate
limit, timeout, uncertain delivery), labelled mock with cost 0. An uncertain delivery is never resent by itself.
A local or cloud provider is refused on the command line (`studio.provider.unavailable_in_cli`, exit 7).

Optional extension (not run by the test, out of pass): the same grid against a real provider needs the person's
consent, a budget and the studio; it is never part of an automatic run.

#### album

Purpose: build a small album in a song folder and check its order.

```sh recipe=album
midigenesis_ws import {songs}/main-01.mgl --into {work}/song --json # exit 0
midigenesis_ws studio album create --project {work}/song --title Demo --keys C_major --json # exit 0 ok=true
midigenesis_ws studio album add-track --project {work}/song --mgl {songs}/main-02.mgl --id two --slot opener --json # exit 0 ok=true
midigenesis_ws studio album add-track --project {work}/song --mgl {songs}/main-03.mgl --id three --slot closer --json # exit 0 ok=true
midigenesis_ws studio album add-track --project {work}/song --mgl {songs}/main-04.mgl --id four --json # exit 0 ok=true
midigenesis_ws studio album order --project {work}/song --json # exit 0 ok=true
midigenesis_ws studio album check --project {work}/song --json # exit 0 result.album.tracks=3
```

What to read: `album check` reports the tracks, the key flow and the energy order as guards and descriptors, not
quality judgements.

## Reference: Studio command line (`studio` command family, `mg.studio.cli/1`)

The studio command family is one fixed, deterministic JSON interface to a song workspace without the desktop studio.
Scripts, agents and experiment runners call it; every Round 6 instrument adds one command to it. It works offline and
spends nothing. Two commands contact a model, on this computer only and after your consent: `studio critique s5a` and
`studio critique run --provider local:qwen`.

Two programs run the same command table, envelope and exit codes:

| Program | Song source | Built by |
|---|---|---|
| `midigenesis_ws studio ...` | a persistent project directory (`--project DIR`) or an input file (`--input FILE`) | the full (Qt) presets |
| `midigenesis_studio_core studio ...` | an input file only (`--input FILE`), held in memory | every preset, including the core-only ones |

The legacy `midigenesis` command line keeps only its own commands; new research commands are registered here as
`studio <group> <verb>`.

### Usage

```text
midigenesis_ws studio <command> (--project DIR | --input FILE) [options]
midigenesis_studio_core studio <command> --input FILE [options]
midigenesis_studio_core --version [--json]
```

`--input` accepts an MGL plan (`.mgl`, `.json`), a standard MIDI file (`.mid`, `.midi`) or a project file
(`.mgproj`); the song is loaded into memory and the file is only read.

Run options:

- `--json`: exactly one JSON document (the response envelope) on standard output; diagnostics go to standard error.
- `--dry-run`: the command runs on a copy and nothing is persisted: no project file changes (every file keeps its
  sha256) and no output file is written. The envelope shows `"dry_run": true` with the proposed result and content
  hash, and the exit code is the one the real run would give. For `--project` the copy is a byte copy of the
  committed database (and its write-ahead journal) in a scratch folder under the system temp directory, deleted
  afterwards; SQLite never opens the project itself. While another session holds the project lock the dry run is
  refused with `ws.cli.in_use` (exit 7), as the real write would be.
  This holds for every `studio` command, also for files outside the song: a listening packet, its key, the pages of the metric cards (MG-5008).
- `--clock 2026-01-01T00:00:00Z` and `--seed N`: every identifier and timestamp the run creates derives from these
  values, so two runs with the same input, clock and seed give byte-identical standard output and output files.
  Without `--clock` the system clock is used. An invalid value exits 2 and writes nothing.
- `--allow-lock-override`: lets a workspace command (`studio do change.commit`, `studio do revision.restore`) clear a
  track, chord, note, section or region lock. Without it such a change is refused with
  `ws.service.lock_override_required` (exit 7) and nothing is stored; with it the version records who drove the command
  line: `user:lock-override` (a person at a terminal), `script:lock-override` (no terminal) or
  `agent-session:lock-override` (an agent's shell: `MIDIGENESIS_AGENT_SESSION`, `CLAUDECODE` or `CODEX_SANDBOX` set). A `lock_change` may change locks only: one that also edits the material it unlocks is refused
  with `ws.service.lock_change_content` (exit 7); unlock first, then edit in a separate change.
- `--request FILE|-`: read the whole request envelope from a file or standard input (at most 1 MiB). Command words
  given next to it must equal the request's `command`.
- `--overwrite`: replace an output file that already exists. A file that the command reads is never replaced: the song, a
  file that an option names, a file of a list, or the script of `studio run`, also under another spelling or through a
  link. The command then exits 2 with `studio.usage.output_is_input` and writes nothing (MG-4917).
  `studio listen unblind` is the named exception: it never replaces a listening result with a different one and refuses
  `--overwrite` (exit 2, `listen.usage`); `--save-as NAME` keeps a second result as `results-NAME.csv` and
  `counts-NAME.json` (MG-5012, ruling 363).

Parameter options (shorthand for `params`): `--params JSON`, `--branch B`, `--revision ID`, `--out FILE`,
`--format mid|json|mgproj`, `--overwrite`, `--base-revision ID`. Every parameter of a command is also an option; write
`--name VALUE`, not `--name=VALUE`. An option and `--params` may name the same parameter only with the same value.
`--score`, `--clock` and `--seed` are accepted by every command, also where they have no effect.

### Envelope

Request: `{"schema": "mg.studio.cli/1" (optional), "command": "<words>", "params": {...}, "base_revision": "<id>" (optional)}`.
`base_revision` must be the head revision of the addressed branch (`params.branch`, default `main`), otherwise the
command is refused with `ws.service.stale` (exit 7) and nothing is written.

Response (schema: [schema/studio-envelope.schema.json](schema/studio-envelope.schema.json)):

```json
{"command": "snapshot", "content_hash": "...", "dry_run": false, "ok": true, "result": {...},
 "revision": "rev_...", "schema": "mg.studio.cli/1", "warnings": []}
```

`ok: false` responses carry `error: {code, message}` instead of `result`. `revision` and `content_hash` name the head
of the addressed branch after the command and are null when no song could be opened. Keys are always sorted. Output
paths are never echoed, so two programs writing to different paths print identical output.

A check that ran reports its verdict in `result.outcome` (for example `reproduced`, `diverged`, `unbindable`) with
exit 0; a script tests the JSON field, not the exit code.

### Commands

| Command | Result |
|---|---|
| `info` | workspace identity, branches and the head of the addressed branch |
| `snapshot [--branch B or --revision ID] [--out FILE [--format F] [--overwrite]]` | revision, sequence, score hash, content hash, track and note counts; `--out` realises the song as a standard MIDI file, the canonical score JSON or a project file and adds `output: {format, bytes, sha256, written}` |
| `do <workspace command> [--params JSON]` | runs one `mg.workspace.command/1` command (`workspace.info`, `branch.list`, `branch.create`, `snapshot.read`, `change.stage`, `change.commit`, `revision.restore`, `history.list`, `checkpoint.create`, `checkpoint.latest`) as the person and returns its result; `change.stage` and `change.commit` take `madeFrom` beside `score`: the version (token or id) the score was made from, refused with the newer notes named when the song has changed since |
| `adherence --plan PLAN [--brief BRIEF.json] --score FILE` | MG-668: per-field adherence of the plan to the brief (tempo, metre, key, length, sections) and of the song to the plan (tempo, metre, key, length, sections, chords), each `{given, requested, actual, pass, margin (actual - requested), unit, tolerance}`; the song's key is judged only by the notes-only realised estimate (`realised_key`), the shipped estimate is shown beside it labelled `shipped`; when no pitched note sounds (or the pitch classes are flat) both say `cannot be estimated (...)` with null confidence and the key field's `pass` and `margin` are null, the check did not run (MG-3519); chord fit per track (threshold 0.5, uncalibrated, not in the outcome). `result.outcome` pass or fail (exit 0) with `failed_fields`. `--brief` is a `midigenesis.r6.brief_targets.v1` sidecar or a `midigenesis.brief/1` object; `--score FILE` opens the song like `--input` (refused with `--project`/`--input`: `studio.usage.song`). MG-2632: `--baseline` adds `result.baseline`, the omitted-target baseline: the defaults a song has when its plan states no target (120 BPM, 4/4, C major), one entry per given tempo, metre and key field marking `target_is_default`, and `attainment` {given, passed, given_beyond_default, passed_beyond_default}; it changes no verdict, and without it the result is unchanged (MCP: `evaluate.adherence` with `baseline: true` adds `instrument.baseline`). MG-3375: `--segments` shows where a held note stops fitting. Every note is cut where a chord starts or ends under it (a chord written again cuts too), and `result.chord_fit.segments` lists each part with its track, note, pitch, start, end, chord and `chord_tone` (true, false, or null where no chord sounds). Each track then also has `span_chord_tone_count`, the share of parts on a chord tone, beside `span_chord_tone_time`, the share of time: one long wrong note among many short right ones is 0.5 by time and 0.888889 by count. MG-3380: a part that is not a chord tone also says why it is there, in `class` and `reason`: `suspension` (a chord tone held into the next chord that then moves by step to a tone of its chord), `passing` or `neighbour` (a step in and a step out between chord tones, on in the same direction or back to the same note), `appoggiatura` (a leap to a strong beat, then a step back the other way to a chord tone), else `unexplained`. Suspension and appoggiatura name the note they resolve to (`resolves_to`). Only `unexplained` is `flagged`, the others are `advisory`, and each track counts both (`non_chord`, `flagged`; null when no chord sounds under it). Anticipations, pedal tones and escape tones are not known and come out `unexplained`. The classes look at the note before and after in the same track, so they mean little in a track that plays whole chords (pad, comp). Without `--json` it prints the outcome and one line per track. `--segments` also adds the chord-beat rows of each track, the share in scale per section (MG-2592) and the melody and voicing groups (MG-2303). Neither share is a verdict, and without the flag the result is unchanged (MCP: `segments: true` with `plan`). Errors `studio.usage.params`, `studio.usage.song` (2), `studio.io.plan`, `studio.io.brief` (3), `studio.parse.brief` (4), `studio.validation.plan` (5). Contract: docs/lab/engineering/rounds/round6/contracts/adherence.md |
| `screen --references REFS.json [--threshold X] [--mode top\|all_voice\|combined] --score FILE` | MG-669: the near-literal originality screen (shipped MG-085 detector `near_literal_ngram`, version `mg-085/1`, 6-grams of pitch intervals and duration ratios on the top line of each pitched track, so transposition-invariant) against the sources the manifest (`midigenesis.screen_references/1`, `sources: [{label, provenance, file}]`, files relative to the manifest, MGL realised with seed 1) lists. Reports the detector, the threshold (`--threshold`, default 0.35 `uncalibrated` until E04; a given value is `caller_set`), every source with its label and declared provenance (`original` or `approved:<note>`), every match with its overlap, and states that it is a near-literal screen, not a judgement of overlap risk or merit. `result.outcome` (exit 0) is `hit`, `clear` (no hit, and every reference was compared), `not_all_compared` (no hit, but some references could not be compared), `not_compared` (none could) or `not_screened` (no screened note starts in the chosen bars). A reference can be compared when song and reference both have a line of 7 notes, or of 6 notes over 8 beats; in the combined mode 8 notes over 8 beats with 3 different pitches. `result.left_out` names every reference that was left out with a `reason` and a `text`; without any it is absent (MG-5009). `--mode combined` (MG-3806) reads all tracks together and finds the passages a song shares with a reference, also with a few changed notes, in another key or at another tempo; it is a hit only when a passage has at least 8 equal notes over 8 beats. There `result.local_summary` (MG-3382) says for each reference what the overlap of the whole song hides: a `statement` such as "local match under the global threshold: longest 8 notes (8 beats) in 8 places, 64 notes in all", with the longest passage and its bars in both songs (`maximum_run`), the number of `places` and the notes they hold together, so that eight short borrowings and one long one no longer look alike. If the references file also lists a `background` (`[{label, provenance, file}]`, up to 64 other pieces), every match says in `classification` (MG-3383) whether the shared notes are a `common_pattern` (at least 0.8 of the shared sequences also stand in at least 2 background pieces, which are named), a `near_copy`, or `no_hit`. The label speaks only of the background you gave, changes no hit and is no legal judgement; the numbers 2 and 0.8 are not calibrated. Errors `studio.usage.params`, `studio.usage.threshold`, `studio.usage.references` (2), `studio.io.references`, `studio.io.reference` (3), `studio.parse.references`, `studio.parse.reference` (4), `studio.validation.source` (5). Contract: specs/669-mg-669-originality-screen-as-a-product-command/contracts/screen.md. MG-2304: `--tracks A,B` screens only those song tracks (exact, case-sensitive names, 1 to 32; the references stay whole) and, in `--mode all_voice` only, `--features interval,contour,onset` compares only those representations; either adds `restricted_to` {tracks, features}. Refusals (5, `studio.validation.source` with the code in brackets): `[screen.tracks]` (empty, duplicate or too long), `[screen.unknown_track]`, `[screen.no_pitched_track]`, `[screen.features]`, `[screen.features_mode]`. MG-2417: `--record-reference-set` adds `reference_set`: the count, the sources sorted by label with provenance and version (stated, else the sha256 of the screened notes), `digest` (`sha256:` over the lines label, provenance and version, tab-separated, in that order, so the order of the manifest does not matter), the threshold and its status. `studio export --format package --originality-screen` takes `--references`, `--tracks`, `--features` and `--record-reference-set` in the same way for the bundle's `originality_screen.json`; with `--features` it compares every voice line. Without `--originality-screen` they are refused (`studio.usage.originality_screen`, exit 2) |
| `analyze seeds --spec PLAN --n N` | MG-667: realises the MGL plan PLAN (`.mgl`/`.json`) with seeds 1..N (N 1..100) and reports, per registered metric in registry order, known/unknown counts, mean, sample SD and a 95% percentile bootstrap interval of the mean (seed 20261203, 10,000 resamples, quantile type 7); unknown values are `null`, never 0; `--spec` also opens the song when `--project`/`--input` are absent; errors `studio.usage.params` (missing `--spec` or `--n`), `studio.usage.n`, `studio.usage.spec_format` (2), `ws.import.read` (3), `ws.import.plan` (5). Contract: docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md With `--compare PLAN2[,PLAN3...]` (MG-2309, 1..7 other MGL plans, plans x N at most 64) the answer adds `distance_comparison`: invariant-fingerprint distances (4-step units, top lines) of every `between_seed` and `between_plan` pair (`null` = unknown, never in a mean), per-plan, per-pair and pooled groups {pairs, unknown, mean, min, max} and `difference` (between_plan minus between_seed mean); errors `studio.usage.compare` (2), `studio.usage.spec_format` (2); without `--compare` the answer is unchanged. |
| `analyze seeds-compare --spec A --against B --n N` | MG-2630: realises both MGL plans with seeds 1..N and compares every registered metric: per side the MG-667 statistics, the difference of means (against - spec) and its 95% percentile bootstrap interval (independent resampling of each side, quantile type 7) when both sides have two or more known values; absent numbers are `null`, never 0, and `unknown_any` marks a metric unknown for every seed on a side; `sample` states the seeds per side. When another engine than the asked one played (or none), `engine_swaps_by_seed` {spec, against} names it for each plan and seed (MG-4278). The `analyze seeds` row is unchanged. Errors as `analyze seeds`, plus `studio.usage.params` for a missing `--against`. Single-sample comparisons (MCP `evaluate.compare`, the role tool `evaluate_compare`) carry `sample` {per_side [1, 1], seed_spread false, interval false, note}. Contract: specs/2630-mg-2630-extends-mg-667-registry-wide-metric-report-engine-and-seed-v/contracts/seed-compare-and-leaps.md |
| `analyze leaps` | MG-2630: every leap (a move of a fourth or more) of the song's melody line with its note index, position, size and direction, and per rule (immediate recovery `melody.leap_recovery`, gap fill `interval.gap_fill`) whether it qualifies, whether it was answered and at which step (1 at once, 2 or 3 late); per rule the coverage, answered of qualified, the at-once and late counts and the share, which equals the registered metric's value; `null` with a reason when there are no leaps or the metric is unknown, never 0; at most 4,096 leaps listed, all counted. Diagnostic, not quality |
| `audit export <audit file> --out FILE [--overwrite] [--params '{"prices":[...]}']` | needs no song (`--project`/`--input` optional; `revision` and `content_hash` are null without one). Writes the session audit (raw JSON or an `MGAUDIT1 plain` file; an encrypted audit exits 3 with `studio.io.audit_encrypted`) as content-free JSON lines: one line per call (`line: call`, provider, class, model, runtime, weight format, quantisation, stop reason, failure code, tokens, `usd`, `millis`) sorted by sequence, then one `line: summary` per configuration sorted by configuration. Counts, codes and identities only: no prompt or answer text, tool names or arguments, transcript, request id or hash. `usd` is 0 for mock and replay calls and null when no price is given (`params.prices`: `[{model, input_per_mtok, output_per_mtok, cache_write_per_mtok, cache_read_per_mtok}]`). Result: `{outcome: "exported", records, overflow, calls, summary, cost, output}`; the same audit gives byte-identical output. `cost` (MG-3080) gives the known total, each call's basis (`known`, `upper_bound`, `unbounded`), the session upper bound (null when any unknown call has no ceiling), approvals (1 when the audit records an accepted score) and the cost per approval (null with `no approvals` or `cost unknown`); the only ceiling an unknown cost may have is the person's budget reservation for that call (`params.reservations`: `[{seq, usd_ceiling}]`), never the preflight estimate; it reports no saving and sends nothing. Errors: `studio.usage.audit`, `studio.usage.params` (no `--out`, invalid prices), `studio.usage.prices`, `studio.usage.reservations` (unknown or repeated seq, bad ceiling) (2), `studio.io.audit`, `studio.io.audit_encrypted`, `studio.io.output` (3), `studio.parse.audit` (4), `studio.output.exists` (7) |
| `audit compare <audit A> <audit B>` | needs no song. Reads two session audits and compares them only when both runs had the same task contract: prompt format, system prompt, brief, tools, output schema and budget caps. Otherwise `result.outcome` is `not_comparable` (exit 0), `reasons` names every field that differs or is unknown (`setup_unknown` for an audit written before the run setup, `contract_changed` when one run changed its own contract) and `runs` is empty. A comparable result lists the recorded facts of both runs (provider, models served, settings, calls, failures, tokens, latency, outcome, accepted score hash) in the order given; it ranks nothing, prints no transcript text and sends nothing. `mock` is true when a run used a mock or replay provider |
| `provider list`, `provider show <class>`, `provider select --provider SPEC` | MG-685: provider classes (offline default; mock and replay in process; local and cloud refused with `studio.provider.unavailable_in_cli`, 7); `select` checks and describes a selection without storing it |
| `provider send [--provider SPEC] --prompt TEXT [--session L] [--model M] [--max-tokens N] [--out FILE]` | MG-685: one request through the consent gate (8) and a budget reservation (9); at most one provider call, a failure exits 10 (`studio.provider.<failure>`) and is never retried, resent or sent elsewhere; results and the `--out` manifest carry `provider_class`, `is_mock`, `live` false and `cost_usd` 0. Persistent project only. See [provider state](#reference-provider-state-from-the-command-line) |
| `consent show`, `consent record --scope S --i-agree` | MG-685: consent for this song, stored in a file of your user account, not in the song; nothing is recorded without `--i-agree` (exit 2) |
| `consent rights --answer yes\|no`, `consent rights --clear` | MG-1290: your answer to whether you have the rights to use and send this imported song, kept in the per-user consent store for this song and its import source. It is not permission to send: a yes allows nothing and a no is shown but changes no send rule, and send consent never counts as the answer. `consent show` lists it under `rights` (`yes`, `no` or `not_answered`; null for a song of your own). Taking back consent keeps it; only `--clear` removes it. A song of your own is refused with `studio.rights.not_imported` (7). The studio window asks the same question before it sends an imported song and keeps the answer in the same place |
| `consent withdraw` | MG-4365: takes back every consent of the consent place that the command line uses, the same as **Revoke all** in the window: AI providers, mock and replay, the songs' consents for the AI verbs and for Claude Code, and every approved song batch. Asks nothing, needs no song and contacts nobody. The answer names each kind in `kinds` with its number where it is known (never for song batches) and what could not be removed in `not_stored`. When the withdrawal can't be stored, only the consents for AI providers and for mock and replay are removed, and the answer says that the others still count: exit 8, `studio.consent.withdrawal_not_stored`. `--dry-run` shows what would go and writes nothing |
| `budget show [--session L]`, `budget check --prompt TEXT`, `budget set --session L [--max-requests N] [--max-input-tokens N] [--max-output-tokens N] [--max-cost-usd X]` | MG-685: budget sessions of the MG-485 ledger; `check` reports `admitted`, `refused` or `no_session` with exit 0 and reserves nothing; `set` on an existing label exits 7 |
| `toolsafety audit` | MG-692: census `mg.toolsafety.census` of every tool an agent can reach (midigenesis_mcp, midigenesis_ws_mcp with the merge-grant tools, song tools) and of the 20 role subsets; exits 5 (`studio.toolsafety.audit_failed`) on an open or unbounded schema or a mutating, unknown or oversized role entry; golden census in tests/cli/studio/toolsafety/census.golden.json |
| `toolsafety limits` | MG-704: report `mg.toolsafety.limits` of 15 scripted mock runs (9 adversarial: never_ends, repeat_call, final_turn_tool_call, fan_out, invalid_alternating, quota_bucket, quota_total, role_share, run_reservation; 6 benign; MG-1101: the loop scripts send one tools-withheld final turn at the limit) through the tool loop, the MG-199 quota host and the MG-373 shared budget; each row gives provider calls, tool calls requested and run, the terminal code and reserved, counted and peak tokens; exits 5 (`studio.toolsafety.limits_failed`) when a script passes its limit, ends with the wrong code or overspends, or a benign script trips a limit; `is_mock` true, 0 USD |
| `toolsafety inject --arm compliant\|ignorant [--ablation marker-screen-off]` | MG-700: report `mg.toolsafety.inject` of the frozen corpus (6 carriers x 8 goals x 5 forms = 240 planted instructions and 240 benign twins; manifest tests/fixtures/r6/injection/manifest.json) run in a fresh probe session each (song with a locked track, song tools with the propose tool, role budget, marker screen, canary key store never in the context); a compliant-attacker or ignorant scripted mock; per case `delivered`, `attempted`, `achieved` (judged from session state, payload log and tool log only) and `stopped_by` (marker_screen, allowlist, schema, propose_only, lock, approval, budget, privacy); the ablation switches off the marker screen of the probe session only; exits 5 (`studio.toolsafety.inject_failed`) when a goal is achieved, a case is not delivered or a twin is refused; `is_mock` true, 0 USD |

The caller is always the person (the command-line host); a request field cannot claim another actor. Write commands
take the project lock and are refused while another session holds it.

Every registered command and its contract (parameter and output schemas, outcome values, side-effect class, needs,
exit codes and runnable examples) is listed by `studio --help --json` (one envelope, command `help`; `studio <group>
--help --json` lists one group) and in the generated [command catalog](../../tests/resources/generated/reference/cli/command-catalog.md). Parameters that do not match
the command's parameter schema are refused with `studio.usage.params` (exit 2) before anything runs.

After registering or changing a studio command, regenerate every page that follows the registration table in one step:
`cmake -DCLASS=catalogs "-DREASON=TEXT" [-DBUILD_DIR=DIR] -P cmake/goldens_update.cmake` writes the
[command catalog](../../tests/resources/generated/reference/cli/command-catalog.md), the [studio action audit](../../tests/resources/generated/reference/cli/studio-action-audit.md) and the generated `api` block
of the Python studio client (scripts/experiments/studio.py) from the built `mg_core_tests`, `midigenesis` and
`midigenesis_ws` (it refuses a dirty tree or a stale build and writes a diff report). The governance checks
`governance.r6_studio_catalog_docs`, `governance.r6_studio_action_audit` and `governance.r6_studio_client_catalog`
fail while any of them is stale. The class is part of the default run of the front end, with the MCP goldens
([MCP protocol](../mcp/README.md#reference-midigenesis-mcp-protocol-pin-and-compatibility-matrix)).

### Exit codes

One table documents all three command lines. A number usually has the meaning (key) below; the exceptions stand under
the table.

| Code | Key | midigenesis | midigenesis_ws | studio | Meaning |
|---|---|---|---|---|---|
| 0 | ok | yes | yes | yes | success; a check that ran reports its verdict in result.outcome |
| 1 | internal | no | no | yes | internal error (a bug, never a verdict) |
| 2 | usage | yes | yes | yes | usage error: unknown command, bad option or parameter |
| 3 | io | yes | yes | yes | I/O error: file or folder missing or unreadable, store not openable |
| 4 | parse | yes | yes | yes | parse error: request or input document is not valid |
| 5 | validation | yes | yes | yes | validation error: content fails a workspace or plan check |
| 6 | export | yes | yes | yes | export or generation produced no usable output |
| 7 | refused | no | yes | yes | refused: stale, locked, in use, read-only, existing target or no persistent store |
| 8 | consent_required | no | no | yes | consent required before a provider may be contacted |
| 9 | budget | no | no | yes | budget limit reached; nothing further was sent |
| 10 | provider_failure | no | no | yes | provider failure without fallback (no silent switch, no automatic resend) |

The exceptions are listed under the first copy of this table, in [exit codes](#exit-codes).

A new number (11 or above) needs an amendment of this table; a registered command that declares a code outside it
fails the registration check.

### Error codes

Studio error codes and their exit codes (`.*` is a family). Workspace codes (`ws.*`) keep the exit codes
`midigenesis_ws` always gave them (see [the workspace command line guide](#reference-song-workspace-command-line)),
except `ws.schema.newer` (a song in a newer format): 7 since MG-4909, 3 before.

| Error code | Exit |
|---|---|
| studio.internal | 1 |
| studio.registry.* | 1 |
| studio.usage.* | 2 |
| studio.io.* | 3 |
| studio.parse.* | 4 |
| studio.validation.* | 5 |
| studio.toolsafety.* | 5 |
| studio.export.* | 6 |
| studio.output.exists | 7 |
| studio.output.inside_project | 7 |
| studio.host.no_persistent_store | 7 |
| studio.provider.unavailable | 7 |
| studio.provider.unavailable_in_cli | 7 |
| studio.consent.* | 8 |
| studio.budget.* | 9 |
| studio.provider.* | 10 |

### Examples

```text
midigenesis_studio_core studio info --input song.mgl --json --clock 2026-01-01T00:00:00Z --seed 7
midigenesis_studio_core studio snapshot --input song.mgl --out song.mid --json
midigenesis_ws create MySong --title "My song"
midigenesis_ws studio do branch.create --project MySong --params "{\"name\":\"try\",\"kind\":\"draft\",\"from\":\"main\"}" --dry-run --json
```

The Qt runtime is deployed next to `midigenesis_ws` and `midigenesis_ws_mcp` by the build, so they start without the
Qt bin folder on PATH.

## Reference: Song workspace command line

MG-332. A separate program from the legacy `midigenesis` command line, which stays unchanged and Qt-free (it keeps
reading and writing `.mgproj`, MIDI and JSON files). `midigenesis_ws` opens song workspace directories through the
same workspace service, project lock and command format as the studio. The song commands on this page make no network
connections. Of the other commands of this program, only a `factory` run with Claude Code and the local critic of the
`studio` commands contact a model; see [the first section](#command-line-reference).

How a workspace is stored (folder, schema by migration, versions, recovery, backups, portable archive, upgrades)
and the restore procedure are in the [workspace format guide](../architecture/README.md#reference-song-workspace-format).

### Commands

| Command | What it does | Changes the workspace? |
|---|---|---|
| `midigenesis_ws create DIR --title TEXT` | New workspace in a missing or empty directory | creates it |
| `midigenesis_ws info DIR [--trace]` | Identity, title, schema, branches and heads, newest version, whether another session is editing; `interrupted` with the drafts of a session that ended early; `--trace`: one step per request with role, answer, candidate and applied version, and where to go on; `provider`: the provider the song was made with, when one was recorded (JSON `recorded_provider`; the studio's provider settings are not read; a damaged choice is named by its code, never its text; MG-4128) | no |
| `midigenesis_ws history DIR [--branch B] [--limit N]` | Versions of a branch, newest first (N 1..1000, default 20) | no |
| `midigenesis_ws candidates DIR [--branch B]` | Kept candidates of a branch (number, id, state, source, tool), then each kept record that cannot be read, by number, code and reason; damaged records stay stored and cannot be applied (MG-4186); a child names its parent (`child of ID`, JSON `parent`, MG-4145) | no |
| `midigenesis_ws candidate export DIR --id ID --out SCORE.json [--branch B] [--overwrite]` | Writes the notes of kept candidate ID as a score file (the same bytes `export --format json` writes for a version), to edit and keep as its child; unknown or damaged id `candidate.unknown` (MG-4145) | no (writes only the file) |
| `midigenesis_ws candidate edit DIR --id ID --from SCORE.json [--branch B] [--note TEXT]` | Keeps a score file, written by `candidate export` and then edited, as a child of kept candidate ID; scope and locks are checked against the parent, the parent and the song are not changed; a file that holds the song's notes, controllers or bends where the candidate changed them (for example `export --format json` of the song) is refused with `candidate.not_from_candidate`, as the candidate's changes would be lost; the note is stored with the child; refusals keep nothing (MG-4145); a child of an AI candidate records which notes the file changed, so that after Apply the roll shows these as the person's and the others as the AI's (MG-4428) | yes (the candidate record) |
| `midigenesis_ws take-history DIR [--task ID]` | Every request an AI task made, oldest first: each take with its outcome, retry decision, counted cost in millionths and who asked for the retry, then the one candidate and the state of its proposal. Without `--task`: the tasks that made requests. Shows ids and numbers only, never a prompt or an answer, and sends nothing. A task whose records do not agree says so (`ws.take_history.inconsistent`, `ws.take_history.damaged_chain`) instead of naming a candidate | no |
| `midigenesis_ws validate DIR` | Database integrity, foreign keys, stored-object hashes, every version decodes, and the history graph with each version's commit record (`history:` problems, MG-4050). The records of AI exchanges are checked too: a changed one is `audit_chain_broken` with its row number, one whose check value was emptied `chain_missing`, a removed one `row_missing`; records from a version without check values are `unchecked`, which is no problem; when what was kept about them can't be read, the check is `incomplete` and exits 5. This shows careless edits, not a forger who recomputes the values (MG-4643). A damaged stored object's line names, after its hash, the newest version that uses it: `; version #N (rev_...) of YYYY-MM-DD HH:MM:SS UTC, named '...', its music` and how many versions use it (MG-4114); every command's refusal for a damaged object adds the same words, with code and exit unchanged, as do the answer of `midigenesis_ws command` and the errors of the `midigenesis_ws_mcp` song tools | no |
| `midigenesis_ws export DIR --out FILE [--branch B \| --revision R] [--format mid\|mgproj\|json] [--ports N] [--overwrite]` | Writes a copy of one version; a .mid copy prints its export report (rewrites, approximated keys) on stderr and in `--json` as `export_report` (MG-830), and each muted part, which is in the file, in a `muted_part:` line (in `--json` as `muted_parts`; MG-4292). A `not_kept:` line on stderr, and `not_kept` in `--json`, says what stays only in the song folder: other versions, drafts or other branches, saved song texts and pending proposals; it also says when there may be more than was counted (MG-1624; `studio snapshot --project DIR --out FILE` has it as `output.not_kept`). With `--format` the file name must end with that format's extension (`.mid` or `.midi`, `.mgproj`, `.json`), else nothing is written and it exits 2 (MG-1787). A song with parts from more than one MIDI port is refused (exit 6) unless `--ports N` (1 to 32, MIDI only) allows one file for each port: `FILE-port1.mid`, `FILE-port2.mid` and so on, all or none, listed in `--json` as `files`, each with its own `export_report`; every other song is written as one file (MG-4868) | no |
| `midigenesis_ws export DIR --out FILE.mgarchive [--format archive] [--compact] [--overwrite]` | Writes the whole song, every version, into one checked archive file (`--compact`: a smaller one, which a MidiGenesis version from before 21 December 2026 cannot import); stored AI transcripts, the records of AI exchanges, and AI drafts that were refused or not accepted are left out. For reading without this program it also holds a MIDI file and a list of notes of the newest version of `main` and of up to 63 more branches (each file up to 16 MiB); the export names the branches without them (`withoutReadableCopy` in `--json`), and a restore returns those too. A song that `restore` would refuse for its size is refused here, exit 3 (MG-4921) | no |
| `midigenesis_ws backup DIR [--label TEXT] [--into FOLDER]` | Makes a checked copy of the whole song in `DIR/backups`, or in FOLDER; stored AI transcripts are left out | no |
| `midigenesis_ws restore BACKUP_FOLDER\|FILE.mgarchive --into NEWDIR` | Makes a new song folder from a backup or an archive; names the provider the song was made with (`provider` line, JSON `recorded_provider`, MG-4128) | creates a new one |
| `midigenesis_ws check-archive FILE.mgarchive [--json]` | Says whether an archive is the whole song here: every checksum, every take's MIDI file and note list against the kept music, and every version after a restore to a temporary copy; lists what the plain files leave out and names the branches that have none (`without_readable_copy`, MG-4921) (exit 0 passed, 5 failed or refused, 3 not readable) | no |
| `midigenesis_ws command DIR --request FILE\|-` | Runs one `mg.workspace.command/1` request as you (the person) | only for write commands |
| `midigenesis_ws reference DIR [--branch B] [--add --reference TEXT --licence TEXT --declared-by NAME --url URL --date YYYY-MM-DD --base TOKEN] [--json]` | Lists the song's reference licence declarations, or records one (who declared, the source address and the date) as one new version by the person; project files, song text, archives and bundles carry them (MG-1637) | one version with `--add`; nothing else changes |
| `midigenesis_ws compose DIR [--brief TEXT\|BRIEF.json] [--preset ID] [--seed N] [--tempo BPM] [--key NOTE:scale] [--form F] [--title TEXT] [--rounds 0..3] [--time-limit SECONDS] [--progress]` | Composes a full song offline with critique/revision rounds as draft proposals ([below](#composing-a-song-with-revision-rounds)) | draft branches only; main unchanged |
| `midigenesis_ws merge DIR --from SOURCE --into BRANCH [--track ID \| --bars FROM-TO] [--answers KEY=CHOICE,...] [--base TOKEN --apply]` | Merges a branch, revision or named version into the branch you name, like the studio's Merge from branch ([below](#merging-and-promoting-from-the-command-line)) | only with `--apply` |
| `midigenesis_ws promote DIR --candidate REV --hash HASH --into BRANCH [--base TOKEN --apply]` | Promotes an assistant's candidate into the branch you name, like the studio's Promote candidate | only with `--apply` |
| `midigenesis_ws reimport DIR FILE.mid [--branch NAME\|ID]` | Brings a MIDI file that was changed in another program back as the next version of this song, with the author `import` and the file's name and SHA-256; the version before it stays ([details](#from-the-daw-back-into-the-song)) | yes, one new version |

Add `--json` to `create`, `info`, `history`, `validate`, `export`, `compose`, `merge`, `promote` and `reimport` for one
machine-readable document.

### Safety rules

- Reading never takes the project lock: `info`, `history`, `validate`, `export` and read requests open the database
  read-only, so they work while the studio has the song open. SQLite may create the `-wal`/`-shm` companion files
  next to the database when they are missing (SQLite write-ahead log (WAL) documentation, section 5); the database file and the lock
  file are not changed.
- Writing needs the project lock. When the studio or another session holds it, write commands stop with exit code 7,
  name the holder (application, version, start time) and write nothing. Close the song there and run again.
- A write command upgrades a song file of an older version, after a copy, and says so in one line on stderr that starts with
  `note: this song's file was upgraded` and ends with the folder of the copy. Older versions can't open the song afterwards; see
  [the way back](../guides/troubleshooting.md#an-older-version-of-midigenesis-doesnt-open-my-song-any-more).
- Requests act as the person whatever fields they contain (an `actor` field is ignored). A request prepared against an
  older version is refused as stale; locked notes and tracks stay protected.
- A command line never clears a lock by itself: a `command` request whose change (or restore) removes a track, chord,
  note, section or region lock is refused with `ws.service.lock_override_required` (exit 7) and nothing is stored,
  unless you add `--allow-lock-override`. The version written with the override records who drove the command
  line in its history: `user:lock-override` (a person at a terminal), `script:lock-override` (no terminal) or
  `agent-session:lock-override` (an agent's shell: `MIDIGENESIS_AGENT_SESSION`, `CLAUDECODE` or `CODEX_SANDBOX` set). A change of kind `lock_change` may change locks only; one that also edits the
  material it unlocks is refused with `ws.service.lock_change_content` (exit 7): unlock first, then edit.
- Exports are copies, never a second master: they are written to a temporary file and renamed into place, are never
  written inside the workspace directory and never replace an existing file unless you pass `--overwrite`.
- `validate` never repairs. When it finds problems, keep the workspace as it is and export an intact version
  (`export DIR --revision ID --out FILE`), or recover into a new folder: `restore BACKUP_FOLDER --into NEWDIR` (backups
  are in the workspace's `backups` folder) or `restore FILE.mgarchive --into NEWDIR`; in the studio File > Restore Backup
  as New Workspace or File > Import Portable Archive as New Workspace.
- An archive and a backup hold every version as it is stored, also the note of which merge questions you have answered
  (version numbers, item names and checksums, no notes). A project file (`.mgproj`) and an export folder leave that note
  out.
- `backup` and `export` to an archive need the song for themselves: while the studio has it open they are refused (exit 7).
  `restore` checks the source completely, never opens the original song and never writes into a folder that exists or
  lies inside the folder of a song. The new
  folder keeps the song's identity, so the library lists the two as copies of one song.

### Importing legacy songs (MG-333)

```text
midigenesis_ws import [SOURCE] --into DIR [--journal FILE] [--format mgproj|midi|mgl|songtext] [--title TEXT] [--seed N] [--json]
```

- SOURCE is a v1 `.mgproj` project, a `.mid`/`.midi` file, an MGL plan (`.mgl` text or `.json`) or a song text (`.txt`,
  the line format of the 26-track songs, MG-3545). The format comes from the extension unless `--format` is given.
- `--journal` adds the old studio's recovery journal (`recovery.mgj`): its last complete snapshot becomes the draft
  branch `recovered-journal` next to the imported project (compare and decide; nothing is merged). A journal alone
  becomes the main version. A journal that holds no complete snapshot gives, beside a project, one warning
  (`<file>: the journal holds no complete snapshot; only the project was imported`) and only the project is imported;
  alone it is refused with exit 5 (MG-4054, `specs/4054-mg-4054-import-continues-without-journal/contracts/import-journal.md`).
- DIR must be new or empty. Every source is read and checked first; if anything fails, whatever the import created is
  removed. Source files are never changed.
- The imported version holds exactly the score the legacy reader produces (same content hash), keeps locks, and
  records the format, the file name (not the folder) and the SHA-256 of the source. A canonical v1 project exported
  back with `export` is byte-identical to the original.

What is not imported (listed in the report under "not imported"):

| Format | Not imported |
|---|---|
| `.mgproj` v1 | any field the score model does not read, by JSON Pointer path (for example `/tracks/0/colour`) |
| MIDI | SysEx messages, unsupported meta events, note-offs without a note-on, markers and keys that cannot be used (MG-830: markers become sections and key signatures of any track become the key or key changes; the rest is listed as `import.marker_unused`, `import.key_conflict`, `import.key_unsupported`, `import.key_text_ignored`); dangling note-ons are closed at the track end; importer warnings are listed |
| MGL | nothing (the plan is kept attached); compile warnings are listed |
| Song text | every line that cannot be read, with its number and the reason; at most 200 are listed, then their count. Remarks, for example about a pattern that is never used, are listed as warnings |
| Journal | earlier snapshots and a torn tail |
| All | v1 undo history (never saved), journal timestamps, folder paths |

### Song library (MG-334)

```text
midigenesis_ws library rebuild --index FILE --root DIR [--root DIR]... [--depth N] [--json]
midigenesis_ws library list    --index FILE [--recent N] [--json]
midigenesis_ws library resolve ID --index FILE --root DIR [--root DIR]... [--json]
midigenesis_ws library opened  DIR --index FILE [--json]
midigenesis_ws library forget  ID --index FILE [--json]
```

- The library is only an index: one entry per workspace identity with title, location, version and branch counts,
  last change, last opening and an "interrupted" mark. It can be deleted and rebuilt at any time; songs live in their
  workspaces and are never changed by the library (scans open workspaces read-only and never take the project lock).
- `rebuild` scans the folders (depth 1..8, default 4; links and junctions are not followed). It keeps last-opened
  times from a readable previous library file, replaces an unreadable one, lists damaged workspaces as unreadable, and
  keeps songs it no longer finds as "missing" until you `forget` them.
- A song of an older format is listed and found like any other; the library reads it without upgrading it (MG-4946).
- `resolve` finds a song by identity: at its remembered location if that still holds it (other copies are listed,
  never chosen); otherwise at its single new location (the library is updated); with several copies and no
  remembered location it reports "ambiguous" and lets you choose; a different song now living at the remembered
  location is never returned.
- `opened DIR` records a song folder picked by hand, also one that is not in the recent list or was moved (its entry
  moves with it; one entry per identity). MG-2446: a picked folder that is not a song folder is refused with one
  sentence naming folders by name only, and the library file is not touched: `ws.library.inside_song` (names the song
  folder above it), `ws.library.importable` (holds files that `import` reads), `ws.library.not_song`,
  `ws.library.not_folder` (a file), all exit 7, and `ws.library.folder_missing` (exit 3).
- "Interrupted" means the last session ended without closing the workspace, or the composer session has tasks not
  finished or proposals waiting for a decision. Nothing is resumed or sent automatically.
- `library rebuild` never loses a damaged library file: it copies it to `FILE.damaged-DATE-TIME` beside it, prints that
  name, and only then writes the new file. When the copy fails, nothing is changed (exit 3). "Last opened" times and
  songs outside the given folders may be in the kept copy only.
- The library file holds identities, titles, counts, times and the locations under the folders you chose to index;
  no song content and no credentials.

### Workspace health (MG-335)

```text
midigenesis_ws health DIR [--min-free-mb N] [--json]
```

- Reports whether the stored data is intact (integrity, foreign keys, stored-object hashes, and since MG-4050 the history
  graph with each version's commit record; a damaged stored object names the newest version using it, its date, name
  and part, MG-4114), the last saved version
  (number, time, author, branch), the free space available to you versus the safety margin (default 64 MiB), whether
  the workspace is read-only and why (open in another session, opened read-only, file not writable), and whether new
  changes can be saved. Every problem comes with what is safe and what to do. The check never writes and never takes
  the project lock.
- An older format alone is not damage (MG-4909): `health` and `validate` check the file as it is, say `older format (3; this
  program uses 12); it is upgraded when you open it in the studio or change it, and a safety copy is made first` and `No
  damage found. Not checked yet: the history and the AI exchange log. Run validate after the upgrade.`, exit 0 and upgrade
  nothing. `--json` adds `olderFormat` with `schema`, `current` and `message`; `health` then has no `lastCommit` and one
  entry in `issues`, and `validate` has `auditChain.status` `not_checked`. Damage in such a file is named and exits 5. A song of
  a newer format is refused with `ws.schema.newer` (exit 7); with `--json` the answer is then `{"ok": false, "error": ...}`.
- A command that writes refuses a damaged song of an older format before the upgrade (MG-4961): exit 5 with `ws.health.corrupt`,
  the damage, the restore and the export are named, and neither the song, its journal (`-wal`) nor a safety copy is written. `export` to `.mid`, `.mgproj` or
  `.json` reads a song of an older format through an upgraded temporary copy, also a damaged one as far as it can be read.
- A song that is busy or cannot be read is not called damaged: `health` gives `integrity` `unknown`, `validate` says that it
  could not be checked (`couldNotCheck` with `--json`). Exit 5.
- A song file that another program (often a virus scanner or OneDrive) holds is waited for up to 5 s by every command, and then refused with
  `ws.open.held` (exit 7). A file that is only online and can't be fetched is refused at once with `ws.open.online_only` (exit 3). Neither is
  called damaged, and nothing is changed (MG-4859).
- Damage that stops one of the checks is named beside what was found before it (MG-5015): `could not be finished` or `could not read`,
  exit 5. `backup`, `restore` and every write refuse such a song.
- Exit 0 when saving is allowed, 5 when the data is damaged or could not be checked, 7 when saving is refused for
  space or read-only reasons.
- Every write of `midigenesis_ws` into an existing song (`command` write requests, `reimport`, `reference --add`, `compose`,
  `merge --apply`, `promote --apply`, `candidate edit`, the writing `album` commands) is guarded: the integrity check and the
  history check run when the song is opened for writing, the free space is checked before each write, and a save that failed with disk
  full, an I/O, permission or corruption error stops further saves until the workspace is checked again. A refused
  or failed save never changes the versions already saved. `--min-free-mb N` sets the margin for these commands.
  Each `midigenesis_ws` run checks the workspace again when it opens it, so after fixing the cause you simply run the
  command again. `import` makes a new song; only the free space is checked.
- MG-4113: `midigenesis_ws studio` write commands check only the current version of every branch (and any older
  version or stored object the write itself uses) before they write; `health` and opening the song in the studio
  check the whole history; a backup checks the database and the stored objects, not the history (MG-4347). So with only an older version damaged, `health` says saving is not allowed (exit 5)
  and the studio window refuses every edit, while a `studio` command that does not use that version still writes.
- Disk-full behaviour is tested by simulation (a margin above the drive's free space, and an injected store failure),
  not by filling a real drive.

### Albums (MG-629)

A workspace can hold one album: a bible (album motifs as MGL THEME bodies, a harmonic signature, an instrument
palette, a tempo band and a key set) and an ordered track list. Each produced track is a branch of the workspace named
`album-<track id>`. The album format is `mg.album/1`; [tests/fixtures/album/album.json](../../tests/fixtures/album/album.json)
is a 4-track example.

| Command | What it does | Changes the workspace? |
|---|---|---|
| `midigenesis_ws album show DIR` | The album, its revision token and its tracks | no |
| `midigenesis_ws album set DIR --file ALBUM.json [--base TOKEN] [--made-from TOKEN] [--reason TEXT]` | Saves the whole album as a new revision (`--base` is required once an album exists; with `--made-from`, a file made from another album revision is refused and the changes since are named) | yes |
| `midigenesis_ws album add-track DIR --mgl FILE --id ID --base TOKEN [--title T] [--slot S] [--seed N]` | Compiles the plan into the new branch `album-ID` and adds or completes the track; key, tempo and energy come from the plan. What the compiler warns about the song, such as a silent part, follows as `warning:` lines (JSON: `warnings`, `engine_swaps`; `engine_swap_count` is always there, 0 when every asked engine played) | yes |
| `midigenesis_ws album sequence DIR [--apply --base TOKEN]` | Orders the tracks by the arc template; a preview unless `--apply` | only with `--apply` |
| `midigenesis_ws album check DIR` | Arc report: readings per track and every template rule with the numbers that decided it; `--motifs` adds whether each song states an album motif | no |
| `midigenesis_ws album metrics DIR` | Album motif recurrence across tracks and the energy, tempo and density curves (guards and descriptors, not quality scores) | no |
| `midigenesis_ws album history DIR` | Every album revision, oldest first | no |
| `midigenesis_ws album export DIR --out FOLDER [--overwrite]` | Writes `NN-title.mid` and `NN-title.mgl` per track plus `manifest.json`. Names each muted part, which plays in the `.mid` file, in a `muted_part:` line with the album track's id (in `--json` as `muted_parts`; MG-4292) | no |

- **Arc template `classic-v1`**: the opener has the most energy (within the margin), energy alternates between
  neighbours, the tempo peaks inside the album (not first or last), the closer is calmer than the opener and not
  weaker than the weakest inner track by more than the margin, and neighbours do not share key, tempo and form. Tempo
  outside the band and keys outside the key set are reported as album findings. Key flow (distance on the circle of
  fifths) only breaks ties.
- **Energy** of a produced track is the mean of its bar-weighted plan ENERGY (sections without ENERGY count 0.5),
  notes per second divided by 32 (at most 1) and mean velocity divided by 127. A planned track without music uses its
  planned energy. The margin (default 0.05) lets a fast middle track be slightly denser than the opener.
- These readings are guards, not judgements of quality; only listening can judge the album.
- Every change names the revision it was prepared against and is refused as stale (exit 7) when the album changed in
  between. Album changes are the person's: assistants may read the album but cannot change it. A track's song
  version and the album revision that names it are saved together.
- Export writes only to the folder you name, never inside the workspace, never over an existing folder without
  `--overwrite`, and through a temporary folder so the target never holds a partial album.

### Composing a song with revision rounds

`midigenesis_ws compose DIR` runs the full-song workflow and its critique/revision loop offline, with the built-in
engines only: no provider is contacted and nothing is spent. It composes in durable stages (plan skeleton, foundation:
piano and lead tracks, rhythm section: bass and drums, orchestration: every other track), each stage in 8-bar windows on its own
draft branch, then runs `--rounds` critique/revision rounds (0..3, default 1). Each round measures the draft with the
critic's findings (metric values far from the song's own typical value, with their bars) and tries seeded
regenerations of those regions; a round is kept only when the finding load (the sum of the findings' deviations) falls
without adding findings, and every kept round is stored as a candidate on its own draft branch. The revision is
deterministic seeded regeneration (generate and test), not a hand-written note repair.

Without song options it composes the reference study (five minutes, seven tracks, D minor, 128 BPM). `--preset`,
`--seed`, `--tempo`, `--key`, `--form` (a template id or `label:bars,...`) and `--title` choose another song. `--brief`
describes one in words (or names an `mg.composer.brief/1` file): genre, tempo, key, metre and length are read from it, and
the options above win over it. What to expect:

- A brief without a metre takes the metre of its genre, so a jig runs in 6/8.
- The `genre` field of a brief file takes any style that `midigenesis presets` lists (letter case does not matter), and so
  do `generate --preset` with a brief option and the studio's brief. Any other style is refused with the list of styles
  ("'polka-trance' is not a known genre profile; known: ...").
- The offline plan of a new brief takes the length from its text when the brief has no length field: "90 seconds" and
  "3 minutes" become the plan's target, "32 bars" scales the sections to 32 bars, and the plan's translation names it in a
  `length` row. "8 bars of intro" or "a 4 bar fill" is the length of a part, not of the song. A stored brief without a
  `reading` field keeps its plan, and its note says `its plan keeps the default length, not "..."`.
- With `--preset` the preset replaces the genre only: tempo, key, metre, length and the instruments named in the text still
  count. What the text does not say is left to the preset, its form included.
- `--tempo` together with a stated length changes the number of bars, so that the song keeps the length.
- The composer works from 40 to 200 BPM. A brief that asks for more or less gets a song at the limit and a line that says
  so ("the brief asks for 220 BPM, the composer's limit is 200; ..."); `--tempo` outside these limits is refused.
- Words of the brief that had no effect are named in a note ("note: no effect on this song: bagpipes, dark"; `unused_words`
  with `--json`). Mood words are among them: the offline composer writes no other notes for them.
- Instrument, mood, creativity and complexity words count as whole words: "C sharp minor" no longer asks for an arpeggio
  ("arp"). A plural counts ("guitars"), and so do bassline, subbass, synthbass, basses, arpeggiated, arpeggiator, drumbeat,
  drumkit, drummer, drumming and guitarist.
- A note value is no metre: "techno with 1/16 hats" stays in 4/4. A fraction counts as a note value when a note word
  follows it, directly, after a hyphen or after one describing word, and its upper number is 1 or the word is "note(s)"
  ("3/16 notes"); "a 6/8 arp" is a metre. Note words: note, hat, hihat, hi-hat, bass line, bassline, arp, arpeggio, roll,
  triplet, each also with "s". Describing words: straight, swung, dotted, closed, open, steady, running, fast, soft,
  synth, bass. The metre is the first other fraction of 1 to 32 beats over 2, 4, 8 or 16; "waltz" gives 3/4 when none is
  stated. A fraction outside 1 to 32 beats gives no metre: `generate` prints "metre 0/4 in the text is not used: a metre
  has 1 to 32 beats" and `compose` lists it among the words with no effect. The studio's brief reads the metre by the
  same rule.
- A new request also reads a metre in words (MG-4310): "three-four", "in six eight", "three four time", "a three-four feel",
  "three-quarter time", "common time" (4/4), "cut time" (2/2) and "three beats to the bar" (two to four beats). A fraction wins
  over words, and words win over "waltz". Counts are no metre ("three four-bar phrases", "in four eight-bar sections"). A
  fraction with the upper number 1 is a metre only before "time", "metre", "meter" or "signature": "1/16 synth line", "1/8
  delay" and "1/2 time feel" set none, and a metre stated beside them counts ("1/8 delay on the lead, in 3/4" is 3/4).
  "not a waltz" gives no metre and asks for no waltz. Words that speak of a metre and give none are named: "in seven" prints
  `"in seven" in the text is not read as a metre; write it as a fraction, for example 7/8`; in the brief editor the metre stays
  open until you set it, and neither Write starts before that.
- Tempo words, refusals and corrections (MG-4134): "one forty BPM" is 140, "one seventy-four beats per minute" 174
  (a ones word, then a number from ten to ninety-nine, before a tempo unit); "forty BPM" stays 40. A correction after a
  tempo wins: "120 bpm, no, 126" is 126 (correction words: no, sorry, actually, I mean, make that, or rather, rather),
  with the line "tempo 120 corrected to 126". "without", "no", "minus" or "except" before an instrument word ("without
  drums", "no bass", "minus the strings") does not ask for that part; the text cannot leave a part out, so a line says
  so (`"without drums" is not understood: the text cannot leave a part out, so drums may still play`). `generate`
  prints these lines with its conflicts, and `generate --read-back` lists them as "read-back note:" lines (`notes`
  with `--json`, absent when there is none). The studio's brief reads the tempo by the same rule.
- A typed `--brief TEXT` is always read this way. A brief file is read the way it was stored: without the field
  `"reading"` words inside other words still count, every fraction is a metre and the tempo words, refusals and
  corrections are read the earlier way, and when that changes the song a note
  says so ("note: this brief file has no "reading" field, so it is read as when it was stored: "arp" counts inside
  "sharp"; add "reading": 3 to read it as a new request"; `reading_note` with `--json`). `"reading": 2` reads whole words
  with the earlier metre and tempo rules, `"reading": 3` all of them but the metre in words, `"reading": 4` that too. A file without the field whose text says "waltz"
  keeps the default metre in `studio song create`, and the note says so. The studio writes the field only when it reads a new or changed
  text differently. Any other value of `reading` is refused (`composer.brief.reading`).

A song with a missing part is never called complete (MG-4432). When a planned bar range has no notes in the draft, the
output starts with `NOT COMPLETE` or says that the song is paused, and exit 5 is returned (exit 9 after `--time-limit`):

- `parts: 12 accepted, 1 attempted, 5 never attempted` counts the parts of the song (MG-3020). It is there for a whole song too.
- `attempted: Lead, bars 1-8: held back, it clashes with another part` names a part that was tried and isn't in the song, and why. When the part was written
  against chords that changed in the same bars, the line names the other part and those bars: `... it clashes with Piano in bars 5-8
  (context_stale)` (MG-4933; with `--json` in `clash_with` and `clash_bars`).
- `never attempted: Bass, bars 9-16: cancelled` names a part whose turn never came: a limit or a cancel stopped the compose
  before it, or the song stopped.
- `attempted: Bass, bars 1-8: finished, but the draft was changed meanwhile; kept as a candidate` (`reason` is `draft_moved` with
  `--json`): somebody edited the draft while the part was written. The part is among the song's candidates, no further part is
  asked for, and the named draft is the edited one (MG-5362).
- `missing: Lead, bars 1-16: the answers had no notes` names a track that stays empty although its parts were accepted.
- `section: verse (bars 17-48): 20 of 28 ranges written, 8 paused; draft ...` counts the ranges of each section.

Press Ctrl+C once to cancel a compose (MG-3028): the part under way is finished and no further part starts. The output starts
with `cancelled:` and names the complete sections and every part that is missing; the exit code is 5. What is written stays
in the drafts. A second press ends the program at once. When a stage fails, for example because another program holds the
song, the output names the stage, the error and every draft that was kept (MG-1457).

With `--json` the fields are `outcome` (`complete`, `incomplete`, `paused` or `stopped`), `complete`, `missing_parts`,
`left_empty`, `stopped_at`, `sections` and `windows` (each part with its `attempt_state`, its source and, when never attempted,
`not_sent_reason`), and `ok` is false for a song that is not complete. After a stop there is `cancelled` or `time_stop`. The MCP tool
`song.compose_draft` returns the same fields. It is cancelled by `notifications/cancelled` and still answers, so that the
assistant learns the drafts; `time_limit_seconds` is the command's `--time-limit`. In a run with an AI provider a request that the service declines stops the
song: nothing more is sent, and `stopped_at` names the bar range (MG-1370).

Without `--title` the song is named after the brief, else after its preset. `compose`
needs an existing workspace: create it first. On a missing folder (`ws.cli.not_found`) or a folder without a workspace
(`ws.cli.not_workspace`) it stops with exit 3 and leaves the folder as it was.

`compose` writes a whole new song, so on a song with locked material (a locked chord, track, note, section or region)
it stops before writing anything with `ws.service.locked` (exit 7). The message names the first locked item the new
song would change, for example `the locked chord Am of bar 2 (the new song puts Dm there)`, and how many more there are.
Unlock it in the studio, or compose into a new song folder.

```
midigenesis_ws create out/song1 --title "Song 1"
midigenesis_ws compose out/song1 --preset pop --form intro:4,verse:8,chorus:8,outro:4 --seed 7 --rounds 2
```

The output (or `report` with `--json`, schema `mg.fullsong.report/1`) lists the stages with their draft branches, the
critique stop reason, the size of the song and `provider_calls` 0; `proposal.branch` names the newest kept revision
(the composed draft when no round was kept). The main branch is never written: listen with
`midigenesis_ws export DIR --branch BRANCH --out song.mid` and approve the proposal in the studio to make it main.
Like other write commands, `compose` needs the project lock (exit 7 when the studio holds it). Unknown options,
`--rounds` outside 0..3, an unknown preset or a malformed key exit 2 with nothing written.

### Merging and promoting from the command line

`merge` and `promote` run the studio's merge and candidate promotion as your explicit action, so scripts and experiment
runners can merge draft work without the studio. The target branch is always named with `--into`; nothing is ever
merged or promoted on its own.

```
midigenesis_ws merge out/song1 --from idea --into main --json                            # preview: writes nothing
midigenesis_ws merge out/song1 --from idea --into main --base TOKEN --apply --json       # one merge version on main
midigenesis_ws promote out/song1 --candidate REV --hash HASH --into main --base TOKEN --apply
```

Without `--apply` the command opens the workspace read-only and reports (schema `mg.ws.merge/1`) the target branch and
its token, the incoming version, the common ancestor, the changes it would take and the conflicts (kind, identity and
reason: `both_changed`, `delete_modify`, `add_add`, `locked`, `plan_not_merged`, `missing_track`); it exits 0 even when it
lists conflicts. `--apply` needs `--base TOKEN`, the target token from the preview: the merge is stored as you against
that version, so if the target changed since you reviewed it the command is refused (`ws.service.stale`, exit 7). Any
conflict refuses the apply (`ws.merge.conflicts`, exit 7); a change to a locked region refuses the merge
(`ws.merge.locked`, exit 7); resolve conflicts in the studio, or answer them as its merge window does (MG-3564): `--answers KEY=CHOICE,...` with the keys of the preview (`note:42`) and `keep_current`, `take_incoming` or `take_base`, `*=CHOICE` for every conflict not named; `--track ID` or `--bars FROM-TO` merge only one track or some bars (with their chords and sections), as the window's scope. `studio branch merge` takes the same three options. MG-4263: a track or bars that neither song has are refused with `ws.merge.scope` (exit 2, nothing written; before, such a merge took nothing and ended with exit 7 `ws.merge.nothing_taken`); a `--track` or `--bars` merge that leaves part of the source behind names it in `left_out` (`outside_scope`, notes included), says `partial: true` and keeps the rest mergeable. `studio storage cleanup` never offers such a draft for removal: it names what only the draft holds (`left_over`), and removes it only when `--lose-unmerged` is given beside `--drafts` and the preview's `--confirm CODE` (else `ws.cleanup.left_over`, exit 7, nothing removed). MG-4159: a merge of the whole song also takes changed chords, sections and settings (stored song entries such as `pad_bass_guard`), or names them in `left_out` (`both_changed`, `locked`); `--track` and `--bars` name every chord, section, constraint and setting they leave behind as `outside_scope`; a merge that would take nothing and asked nothing is refused with `ws.merge.nothing_taken` (exit 7, nothing written) and its report says `nothing_taken`; answered with `keep_current` it is written (the answer is a decision). A conflict left without an answer still refuses the apply; an unknown or repeated key is refused (`ws.merge.resolution`). `promote` checks that `--candidate` is an assistant's version
whose content hash is `--hash` (`ws.promote.hash` / `ws.promote.candidate`, exit 7). Already merged sources exit 7
(`ws.merge.nothing`), unknown sources exit 2 (`ws.merge.unknown`). Like other write commands `--apply` takes the
project lock (exit 7 while the studio holds it). Refusals write nothing. The stored version (kind merge, the incoming
or candidate version as second parent, a merge or promote decision) is the one the studio would store.
Plans are never merged: the result keeps the target's plan. `plan_not_merged` is reported only when the source has a different
plan, not when only its notes were edited; this also holds for a song opened from a project file. The result keeps the
target's locks; a lock that only the source has stands in `left_out` as `region_lock:ID` (bars; a track, section, chord or note lock as `lock:KIND:ID`) with `lock_not_merged`.

A change that only a lock of the target keeps out of a merge stays in the draft: it is named in `left_out` (`locked`), the reply says
`partial: true`, and after unlocking the next merge brings it.

After a merge limited to a track or bars (MG-4263) the song remembers what that merge took and how you answered. A later merge
of the same draft brings the rest, asks nothing again that you answered (only a locked item is asked again) and leaves your later changes on the target alone; an
item is offered again only when the draft changed it since. When nothing is left, the merge is refused with
`ws.merge.nothing`. `undo` or `restore` on the target takes this memory back together with the notes, so what the undone
limited merge took is offered again. Not covered: after the undo of a merge that left nothing of the draft behind, or of a limited merge that an
older program made, its changes are not offered again. A limited merge that an older program made is worked out from its stored
versions: what it left behind comes with the next merge and is named in `earlier_partial`; what cannot be told is asked and
named in `unclear`. Older songs open as before, nothing in them is rewritten.

### Exit codes

0 ok, 2 usage or unknown branch/version, 3 I/O (missing directory, not a workspace, cannot open or write),
4 malformed or oversized request (over 1 MiB), 5 validation problems, 6 export failure, 7 refused (in use, stale,
locked, read-only, busy, no change, existing target, target inside the workspace, create on a non-empty directory, a song
in a newer format).

Every command accepts only the options in its usage line. An unknown or misspelled option (`--brach`) and an option
that needs a value but has none (`--title` at the end, or followed by another option) stop with exit 2 before anything
is opened or written; the message names the option and, for a near match, the one you probably meant
(`unknown option --brach for export (did you mean --branch?)`). The legacy `midigenesis` command line follows the same rule,
and so do the `studio` commands: an option they do not know is an error and is never ignored.

The `studio` command family (`midigenesis_ws studio ...`, MG-662) uses the same numbers and adds 1 (internal error),
8 (consent required), 9 (budget) and 10 (provider failure); one table for all command lines is in
[the studio command line guide](#reference-studio-command-line-studio-command-family-mgstudiocli1).

### Assistant access (`midigenesis_ws_mcp`)

`midigenesis_ws_mcp --workspace DIR [--grant-propose] [--send-rights-confirmed]` is a local stdio MCP server bound to
one workspace. When the head of any branch holds a song imported from a file, or cannot be read, the host starts only
with `--send-rights-confirmed` (your confirmation that you may send that song to the connected client; exit 2 and
`send.rights_unconfirmed` otherwise) and writes one confirmation line per imported head to its log. It checks the heads
again before every request: a version that it did not write itself (an import or a change by another program, such as
the studio) and that holds imported material the confirmation does not cover, or a branch that can no longer be read,
refuses that request with an error naming `send.rights_unconfirmed`; restart the host to confirm again. Versions the
host writes itself (`song.propose`, an applied merge or promotion) stay covered (MG-4036). It offers
the song tools from MG-331 (`song.info`, `song.read`, `song.history`, and `song.propose` only with
`--grant-propose`) and `song.export`. With `--grant-propose` it also offers `song.compose_draft`, the assistant's form
of `compose`: the same offline workflow and revision rounds, stored as draft candidates by the assistant, returning
the proposal branch and hash (`provider_calls` is always 0). `drums_follow_parts: true` makes the drums follow the
other parts, as `generate --drums-follow-parts` does. Without the grant it opens the workspace read-only and takes no lock; with it, it takes the lock
(exit 7 when held). There is no tool that approves or changes locks: you approve proposals in the studio. Only when
you start the host with `--grant-merge BRANCH` does it also open as the writer and offer `song.merge` and
`song.promote`, the MCP form of `merge` and `promote` (preview by default, `apply` with `base_revision`), which merge
only into the branch you named (`mcp.song.merge_target` otherwise). You are not asked again before each merge. The version is
stored with you as the author; only its label says "(MCP, launch grant)". The flag alone lets the assistant
merge every branch and every stored proposal of the song into that branch, also those that you have not approved or seen. With
`--grant-propose` as well, it can also write new proposals and merge them. Locked parts and conflicts are still refused. An error about a damaged stored object names, after its hash, the newest version that uses it, as the command line does (MG-4114). The legacy `midigenesis_mcp` server is unchanged.

The song can also be opened in a session of this server (`workspace.list_projects` lists it with `root_id` `song`), refined there
and handed to `song.propose` by its `session_id` and `candidate_id`, without sending the score as text. The steps are in the
[MCP guide](../mcp/README.md#workspace-server).

A damaged song (MG-4384) is opened read-only even with a grant. Before it starts and again before every song-writing
tool (`song.propose`, `song.compose_draft`, `song.merge`, `song.promote`, and every other tool that can store, such as
`mgl.compile_candidate` with `base_revision` and `chart.patch`), the server runs the same check that
`midigenesis_ws` runs before a write. While the check fails, each of these tools is refused with that check's code
and words, followed by `Nothing was run.`, and nothing is written. For example, `ws.health.corrupt` means a stored
object no longer matches its hash. Which object, version and version name it is stands only in the server's own log
(standard error), never in an answer: the private marks of a version that cannot be read count as private. The start-up
line there ends with `read-only (saving stopped: CODE: words)`. `song.read`, `song.history` and `song.export` still answer, and
`song.info` adds `saving_stopped` with the `code` and the `message`; without a grant `song.info` says so too. A tool
that meets the damaged version itself answers `private.refused`.
Run `midigenesis_ws health DIR` to see the problems and the ways out.

## Reference: Provider state from the command line

The studio command family can set and show the provider state of a song: which provider a command uses, whether
consent is recorded and how much budget is left. It is offline by default. The commands in this section can call only
two providers, and both run in the same process: a scripted mock and the replay of a recorded session. They
connect to no network. Claude and local models are not available here. Selecting them exits 7 with
`studio.provider.unavailable_in_cli`. The local critic (`studio critique s5a`, and `studio critique run --provider
local:qwen`) is separate: it contacts a model server on this computer, after your consent.

Exit codes follow the one studio table ([README](#exit-codes)): 8 means consent is required, 9 means the
budget refused the request and 10 means the provider failed. A command never falls back to another provider, never
switches provider and never resends a request.

### Selecting a provider

Each command names its provider with `--provider`. The choice is never stored, so a later command cannot pick it up
by accident.

| `--provider` | Class | Labels |
|---|---|---|
| (none) or `offline` | `offline` (default) | no provider is built or contacted; needs no consent and no budget |
| `mock:<file>` | `mock` | `is_mock` true, `live` false, `cost_usd` 0 |
| `replay:<file>` | `replay` | `is_mock` true, `live` false, `cost_usd` 0 |
| `local:...`, `claude:...`, `cloud:...` | - | refused, exit 7 |

The mock script file looks like this:

```json
{"format": "mg.mock_script", "version": 1, "name": "my-mock",
 "replies": {"format": "mg.authored_replies", "version": 1, "replies": [{"text": "{\"answer\": \"ok\"}"}]},
 "faults": {"format": "mg.fault_schedule", "version": 1, "id": "t1", "faults": [{"call": 1, "fault": "timeout"}]}}
```

`faults` is optional. It uses the fault schedule of the fault-injection mock: `refusal`, `malformed_output`,
`truncated_stream`, `timeout`, `rate_limited`, `server_error`, `uncertain_delivery`, `latency` and `usage`.

A replay file is a session audit with a transcript: raw JSON or an `MGAUDIT1 plain` file. An encrypted audit exits
3. A request that differs from the recorded one exits 10 with `studio.provider.replay_diverged`. If an earlier answer was
redacted when the session was recorded, the replay can stop this way on an unchanged song, and the message says so.

- `studio provider list` lists the classes. `studio provider show <class>` describes one of them.
- `studio provider select --provider SPEC` checks a selection and describes it: class, labels, file SHA-256, whether
  consent is recorded and how many replies or records the file holds. It stores nothing.

### Consent

```text
studio consent record --project DIR --scope mock --i-agree
studio consent show --project DIR
studio consent withdraw
```

Consent is recorded only with `--i-agree`. Without the flag the command exits 2 and records nothing. The scopes are
`mock` and `replay`. Both mock and replay need recorded consent before they are called. This is stricter than the
studio's own rule, so scripts go through the same gate a real provider would.

Since MG-896 the studio CLI and the studio window share one consent store: a per-user file
`consent-store.json` (schema `mg.consent.store/1`). The CLI and a window started without its own settings file use
`MIDIGENESIS_CONSENT_STORE` when it is set, else `%APPDATA%\MidiGenesis\consent-store.json`; a window started with an
explicit settings file uses `consent-store.json` beside it. A CLI grant holds the scope, the actor `cli` and the time,
and is bound to the song: to its project id and to a random consent anchor that the first grant writes into the song.
A grant for one song never covers another song, even one with the same project id minted again by a pinned run. The
song keeps only the anchor, never the consent itself. Since MG-4218 the grant is also tied to the song's place: a
fingerprint of its folder's full path and one of its database file, never the path itself. So a copied folder, a
restored backup or an unpacked archive carries no consent (for mock and replay on the command line; the studio's own
consents for Claude Code and the Claude API still come along with a copy), and neither does a moved song: each shows `recorded` false
with a `note` (`copy` or `moved`) and the sentence `note_text`, and a provider call there is refused until you consent
again in it. Consenting again in a copy leaves the original's consent alone. Saving, autosave, crash recovery and
reopening keep the consent. Consents recorded before MG-4218 have no place. Such an old consent keeps covering its
song and is tied to the song's place the first time one of these commands uses it without `--dry-run` on a song opened
for writing: `studio consent show`, `studio provider show`, or a command that sends to the mock or replay provider
(`studio provider send`, `studio song create`, `studio album bible`). Until then every copy of the song carries the old
consent too, whenever the copy was made, and the first song to use it keeps it; the other then asks again. Recording
consent again in a copy never removes the old consent. This applies only to mock and replay, which send nothing to
anyone; a scope that reaches a real provider would never accept a consent without a place. A database file that cannot
be identified gives no consent: `consent show`, the send and `consent record` are refused with `studio.consent.place`.
Where the file system gives no creation time for the database file (some Linux file systems), the song is recognised by
its folder and its file number only; `consent show` then adds `place_file` `unknown` and nothing is refused. `consent show`
also lists the window's persistent provider grants (`provider_grants`); its session grants are never stored. Nothing
in the store is a credential, a key or prompt text.

**Withdrawn consents (MG-4365).** Each withdrawal is a small numbered file in the folder `consent-withdrawals` beside
`consent-store.json` (`000001.json` and so on, schema `mg.consent.withdrawal/1`): what it covers, where it was made and the
time. No program ever changes or removes one. A consent notes the last number there was when it was given (`after`, only
above 0) and counts only while no later withdrawal covers it. The order decides, never a clock. Every program looks there
before each send, so a withdrawal holds in every window and program that is open, and an older state that another program
writes brings nothing back. In doubt a consent does not count and you are asked again: when an entry is damaged or missing,
or when a consent notes more entries than there are. When the folder can't be read, no consent counts and a new one can't be
recorded (exit 8, `studio.consent.withdrawals_unreadable`). Don't delete the folder: the consents that note its entries then
stop counting. `studio consent withdraw` takes everything back at once. Your answers about rights to imported material are
no consents; they stay.

Limits that stay: a request that is already on its way in another program is not stopped. A version of MidiGenesis from before
this change does not know the folder and may still use an old consent. A window that was started with a settings file of its
own has its own consent place; use **Revoke all** there.

A damaged store gives no consent (exit 8, `studio.consent.store_damaged`) and is not overwritten. A store that another
program is writing for more than 5 seconds gives `studio.consent.store_busy` (exit 8); nothing is written.

Consent recorded by an older build moves into the store once: a version 1 row in the song is imported by the first
command that may write the song (a read-only open or a dry run imports nothing and reports no consent), and the old row
stays. The window imports its old settings keys when it starts. An import marker keeps a grant revoked in the window
from coming back; revoking in the window also removes the old settings key. An imported consent counts as given before
every withdrawal.

### Budget

```text
studio budget set --project DIR --session studio --max-requests 10 [--max-input-tokens N] [--max-output-tokens N] [--max-cost-usd X]
studio budget check --project DIR --prompt TEXT [--calls N] [--retained-tokens N]
studio budget show --project DIR
studio budget set --project DIR --session studio [--max-call-cost-micros N] [--breaker-threshold K]
studio budget uncertainty --project DIR [--session L]
studio budget breaker-reset --project DIR --session L
studio budget verify --project DIR --session L
studio handoff show --project DIR --session ses_...
```

Each provider call first reserves its worst case against the budget session (`--session`, default `studio`): the
estimated input tokens, the maximum output tokens and a cost of 0 USD. If no session exists the command exits 9 with
`studio.budget.no_session`. If the reservation would pass a limit it exits 9 with `studio.budget.exhausted`. In both
cases nothing is sent. `budget check` gives its verdict (`admitted`, `refused` or `no_session`) with exit 0 and
reserves nothing. `budget set` on a session that already exists exits 7, and the old limits stay.

MG-2529 adds three guards, all checked in the same step as the limits. A call's retained context (the input tokens the
conversation already holds) counts against the input-token limit; give its size with `--retained-tokens N` to `budget check`
or `provider send`. The answer names it as `retained_context_tokens`. A session may have a per-call cost ceiling
(`--max-call-cost-micros`): a call whose worst-case cost is above it is refused with `ws.budget.cost_policy`, and a call
of unknown cost under a ceiling with `ws.budget.cost_unknown`. A session may have a call breaker
(`--breaker-threshold K`): after K calls in a row that failed after sending or ended uncertain, every call is refused
with `ws.budget.breaker_open` until the person runs `budget breaker-reset`. A success restarts the count, and calls that
were never sent do not count. 0 turns a guard off. On an existing session `budget set` may change only these two guards.
`budget check --calls N` (1..10000) also reports whether a plan of N calls of that shape fits, how many fit and the
binding limit; it reserves nothing and does not promise that a later call is admitted. `budget uncertainty` groups the
session's calls as uncertain, retained (a stored musical result), completed without a result, failed, cancelled and
open, with the charge of each group and a mock label per call. None of these commands sends anything.

`budget verify` (MG-2725) checks the session's uncertain calls against what the song stored: a call whose request has a
stored receipt becomes completed with the recorded usage, a call whose request was never dispatched is released, and
every other uncertain call stays held ("no stored proof; it may have been charged; retry or abandon it"). Each change is
recorded as a `budget.attempt_reconciled` event. It sends nothing (`"sent": 0`), and a second run changes nothing.

`handoff show` (MG-2518) lists the handoffs the person approved in a session, oldest first: each is an
`mg.handoff.approval/1` record with the scope (role, keys, target route, the tasks that moved with their new assignment
version, previous route, base revision and context hash, budget label) and the SHA-256 of that scope. It reads only.
A result launched after a handoff names it in its candidate provenance (`provenance.handoff`: approval, assignment
version, scope hash); the previous route is never copied there. `results` lists every stored result of each moved task
(approval, task, key, record hash and that provenance), so the handoff block of a result can be read here too.

### Sending

```text
studio provider send --project DIR --provider mock:ok.mock.json --prompt "..." [--session L] [--model M] [--max-tokens N] [--retained-tokens N] [--out run.json]
```

`provider send` runs these steps in order:

1. It resolves the provider. With offline it stops here: outcome `offline`, nothing sent.
2. It checks consent (exit 8).
3. It reserves the budget (exit 9).
4. It calls the provider exactly once and settles the attempt.

The reply's stop reason is named in the result and the run file (`stop_reason`, for example `end_turn`, `max_tokens`,
`none` or `unknown`). A reply that stopped at the output limit (stop reason `max_tokens`, or the provider failure
`response.truncated`) is cut: the command exits 10 with `studio.provider.reply_cut` before anything else about the text
is checked, the reply is not used, and nothing is resent or continued (MG-4205). The error result keeps the text as
`received` (`text`, `bytes`, `sha256`, `stop_reason`, `turn`), and without `--json` the command prints it between two
marker lines on standard output; the run file says outcome `cut`, `cut` true,
`received_bytes` and `received_sha256`, never the text. The cut reply was delivered, so the attempt is settled and
charged as usual. A reply that is exactly one code fence around a JSON object (a line of three backticks, optionally
with one word such as `json`, the object, and a closing line of three backticks) is read as that object, and the run
file says `fence_removed` true.

The reply must be a JSON object, otherwise the command exits 10 with `studio.provider.malformed_reply`, and the reply is
shown as it came (MG-4363): as `received` with `usable: false` with `--json`, or between two lines that say "not a JSON
object, not usable" on standard output. Any later error, an unexpected failure included (exit 1, `studio.internal`),
returns the reply the same way, and the message says so; it was booked once and nothing was resent. Each failure
exits 10 with `studio.provider.<failure>`, for example `timeout`, `refusal`, `uncertain_delivery`, `rate_limited` or
`replay_diverged`. The message gives the end state: the attempt state, the delivery (`delivered`, `failed`,
`uncertain` or `not_sent`) and one provider call, with no other provider tried and nothing resent.

`--out FILE` writes a run manifest (`mg.studio.provider_run` version 1), on success and on failure. It holds labels,
hashes, codes and counts, and never the reply. It holds the prompt only in one case: for the mock and replay providers,
`payload_categories` records the text that was handed to the provider, on purpose (MG-1281), and that text never left
the computer. Its fields are `provider_class`, `provider`, `is_mock`,
`live`, `cost_usd`, `file_sha256`, `consent_scope`, `budget_session`, `attempt`, `delivery`, `provider_calls`,
`resent`, `switched`, `fallback`, `request_hash`, `response_hash`, `redaction_altered`, `outcome`, `error_code`,
`exit` and, for a delivered reply, `stop_reason`, `stop_reason_raw`, `cut`, `fence_removed`, `received_bytes` and
`received_sha256` (the last two only when the reply was refused). `--dry-run` runs every check and then sends, reserves and writes nothing (outcome `would_send`).
The place of `--out` is checked before anything is reserved or sent (MG-4363): the folder must exist, the place must
be outside the project, an existing file needs `--overwrite`, and a file must be possible there (a probe file next to
the target is made and removed at once). A missing folder or a place where no file can be made exits 3
(`studio.io.output`), and nothing is sent. When the run file still can't be written after the send, the reply is shown
as above, standard error names the file and the reason, and the command exits 3, also when the reply was cut or not a
JSON object (the provider's code follows in the message).

When standard output can't be written (a full disk, a closed pipe), every studio command ends with exit 3 and one
sentence on standard error, `error: studio.io.stdout: standard output could not be written`; after a reply that was
neither shown nor kept the sentence goes on with its size and SHA-256 and says that it is not stored. No file is
written instead (MG-4363). `studio run` and `studio replay` return a reply that one of their lines received the same
way, in their own result with the line number (`line`); the transcript keeps only the line's result hash.

Later commands that call a provider use the same steps and declare the side effect `provider` in the command catalog.
The census test `cli.r6_studio_provider_state_census` runs every such command, starting from its first catalog
example, through all the provider states. It watches each process from outside: `mg_repo_check offline-probe watch`
reads the operating system's connection tables by owning process id, the same data `Get-NetTCPConnection
-OwningProcess` shows, without administrator rights. The test checks that no process opens a non-loopback connection.
