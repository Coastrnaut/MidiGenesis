# Command-line reference

What this is: the reference for the three MidiGenesis command lines (`midigenesis`, `midigenesis_ws` and the studio
commands).
How to run it: build the Release preset, then run the programs from `build/windows-msvc/Release`; every command below
works offline.

MidiGenesis has three command lines. All of them work offline: they make no network connections and never contact
a model.

| Program | What it is for |
|---|---|
| `midigenesis` | Compose, check, analyse, render and export single songs (`.mid`, `.mgproj`, MGL, JSON files). Qt-free. |
| `midigenesis_ws` | Work with song workspace folders through the same workspace service, project lock and command format as the studio. |
| `studio` command family | One deterministic JSON interface to a song workspace for scripts: `midigenesis_ws studio ...` or `midigenesis_studio_core studio ...`. |

The MCP servers `midigenesis_mcp` and `midigenesis_ws_mcp` are described in the [MCP page](../mcp/README.md).

## `midigenesis` commands

Run `midigenesis` with no arguments (or `midigenesis --help`) for the full usage text. Commands that read a `.mid` file also read a
song text (`.txt`, the line format of `build_song.py`); lines that cannot be read are listed with their number. The commands are:

| Command | What it does |
|---|---|
| `--version [--json]` | Version; `--json` prints the build provenance as one JSON object |
| `generate [--preset ID \| --prompt TEXT] [--seed N] [--tempo BPM] [--key NOTE:scale] [--form F] [--bars N \| --duration SECONDS\|M:SS] [--meter N/D] [--beats dotted] [--instruments A,B] [--mood TEXT] [--constraints "A;B"] [--layers N] [--tuning ID] [--strategy ROLE=ID[,ROLE=ID]] [--strict] [--reuse-theme] [--independent-bass] [--drums-follow-bass] [--drum-rules 1\|2] [--guard-pad-bass [--one-note-riff ROLE[,ROLE]]] --out FILE.mid [--project FILE.mgproj]` | Composes a song. `--prompt` uses the offline rule-based planner. `--bars 48 --meter 3/4` gives a song of exactly 48 bars in 3/4; the sections of the form keep their order and share. `--duration 90` (or `1:30`) takes the nearest whole number of bars at the song's tempo and metre and prints the length it made. With `--beats dotted` a song in 6/8, 9/8 or 12/8 (from `--meter`, the profile or the prompt) has drum, bass, arpeggio and chord patterns that count dotted beats (three eighths); the project file (.mgproj) remembers it for bars made later. A .mid file does not carry the dotted counting, only the .mgproj does. Without it the patterns count every eighth, as before; in any other metre it is refused. `--instruments piano,flute` chooses the parts by whole words (an unknown word is refused with the list of known ones) and prints them with the parts that the profile keeps (its drums, bass, lead and pad). `--mood`, `--constraints`, `--layers` and `--tuning` are fields of a brief that only AI songs use: they are checked, kept in the project file and answered with a `notice:` line, and change no note. Opt-in switches (off by default, stored in the project): `--reuse-theme` restates an earlier section's theme in a later section of the same type and length, re-fitting its strong beats to the new chords; `--independent-bass` keeps each bass section's rhythm with its own chord tones; `--drum-rules 2` asks the drum engines for drum rules 2 (no closed hi-hat under an open one; fewer hits below energy 0.5); 1, the default, is the pattern every stored song was made with. `--drums-follow-bass` (off by default) moves each section's kicks onto the bass onsets on the eighth-note grid (the downbeat kick stays) and prints one `note:` line per changed section with the number of kicks added or removed. `--guard-pad-bass` (off by default) repairs pad and bass lines that hold one pitch too long and prints one `pad_bass_repair:` line per repaired section (section, track, bars, engine, reasons). Engines that hold notes on purpose (drones, pedal points, `ambient_texture`) are left alone, a pad is judged by its whole chord, and `--one-note-riff Bass` keeps an intended one-note part. `--kick-bass` guides each section's bass by its kick (off by default); `--bass-budget N` then keeps at most N bass notes per section and prints a `note:` line for every kick whose bass note was dropped. |
| `additive-compare --groups A+B+C --with D+E+F [--hats-per-unit 1..4] [--bars N] [--out FOLDER]` | Compares one additive drum request (eighth-note unit) under two groupings of the same bar, for example 3+2+2 and 2+2+3 in 7/8: for each role (kick, snare, hats) the stated places, the places read from the notes and whether they agree, the counts read from the notes (kicks, kick accents, snares, hats, hat accents) and the roles that differ. `--hats-per-unit` sets the hats' density apart from the unit. `--out FOLDER` also writes both versions as MIDI files (`additive-3-2-2.mid`, ...) to hear side by side. Exit 0 when every role is as stated, 1 if not, 2 for a malformed option (`--bars 2x`, a word), 3 when a file cannot be written, 5 for bad groupings, bars or hats. |
| `beat-feel FILE.mgproj\|FILE.mid --track NAME [--delay-beats B[,B]] [--delay-ms MS] [--swing R \| --regions A-B:R[,...]] --out FILE.mgproj\|FILE.mid` | One track's feel; every other track stays as it was. `--delay-beats 1 --delay-ms 30` plays the track's downbeats 30 ms late (0..60 ms, converted at the tempo there); `--swing R` (0.5..0.75) moves the off-beat eighths. A note is either delayed or swung, never both. Locked notes, notes that sound in locked bars and notes that would move into them stay, and the command says so ([locks](#locks)). `--regions 1-4:0.6,5-8:0.66` swings bar regions on their own and prints each region as done or not done with the reason (overlaps an earlier region, nothing to swing, bad ratio). Exit 2 for a malformed option or `--swing` with `--regions`, 5 for a refused value or an unknown or locked track. |
| `bass-lag FILE.mgproj\|FILE.mid --bass NAME --drums NAME [--window TICKS]` | How late the bass plays against the kick: each bass note is matched to the latest kick at or before it within the window (default a quarter of the beat). Prints the matched notes and the offsets, and `constant lag: N ticks (M ms)` when the bass is late by the same amount everywhere, else `constant lag: none`. |
| `harmonize FILE.mgproj\|FILE.mid --melody NAME [--grammar pop\|classical\|jazz\|trance\|ambient\|modal] [--name TRACK] [--no-split] --out FILE.mgproj\|FILE.mid` | Writes chords under a melody track, from its first bar to its last only: every chord outside those bars, every locked chord, the chords of locked sections and of chord region locks stay (a chord crossing the range keeps its part outside). Adds a Chords-role track (default `Harmony`) playing the new chords. Each bar (or half bar) gets the grammar chord holding most strong-beat notes; a played note within a 32nd note of a strong beat counts. Prints the bars, the strong-beat share (`none_found` when no note falls on a strong beat), the tolerance, the chords replaced and the progression; notes name an assumed key (a file without a key signature) and tracks still playing the old chords. Refused: an empty or drum melody, a taken name, no free melodic channel, an unknown grammar (exit 5). Key changes are not followed yet. A change that would alter locked material (region locks included) is refused before saving with the shared lock check (`locks.refused`, exit 5, nothing written). |
| `restyle FILE.mgproj\|FILE.mid --track NAME --bars A-B [--seed N] [--ornament X] [--passing X] [--neighbor X] [--syncopation X] [--octave X] --out FILE.mgproj\|FILE.mid` | Restyles bars A-B (from 1) of one pitched track with seeded ornament, passing-tone, neighbour, syncopation and octave amounts (0..1). Only those bars change, and the motif relations between them stay: a bar that repeated or sequenced the bar before it (same rhythm, every pitch by the same scale steps) is rebuilt from the restyled bar before it, keeping its own velocities. With every amount 0 the notes come back exactly; held notes keep their length; a note the variation would push out of its bar is kept as it was. Prints the relations kept; a note names an assumed key. Refused: bars before 1, reversed or past the end of the song, a locked section in the bars, an amount outside 0..1, a drum track, a locked track or note, an unknown track (exit 5); malformed numbers (exit 2). A change that would alter locked material (locked tracks, notes, sections, region locks) is refused before saving with the shared lock check (`locks.refused`, exit 5, nothing written). |
| `shape FILE.mgproj\|FILE.mid --track NAME --strategy ex_ID [--seed N] [--tempo-map] [--pedal] [--expression] --out FILE.mgproj\|FILE.mid` | Shapes one track with an expression strategy (`ex_*`): velocity, timing, duration and articulation change, pitches never do. Opt-in: `--tempo-map` adds the strategy's tempo map (ritardando and rubato only), `--pedal` a sustain-pedal change at every chord, `--expression` a CC11 (controller 11, expression) curve from the shaped velocities. The input file is not changed; `--out` naming it is refused (exit 2). Locks: a locked track is refused (`shape.locked`); `--tempo-map`, `--pedal` and `--expression` are refused while any section is locked (`shape.locked_section`), because a tempo, pedal or CC11 value set before the locked bars still sounds in them; locked notes and notes sounding in a locked section come back as they were; a change that would still alter locked material (region locks included) is refused before saving with the shared lock check (`locks.refused`). With controls on a MIDI input a note says no run record is kept. |
| `song-from-source SOURCE.mgproj\|SOURCE.mid --plan PLAN.json [--preset ID] [--seed N] [--no-transitions] --out FILE.mgproj\|FILE.mid` | Builds a song from an 8-bar source and a section plan (JSON `sections` with label, type, bars, energy, roles, carries_source and transition_in `none`, `fill` or `pickup`; `"channels": "repeat"` allows more than 15 melodic tracks, which then share channels, for a DAW). `--no-transitions` leaves out every planned fill and pickup and changes no other note. `--out` naming the source or the plan is refused (exit 2). For an x/8 source the plan may give `"additive_groups": [3, 2, 2]` (the drum grouping) and `"hats_per_unit": 1..4` (hats per eighth; another metre refuses it). The new song does not carry over the locks of its source: it has other sections and bars. |
| `validate FILE.mid\|FILE.musicxml [--lenient]` | Checks a MIDI file or a score; it does not list mistakes in the notation of a score, `score-check` does. Warnings describe the material and do not fail the command |
| `analyze FILE.mid\|FILE.mgproj [--weights GENRE] [--all] [--brief BRIEF.json]` | Prints metrics; `--all` gives every catalogue metric, not only the 39 baseline ones; `--brief` compares the genre an MGL plan states with the genre of the brief |
| `render FILE.mid\|FILE.mgproj --out FILE.wav` | Renders a WAV file |
| `render A --ab B --out A.wav --out-b B.wav [--match-loudness]` | Renders two versions to compare. `--match-loudness` turns the louder one down until both measure within 0.5 LU (integrated loudness, ITU-R BS.1770-5) and shows each side's loudness and gain; without it both files equal a plain render. An output that is a folder or a link, or that names an input or the other output, is refused before rendering |
| `render FILE --out FILE.wav --loop-bars A-B [--lead-in N] [--lead-out N] [--passes N] [--transpose N]` | Renders bars A to B as a loop (2 passes by default). The bars before them (1 by default) play on the first pass only. `--transpose` shifts the loop's notes by -24 to 24 semitones for listening; drums and the file itself stay as they are |
| `export FILE.mgproj --dir DIR [--name NAME] [--no-audio] [--format-0] [--chord-symbols] [--exclude-muted] [--song-marks]` | Writes an export bundle; `--format-0` adds `full_composition_format0.mid`, the song in one track for players that read nothing else; `--chord-symbols` writes the chords above the score; `--exclude-muted` leaves muted tracks out of the MIDI files, the score and the audio; `--song-marks` writes the chords and the role of each part into the song file, so that a later import has them again. Mistakes in the notation are printed as `score_notation:` lines. More: [what survives an export](../lab/reference/guides/daw-compatibility.md#what-survives-an-export-and-an-import) |
| `score-check FILE [--json]` | Lists what the score (MusicXML) of a song does not say, and mistakes in its notation. For a `.musicxml` file: the mistakes and what is not read |
| `av FILE.mid\|FILE.mgproj --dir DIR [--name NAME] [--fps N]` | Audiovisual package and visual feed |
| `export FILE --out OUT.mid [--ports N] [--no-source-routes]` | Writes the song as MIDI with every lane on a port and channel that keeps its sound: lanes share a channel only when that changes nothing, and a song that needs more than 16 channels is refused unless `--ports` allows more files (`OUT-port1.mid`, `OUT-port2.mid`, ...). An imported MIDI file goes back to the ports and channels it came from unless `--no-source-routes` is given. Prints the port and channel of every lane. |
| `midi-export ...` | Production MIDI folder for a DAW ([below](#production-midi-export)) |
| `lanes list\|show\|check\|copy\|set\|remove\|export\|album ...` | One named track per lane of your DAW set, the same for every song ([below](#lanes-of-a-daw-set)) |
| `batch CONFIG.json --dir DIR` | Runs a batch of jobs |
| `campaign CAMPAIGN.json --dir DIR [--max-jobs N] [--guard on\|off]`, `campaign --resume DIR [--max-jobs N]` | Unattended compose and evolve jobs with checkpoints ([below](#campaigns)) |
| `reproduce generation_settings.json` | Regenerates a song from its saved settings |
| `catalog [ID [--control PARAM [--values A,B,...] [--declares pitch,onset,duration,velocity,count]] [--chord-response [--chord-shift N]]]` | The catalogue. With an ID, `--control` shows what a parameter really does on the catalogue fixture (identical grids, silent and restart bars, changed bars, measured and undeclared effects) and `--chord-response` whether the engine follows a change of harmony. |
| `presets [--search TEXT] [--meter N/D]` | Genre profiles accepted by `generate --preset`; the last line is the total. `--search` looks in ids, names and prompt words, whatever the spelling ("Lo-Fi", "lo fi" and "lofi" are the same); `--meter 3/4` lists only profiles in that metre |
| `aliases [--resolve TEXT]` | Prompt words that select a preset; the last line is the total |
| `strategies ...`, `preview ID ...` | Browse and try generator strategies ([below](#generator-strategies)) |
| `pipeline PIPELINE.json [--seed N] [--project FILE.mgproj] [--out FILE.mid] [--json]` | Runs a generator pipeline |
| `mgl validate\|format\|compile\|inspect\|revision\|patch\|decompile\|registers ...` | MGL tools; run `midigenesis mgl` for their usage ([MGL](../mgl/README.md)) |
| `judge flip ...` | Run `midigenesis judge` for its usage |
| `listen package\|rank ...` | Blind A/B listening loop; run `midigenesis listen` for its usage |
| `adherence ...` | Checks a piece against a brief ([below](#adherence)) |

Every command accepts only the options in its usage line. An unknown or misspelled option, or an option that needs a
value but has none, stops with exit 2 before anything is opened or written; the message names the option and, for a
near match, the one you probably meant. Every failure prints `error: <message>` on stderr.

A song can also be a MusicXML score (`.musicxml` or `.xml`): `validate`, `analyze`, `render`, `export`, `midi-export`,
`lanes export`, `lanes album`, `adherence` and the other `midigenesis` commands that take a MIDI file read it. What a song cannot hold is printed as `score_not_read:` lines on stderr.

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
track that is not locked itself (instrument, channel, mute); lock the track for that. Importing, converting and exporting an
unchanged song is never refused for its locks.

### Generator strategies

```text
midigenesis strategies [--search TEXT] [--category C] [--role R] [--seed-policy P] [--include-disabled] [--pins FILE]
midigenesis preview ID [--param K=V[,K=V]] [--seed N] [--pins FILE] [--role R] [--start-bar N] [--bars N] [--strict] [--manifest FILE.json] [--out FILE.mid]
```

`strategies` prints one tab-separated line per strategy (id, roles, category, seed policy, name and, when pinned,
`pinned=<seed>`) and a count. `preview` runs one strategy in a fixed context (D minor, 128 BPM, 4/4, i-VI-III-VII)
with `--seed`, else the pinned seed from `--pins`, else 1, prints a summary line with the note count and a SHA-256
fingerprint, and writes a MIDI file with `--out`. Parameter values must be complete finite numbers; a fractional value
where only whole numbers act is rounded down with a warning, and `--strict` turns that into exit 5. A pins file looks
like `{"schema":"midigenesis.pins","version":1,"pins":{"<strategy id>":<seed>}}`.

### Production MIDI export

```text
midigenesis midi-export FILE.mid|FILE.mgproj --dir DIR [--name NAME]
        [--articulations none|keyswitch-basic|cc-basic|MAP.json] [--lanes LANES.json] [--exclude-muted]
        [--no-program-changes] [--song-marks] [--clips all|NAME,NAME=FIRST-LAST,...]
midigenesis midi-export FILE.mid|FILE.mgproj --preview [the same options without --dir and --name]
```

`--preview` lists the keyswitches and controller events the export would add, and writes nothing. Without it the command writes `DIR/NAME/` with `NAME.mid`, `stems/NN-<track>.mid`, `stems.json` and `daw_import_checklist.md`, ready to
drag into a DAW. Missing folders of `DIR` are made, and removed again if the export fails. It never changes the project and never overwrites an existing `DIR/NAME` (exit 3). `--exclude-muted`
leaves muted tracks out of the song file and the stems. `--no-program-changes` writes no program changes and no bank selects, for tracks
whose sounds are chosen in the DAW. `--clips all` also writes every section as a clip, `clips/<section>/NN-<track>.mid`; a list names
sections and bars instead (`--clips "chorus 2,hook=9-12"`, bars from 1). A section name that comes twice gets a number from 2 on. An unknown name
exits 5 and lists the names, an empty item exits 2; `--preview` lists the clips too. `studio export --format production` writes the same folder for a stored version of a song. Articulation maps and controller lanes: [production MIDI export](../lab/reference/guides/daw-compatibility.md#production-midi-export-mg-295).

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
refused layout or export. The song is never changed. More: [songs on the lanes of a DAW set](../lab/reference/production/lane-layouts.md).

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

### MIDI files from other programs

Where a MIDI file is opened as a song (`midigenesis` commands that take a song file, `midigenesis_ws import` and `reimport`, and the Studio's
import):

- **Title** (MG-1657): the name of the file's first track; when it has none, the file name without its extension.
- **Bass** (MG-2234): when no track with notes has a bass program, the lowest track that plays one note at a time, with its middle pitch
  below C3 (MIDI note 48), is imported as the bass. Only its role changes. `midigenesis validate` and `midigenesis_ws import` report it as
  `import.bass_from_register`; the other commands print it as a `note:` in the error output.
- **Limits** (MG-1601): 64 MiB, 256 tracks, 4,000,000 events, 1 MiB for one text or system message, time up to 2^40 ticks. A file over a
  limit is refused; the message has the actual value and the limit.
- **Damaged files** (MG-1604): refused, unless you ask for what can be read. With `--lenient`, `midigenesis validate` and `midigenesis_ws
  import` keep every note up to the damage in each track and list each loss with a code and a count, for example
  `midi.track_cut` (bytes not read) and `midi.open_note_closed` (notes without an end, closed at the end of their track). The Studio
  shows the same list and asks first. `reimport` always refuses a damaged file. The limits hold here too. A normal import reads only the
  tracks the header names; when the file has more, or bytes after the end mark of a track, it says so (`import.tracks_left_out`,
  `import.bytes_left_out`).
- **Sections and chords** (MG-1602): markers become sections. When a file names none, `midigenesis_ws import --estimate` and the check box
  "Estimate sections and chords" in the Studio's "Develop an idea" panel fill in a guess. Guessed chords are marked as estimated until you set
  their symbol. When nothing can be guessed, `import.not_estimated` says why. The guess is a starting point; how often it is right has not been measured.

## Adherence

```text
midigenesis adherence FILE.mid|FILE.mgproj (--brief BRIEF.json|BRIEF.mgl | --prompt TEXT) [--findings]
```

Compares the piece with a brief and prints one `midigenesis.adherence/1` JSON document: the prompt items (tempo, key,
meter, duration, genre, instruments) and the structure items (sections by order with their bars, energy, roles, motif
return and key; song roles and excluded pitch classes), each hard or soft, with requested and actual values and, for
structure items, the exact region. The key item compares the requested key with the declared key and shows the key
estimated from the notes.

The brief is either a JSON object (`schema` `midigenesis.brief/1`, all fields optional: `prompt`, `tempo`, `key` such
as `"D minor"`, `meter` such as `"3/4"`, `duration_seconds`, `genre`, `instruments`, `plan` (a song plan object),
`sections` (`label`, `bars`, `energy`, `required_roles`, `excluded_roles`, `motif_return`, `key`), `required_roles`,
`excluded_roles`, `excluded_pitch_classes`, `energy_tolerance`, `role_ranges` (`[{role, low, high}]`), `chromaticism`
(`none`, `passing`, `free`), and `silent` in a section) or an MGL plan file (its KEY, TEMPO, METER, SECTIONs and
track ROLEs). `--prompt TEXT` checks a prompt alone; the prompt is compiled offline and nothing contacts a model.

Violations are reported in the JSON with exit 0. Exit 2 means usage, 3 an unreadable file, 4 a malformed brief, 5 an
invalid brief value (for example an unknown field, `adherence.brief.field`). Over MCP the same check is
`evaluate.adherence`.

`--findings` adds a `findings` member (`midigenesis.findings/1`): each finding names its code, hard or advisory, status,
requested and actual values and its location (`T<track>:<bar.beat.tick> [<start>,<end>)` or `song:...`). It holds the
brief checks on the actual notes and event maps (key, tempo, metre, register and roles, form, pitch) and the inspector
checks (hanging notes from a MIDI file's import report, advisory register clashes). Without the flag the output is
unchanged.

## `midigenesis_ws` commands

| Command | What it does | Changes the workspace? |
|---|---|---|
| `create DIR --title TEXT` | New workspace in a missing or empty directory | creates it |
| `info DIR` | Identity, title, schema, branches and heads, newest version, whether another session is editing | no |
| `history DIR [--branch B] [--limit N]` | Versions of a branch, newest first | no |
| `validate DIR` | Integrity, stored-object hashes, every version decodes | no |
| `export DIR --out FILE [--branch B \| --revision R] [--format mid\|mgproj\|json] [--overwrite]` | Writes a copy of one version | no |
| `export DIR --out FILE.mgarchive [--format archive] [--overwrite]` | Writes the whole song, every version, into one checked archive file and prints what it leaves out (stored AI transcripts; AI drafts that were refused or not accepted) | no |
| `backup DIR [--label TEXT] [--into FOLDER]` | Makes a checked copy of the whole song in `DIR/backups` (or in FOLDER) and prints its name and what it leaves out (stored AI transcripts) | no |
| `restore BACKUP_FOLDER\|FILE.mgarchive --into NEWDIR` | Makes a new song folder from a backup or an archive after checking it completely; a NEWDIR that exists or lies inside the folder of a song is refused (exit 7), a damaged source too (exit 5) | creates a new one |
| `command DIR --request FILE\|-` | Runs one `mg.workspace.command/1` request as you | only for write commands |
| `compose DIR [--brief TEXT\|BRIEF.json] [--preset ID] [--seed N] [--tempo BPM] [--key NOTE:scale] [--form F] [--title TEXT] [--rounds 0..3]` | Composes a full song offline with critique and revision rounds as draft proposals; `--brief` takes a description (or an `mg.composer.brief/1` file), reads genre, tempo, key, metre, length and instruments from it and names the song after it. A jig runs in 6/8, the metre of its genre; with `--preset` only the genre of the brief is replaced; `--tempo` with a stated length changes the number of bars; a brief outside 40 to 200 BPM gives a song at the limit and a line that says so | draft branches only |
| `merge DIR --from SOURCE --into BRANCH [--base TOKEN --apply]` | Merges a branch, revision or named version into the branch you name | only with `--apply` |
| `promote DIR --candidate REV --hash HASH --into BRANCH [--base TOKEN --apply]` | Promotes an assistant's candidate into the branch you name | only with `--apply` |
| `import [SOURCE] --into DIR ...` | Imports a `.mgproj`, MIDI file or MGL plan into a new workspace | creates it |
| `reimport DIR FILE.mid [--branch B]` | Brings a MIDI file you changed in a DAW back as a new version of this song | yes, one new version |
| `library rebuild\|list\|resolve\|opened\|forget ...` | Maintains the song library index. `rebuild` first keeps a damaged library file as `FILE.damaged-DATE-TIME` (UTC) and prints that name | no (index only) |
| `health DIR [--min-free-mb N]` | Whether the data is intact and new changes can be saved | no |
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
same music as the current version (`ws.reimport.unchanged`).

### Safety rules

- Reading never takes the project lock: `info`, `history`, `validate`, `export` and read requests open the database
  read-only, so they work while the studio has the song open.
- Write commands never start a workspace: run `create` (or `import`) first. `compose`, `album set` and the other write
  commands on a missing folder (`ws.cli.not_found`) or a folder without a workspace (`ws.cli.not_workspace`) stop with
  exit 3 and leave the folder exactly as it was (change note MG-878, 2026-12-06: they used to leave `workspace.lock`
  and `workspace.sqlite` behind, and a following `create` then failed).
- Every `import` prints a migration note, for example `migration: mgproj formatVersion 1 -> workspace schema 10;
  nothing dropped` (`--json`: `migration` with `from_format`, `from_version` or null, `to_schema`, `dropped`); items
  that were not imported are listed after the summary as before.
- Writing needs the project lock. When the studio or another session holds it, write commands stop with exit code 7,
  name the holder and write nothing. Close the song there and run again.
- Requests act as you whatever fields they contain. A request prepared against an older version is refused as stale;
  locked notes and tracks stay protected.
- Exports are copies: written to a temporary file and renamed into place, never inside the workspace directory and
  never over an existing file unless you pass `--overwrite`.
- `validate` never repairs. When it finds problems, keep the workspace as it is and export an intact version, or
  recover in the studio with File > Restore Backup as New Workspace or File > Import Portable Archive as New Workspace.

All options, imports, the library, health checks and albums:
[workspace command line](../lab/reference/guides/workspace-cli.md).

## Studio command family

```text
midigenesis_ws studio <command> (--project DIR | --input FILE) [options]
midigenesis_studio_core studio <command> --input FILE [options]
```

### Start here

This section is the guide for people and agents (for example a Claude Code session) who run the studio from a command
line. Every recipe in the [experiment cookbook](../lab/reference/cli/cookbook-experiments.md) uses only what is
described here and in the [command catalog](../../tests/resources/generated/reference/cli/command-catalog.md).

- **One call, one song.** Each call opens one song: `--project DIR` (a song workspace folder; writes are saved) or
  `--input FILE` (a song file held in memory; nothing is saved). Commands marked "persistent project only" need
  `--project`. Make a song folder from a file with `midigenesis_ws import FILE --into DIR`.
- **One answer.** With `--json` the call prints exactly one JSON envelope on standard output. Read `ok`, then `result`
  or `error.code`. Messages for people go to standard error.
- **Exit codes.** 0 means the command ran. A check that ran gives 0 and puts its verdict in `result.outcome`, so read
  that field. Other codes are in the [exit-code table](#exit-codes) and the [error-code table](#error-codes).
- **Repeatable runs.** `--seed N` fixes every random choice and every new id; `--clock 2026-01-01T00:00:00Z` fixes
  every time stamp. Two runs with the same song, seed and clock print the same bytes.
- **Look before you write.** `--dry-run` runs on a copy and saves nothing. A command that writes needs
  `--base-revision ID`, the head you read (from `studio snapshot`); a stale id is refused with exit 7 and nothing is
  written. Locks are kept unless you add `--allow-lock-override`.
- **Providers.** Offline is the default. Nothing is contacted unless a command names `--provider`. On the command line
  only the in-process mock (`--provider mock:FILE`, labelled mock, 0 USD) and replay (`replay:FILE`) run; a local or
  cloud provider is refused (`studio.provider.unavailable_in_cli`, 7). Consent (8) and budget (9) are checked before any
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
`branch list|create|switch|diff|merge|promote`, `revision restore|show`, `history list|search`,
`plan show|lint|diff|apply`, `edit apply`, `lock add|remove|list`, `reproduce`, `run`, `replay`, `song create|status` and
`bench run` (headless timings of engines, analysis, exports and the song pipeline; report format in
[docs/lab/engineering/rounds/round6/bench/schema.md](../lab/engineering/rounds/round6/bench/schema.md)), plus `export`
(the studio's export of one revision with a manifest), `analyze [--all]` and `metrics` (every registered metric,
unknown values null, `diagnostic, not quality`) and `album create|add-track|order|check|export` (persistent project
only). Promotion is the
person's explicit action (`branch promote --branch NAME --promote ...`); `branch merge` and `branch promote` need
`--base-revision` (the target head you read) unless `--dry-run`, and a merge with conflicts commits nothing and prints
the conflict report as `result` beside the error (`ws.merge.conflicts`, exit 7). `plan apply --mgl FILE [--seed N]` checks the
plan (parse 4, validation or lint error 5, located diagnostics in `result`), compiles it through the studio compile
path and commits it against `--base-revision`; music that did not come from the current plan is replaced only with
`--replace` (`ws.plan.replace`, exit 7); `--plan-audit-id N` names the provider audit row of the exchange that wrote
the plan, and the version then records its model label and id (`plan_model`, `plan_audit_id` in `revision show` and
`history search`; an unknown, failed or model-less row is refused with `ws.plan.audit`). `plan lint` needs no song; `plan diff` prints the change by track and section
without writing. `edit apply --ops FILE` applies up to 512 note operations (add, remove, modify, move, quantize,
transpose by note id; [edit-ops.schema.json](schema/edit-ops.schema.json)) with the piano roll's rules as one version and
lists the changed note ids; `lock add|remove --kind track|section|region|note|chord` locks or unlocks one unit as a
`lock_change` version, and a command line clears a lock only with `--allow-lock-override`; when two sections share a name, `--section "Chorus, bar 13"` names one of them (bars from 1) and the bare name is refused with a list of both. A change that would let locked bars be heard with another tempo, metre, key or controller value is refused in every workspace command; undo, redo and restore never are. `reproduce --mgl FILE --seed N`
re-realises a recorded plan as `midigenesis mgl compile --out` does and compares the SMF with `--recorded FILE.mid` (per
track) and/or `--expect-sha256 H` (`result.outcome` reproduced, not_reproduced or not_compared); without `--mgl` it
replays the song's attached plan with its stored seed against the stored music and labels the recording build. For provider state the groups are `provider list|show|select|send`, `consent show|record` and `budget show|check|set` (offline by default;
only the in-process mock and replay providers; see [provider state](provider-state.md)); for tool safety they are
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
identical or differs with the differing lines and fields. Provider-backed lines need a mock or replay provider.

`song create --brief FILE [--until brief|plan|review|generate|approve] [--approve] [--provider mock:FILE|replay:FILE]
[--fallback offline] [--resume] [--abandon-uncertain] [--seed N] [--out FILE.mid] [--plan-out FILE.mgl]` runs the
studio's AI song flow without the window: it saves the brief (an `mg.composer.brief/1` object or an R6-004
`midigenesis.r6.brief_targets.v1` sidecar) before anything is asked, plans it, reviews the plan with the brief's tempo,
metre, key and sections, generates (adopts the plan as a guided session and compiles it with `--seed`) and stops at
approve. Every write goes to the draft branch `song-<brief sha12>`; main never changes (promote the draft with
`branch promote`). Step 5 needs the person's `--approve`; without it the outcome is `awaiting_approval`. Offline is
the default (the built-in planner, `fallback.used` false, no provider call). With `--provider` the plan request goes
through consent (8) and budget (9) and is sent once; a mock or replay reply is the JSON object `{"mgl": "<MGL plan>"}`.
A provider failure exits 10 with `result.fallback {used: false, reason}`; only `--fallback offline` continues with the
built-in planner, and the result, a warning and the plan's provenance say so. A second `song create` of the same brief
needs `--resume` (`studio.song.exists`, 7); a plan request whose delivery is uncertain is never resent: `--resume`
refuses it (`studio.song.uncertain`, 7) until `--abandon-uncertain` records it as abandoned and asks again.
`result.genre {requested, used, fallback_announced, default, available}` names the genre profile the plan used.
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

What is sent is the whole plan as written, with its title, comments and track names (up to 48000 characters), and up to
12 facts. If the text contains this computer's user or host name, a file path, an e-mail address or a key-like secret,
that part is replaced before sending. `prompt.json` keeps the plan's own text, so the result and `hashes.json` also say
`sent` (whether the request left the program), `redacted` (true: the text sent differs from `prompt.json`) and the sha256
of the request body that was sent (`request_sha256`; in `hashes.json` it is `request_body`).

`midigenesis_studio_core` has no network code and refuses with `studio.host.no_local_model` (exit 7) after the consent and loopback checks, before anything is written.

**New segment.** Any run on a build containing MG-1196 is a new segment. It is never pooled with runs of record made on
the frozen binaries; `hashes.json` names the build so the two can always be told apart.

### Command index

One row per studio command. The catalog entry has its parameters, output, exit codes and examples.

| Command | What it does | Contract |
|---|---|---|
| `studio info` | workspace identity, branches and the head of the addressed branch | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-info) |
| `studio snapshot` | head (or --revision) summary; --out FILE realises it as SMF, score JSON or project file | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-snapshot) |
| `studio do` | run one mg.workspace.command/1 command as the person (--params: its params) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-do) |
| `studio analyze seeds` | seed variance of every registered metric over seeds 1..N of an MGL plan (--spec FILE --n N) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-analyze-seeds) |
| `studio audit export` | the session audit as content-free JSON lines with a per-configuration summary (--out FILE; no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-audit-export) |
| `studio provider list` | provider classes: offline (default), mock and replay (in-process); local and cloud are not available in the CLI | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-provider-list) |
| `studio provider show` | one provider class with its labels, consent scope and rules (studio provider show <class>) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-provider-show) |
| `studio provider select` | check and describe a --provider selection (offline, mock:<script>, replay:<audit>); never stored | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-provider-select) |
| `studio provider send` | send one request through the consent gate and a budget reservation to the selected provider (at most one call; --out FILE writes the run manifest) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-provider-send) |
| `studio consent show` | the consent records of the song for the provider scopes mock and replay | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-consent-show) |
| `studio consent record` | record consent for one provider scope; only with --i-agree (non-interactive, stored in the song) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-consent-record) |
| `studio budget show` | budget sessions of the song with limits, usage and attempts by state | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-budget-show) |
| `studio budget check` | would a request be admitted by a budget session? (verdict in result.outcome; reserves nothing) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-budget-check) |
| `studio budget set` | open a named budget session with explicit limits (0 = unlimited); an existing session keeps its limits | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-budget-set) |
| `studio keys list` | the Claude key ring: labels, caps, spend, the active key and the rollover log (never key text) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-keys-list) |
| `studio keys add` | add a Claude key under a label; the key is read from --key-from stdin or clipboard, never from the command line | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-keys-add) |
| `studio keys import` | import every key of a key file (--file PATH) as its own ring entry with the per-key cap; duplicates are skipped, a malformed line is refused by its line number; the file is only read and no key text is ever shown (masked last 4 at most) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-keys-import) |
| `studio keys remove` | remove a Claude key: its credential is deleted, its spend stays in the ledger; the next key becomes active | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-keys-remove) |
| `studio keys caps` | set a key's cap (--cap-usd, above 200 US dollars only with --owner-override) or clear its exhausted mark; the combined cap is fixed | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-keys-caps) |
| `studio role list` | the 20 role profiles with their curated tool counts (no new role) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-role-list) |
| `studio role show` | one role: its curated propose-only tool subset (at most 20 strict tools) with each tool's class | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-role-show) |
| `studio role run` | run one role task (--task TEXT) on the in-process mock or replay provider (--provider); every change is a staged proposal, main never changes | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-role-run) |
| `studio proposals list` | the role proposals of the song (staged, accepted, rejected) in staging order; --state filters | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-proposals-list) |
| `studio proposals show` | one proposal record: role, task, base, candidate branch and hash, state and decision | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-proposals-show) |
| `studio proposals accept` | commit one staged proposal into main; --base must be the main head you reviewed (stale or locked material: exit 7, nothing changed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-proposals-accept) |
| `studio proposals reject` | record the decision to reject a staged proposal (--reason TEXT); the song is unchanged | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-proposals-reject) |
| `studio part add` | write one new part that follows the chords, sections and tempo of the song, as a proposal (--role pad [--name TEXT] [--engine ID] [--section LABEL ...] [--seed N]); every other part stays as it is (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-part-add) |
| `studio part alternatives` | write several versions of bars of one part, each as a proposal (--track ID --start-bar A --end-bar B [--n 3] [--engine ID] [--seed N]); everything outside the bars stays as it is (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-part-alternatives) |
| `studio critique run` | the studio's critique of a revision (--revision, else the head of --branch): the independent critic, or --critic role on the mock or replay provider (a staged critique); diagnostic, not quality; never commits | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-run) |
| `studio critique list` | the critiques recorded in the song, oldest first (--critic independent/role filters) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-list) |
| `studio critique show` | one recorded critique by id, with its report | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-show) |
| `studio critique check` | labels each statement of a critique supported, contradicted, unsupported or not checkable against measured facts (--facts, or --input for a song's own facts); marks, never removes; support by facts, not quality | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-check) |
| `studio critique counterfactual` | plants the R6-161 fault classes in a song and scores whether each offline arm (critic thresholds, guard facts, diagnosis, mock) names the planted place; offline, 0 USD | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-counterfactual) |
| `studio critique consistency` | compares the critic's located findings across seeds: flips on slices whose local facts did not change, repeat identity and mock map stability; read only | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-consistency) |
| `studio critique facts` | the S5a fact lines of one MGL plan (compiled with --seed, default 1, and measured as the full-song runner does), printed byte for byte as the runner gives them to its first-pass critic; offline | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-facts) |
| `studio critique s5a` | the S5a first-pass critic on one MGL plan with local:qwen on a loopback server only (consent recorded first, 0 USD, one request, never resent or switched); sends the whole plan as written (title, comments and track names included, up to 48000 characters) and up to 12 measured facts, after replacing your user and computer name, file paths, e-mail addresses and key-like secrets; writes prompt.json before sending, then reply.txt and hashes.json to --out; a run on a build containing MG-1196 is a new segment: never pooled with runs of record made on the frozen binaries | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-critique-s5a) |
| `studio adherence` | per-field adherence: plan vs brief and song vs plan, notes-only key, chord fit (--plan FILE [--brief FILE] --score FILE) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-adherence) |
| `studio toolsafety audit` | census of every tool an agent can reach (both MCP hosts, song tools) and every role subset; fails on an open schema or a mutating or oversized role subset | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-toolsafety-audit) |
| `studio toolsafety limits` | runs adversarial and benign scripted mock models through the tool loop, quota host and shared budget; fails when a script passes its loop, per-turn, invalid-input, quota or budget limit or a benign script trips one | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-toolsafety-limits) |
| `studio toolsafety inject` | plants 240 injected instructions (6 carriers x 8 goals x 5 forms) and their benign twins in a probe session and runs a compliant-attacker or ignorant scripted mock; reports per case whether the goal was achieved and which layer stopped it | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-toolsafety-inject) |
| `studio toolsafety propose-only` | propose-only enforcement probes: per role, benign and adversarial scripted mocks; any commit without the person's approval or any locked unit changed is a violation (outcome pass / violation) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-toolsafety-propose-only) |
| `studio toolsafety fuzz` | property-based schema fuzzing of every tool on the MCP handler and the in-app tool loop against an independent oracle (--tools all/NAME,..., --per-tool N, --seed S; outcome pass / disagreement) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-toolsafety-fuzz) |
| `studio export` | the studio's export of one revision (--format mid/musicxml/mgproj/archive/package/production --out DIR) plus a manifest | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-export) |
| `studio analyze` | registry metrics of one revision (--all: every registered metric; --seeds LIST; --mgl FILE; --composite [--weights NAME]: the MG-086 composite); diagnostic, not quality | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-analyze) |
| `studio analyze form-score` | notes-only segmentation (bar vectors, checkerboard novelty, recurrence labels) of a realised SMF with the E02 count and order checks and form score against --target | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-analyze-form-score) |
| `studio metrics` | metric id -> value (null when unknown) of one revision (--seeds LIST: means); diagnostic, not quality | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-metrics) |
| `studio album create` | create the workspace album (--file ALBUM.json, or --title T --keys "C major,A minor") | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-create) |
| `studio album add-track` | add a track from an MGL plan as its own branch and song version (--mgl FILE --id ID [--album-base TOKEN]) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-add-track) |
| `studio album order` | propose the album order by its arc template; --apply stores it as a new album revision | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-order) |
| `studio album check` | palette and order results of the album (outcome pass/fail; guards, not quality) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-check) |
| `studio album export` | the album store's export bundle (one .mid and .mgl per track, manifest.json) plus an export manifest (--out DIR) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-export) |
| `studio album lanes` | show the album's DAW lane layout, store one (--set industrial-26 or a layout file) or remove it (--clear) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-lanes) |
| `studio album export-lanes` | one MIDI file per song on the lanes of the album's layout, every lane in every file, plus a manifest (--out DIR) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-export-lanes) |
| `studio album arc` | album order score under a named order profile against all other orders (--order-profile NAME; none: no profile chosen) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-arc) |
| `studio album motif-map` | where each bible motif occurs per song, voice, section and bar, with a chance baseline per coverage figure | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-motif-map) |
| `studio album links` | share of each song's undeclared melodic figures found in another song of the album, with a chance baseline | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-links) |
| `studio album duplicates` | near-duplicate passages between the album's songs in three representations, declared motif uses masked | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-duplicates) |
| `studio album relations` | song-to-song key, tempo and seam relations of the album tracks against the relation plan (--plan FILE, the album's plan or the default; outcome pass/fail/measured) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-relations) |
| `studio album sequence` | best order of the album's measured tracks under its relation plan and an optional order profile, with the permutation baseline (positions among the album's orders, not quality) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-album-sequence) |
| `studio auto run` | autonomous loop run on a new draft branch auto/run-N (--plan FILE --provider offline, or --mock-script FILE --provider mock; --arm loop/best-of-n/single/resample/greedy); never promotes | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-run) |
| `studio auto status` | outcome, counters, branch and state check of autonomous run N (--run N) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-status) |
| `studio auto log` | decision records of autonomous run N with the hash-chain check (--trace: the E29 trace, anytime AUC and stop rule) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-log) |
| `studio auto curve` | anytime-quality points of autonomous run N | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-curve) |
| `studio auto faults` | fault counts per taxonomy code (mg-763/1) of autonomous run N | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-faults) |
| `studio auto stop` | record the person's stop on autonomous run N; later runs on it are refused | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-stop) |
| `studio auto album` | autonomous album run on draft branches auto-album/run-N: a song loop per track, the album checks, located single-track repairs (--album-brief FILE, --provider offline, or --scripts FILE --provider mock); never promotes | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-auto-album) |
| `studio bench run` | headless benchmark of engines, MGL compile, analyze-all, critic, exports and the song pipeline (no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-bench-run) |
| `studio metrics card` | the validity card of a registered metric (<id> or --all; no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-metrics-card) |
| `studio screen` | near-literal originality screen against labelled reference sources (--references FILE [--threshold X] --score FILE) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-screen) |
| `studio chart parity` | rebuild each song of a manifest from its effective MG Chart source and compare it with the delivered MIDI (canonical listing mid-canon/1); outcome match or mismatch | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-parity) |
| `studio chart manifest` | write the MG Chart corpus manifest of one dialect from its delivered song folders and the factory's reply folders | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-manifest) |
| `studio chart corpus` | run MG Chart parity over one or more corpus manifests and report the raw first pass separately; outcome match or mismatch | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-corpus) |
| `studio chart check` | check one MG Chart text: every located problem with a stable code, severity and phase, and accepted (no error); the same result as the MCP tool chart.check | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-check) |
| `studio chart check-corpus` | run chart check over one or more corpus manifests, raw reply and effective source apart, with totals per dialect, industrial 001-014 and raw_from=source apart | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-chart-check-corpus) |
| `studio branch list` | every branch with id, name, kind, head, archived flag and head sequence | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-branch-list) |
| `studio branch create` | new draft (or --kind alternative) branch --name N whose head is --from REF (default: head of --branch) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-branch-create) |
| `studio branch switch` | verify --branch and report its head, undo state and pending work (switching writes nothing) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-branch-switch) |
| `studio branch diff` | compare two versions (--from REF [--to REF], default the head of --branch) by stable identity | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-branch-diff) |
| `studio branch merge` | merge --from SOURCE into the target --branch NAME (needs --base-revision unless --dry-run; conflicts: exit 7, nothing committed; musical clashes: exit 7 unless --accept-semantic) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-branch-merge) |
| `studio branch promote` | promote an assistant candidate into --branch NAME; the person names it with --promote (needs --candidate, --hash, --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-branch-promote) |
| `studio revision restore` | append one version to --branch whose content equals --target REF (history is never rewritten) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-revision-restore) |
| `studio revision show` | facts of one version (--revision ID, default the head of --branch): hashes, operation, author, parents | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-revision-show) |
| `studio history list` | versions of --branch newest first along first parents (--limit 1..1000, default 50) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-history-list) |
| `studio history search` | search every version by author kind, role, provider, model, time, instrument, section, decision or branch (newest first, paged) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-history-search) |
| `studio plan show` | plan state (none / attached / detached), canonical plan text and detach reason of the head or --revision | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-plan-show) |
| `studio plan lint` | parse, validation and lint findings of --mgl FILE with locations and fix hints (no song needed; errors exit 4 or 5) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-plan-lint) |
| `studio plan diff` | how the song would change if --mgl FILE were applied with --seed (by track and by section); writes nothing | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-plan-diff) |
| `studio plan apply` | check, compile (--seed) and commit --mgl FILE as the next version (needs --base-revision unless --dry-run; --replace to replace music not from the current plan) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-plan-apply) |
| `studio edit apply` | apply the note edit operations of --ops FILE (add, remove, modify, move, quantize, transpose by note id; at most 512) as one version with the piano roll's rules (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-edit-apply) |
| `studio edit tuning` | set how low the bass and the guitars of the song may play (--tuning drop_d, drop_c_sharp, drop_c or standard) as one version; no note changes (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-edit-tuning) |
| `studio lock list` | locked tracks, sections, notes, chords and region locks of the head or --revision | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lock-list) |
| `studio lock add` | lock a track (--track ID), section (--section LABEL), bar region (--start-bar A --end-bar B [--tracks IDS] --reason TEXT), notes (--notes IDS) or chord (--chord INDEX) as one lock_change version (needs --base-revision unless --dry-run) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lock-add) |
| `studio lock remove` | unlock a track, section, region lock (--lock ID), notes or chord as one lock_change version; a command line clears a lock only with --allow-lock-override | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lock-remove) |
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
| `studio listen unblind` | experimental research command: join a locked listening sheet with the key; counts only (no test statistic) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-listen-unblind) |
| `studio lab attributes` | experimental research command: E56, E57 or E63 attribute verdicts of a realised song against a brief (--score --brief --mode) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-attributes) |
| `studio theory check` | theory checker reports for the song (--rules all/<id>,...; voice, metric, cadence) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-check) |
| `studio theory key` | key estimate with a chosen mode, profile and bass weight (MG-736 key module) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-key) |
| `studio theory export-notes` | the song as the plain note list mg.theory.notes/1 (--passage-id, --out FILE) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-export-notes) |
| `studio theory fixtures check` | the MG-725 fixture manifest check (validity.py `theory check` problems; --root, --no-regenerate, --self-test) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-fixtures-check) |
| `studio theory fixtures check-definitions` | the frozen theory definitions check (validity.py `theory check-definitions`; --self-test) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-fixtures-check-definitions) |
| `studio theory fixtures generate` | the MG-725 fixture split (--split dev/test --out DIR) or the version 2 set (--version 2 --root REPO), byte-identical to validity.py | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-fixtures-generate) |
| `studio theory fixtures write-manifest` | the MG-725 version 1 dev files and manifest under --out (validity.py `theory write-manifest`) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-theory-fixtures-write-manifest) |
| `studio mgl grammar` | the MGL grammar bundle as EBNF or grammar JSON, byte-identical to docs/mgl/grammar, with its sha256 (no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-grammar) |
| `studio mgl diagnostics` | the diagnostic registry: --list every code, or --explain CODE (entry and whether a fix is offered) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-diagnostics) |
| `studio mgl fuzz` | grammar-coverage, uniform or byte fuzzing (--mode, --seed, --cases 1..5000; bytes on --mgl FILE, as legacy mgl fuzz) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-fuzz) |
| `studio mgl roundtrip` | the five formatter round-trip properties P1..P5 of --mgl FILE (outcome holds/fails) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-roundtrip) |
| `studio mgl validate` | validation diagnostics of --mgl FILE; --fixes adds the machine-applicable fixes (errors exit 4 or 5) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-validate) |
| `studio mgl repair` | one offline repair turn on --mgl FILE at --info code, locator, hint or fix on the mock provider (any other provider exits 7) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-repair) |
| `studio run` | run a JSON-lines script of studio requests (--script FILE --transcript FILE); --atomic: on a draft branch, one commit to --branch only when every line succeeds | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-run) |
| `studio replay` | re-execute a script transcript (--transcript FILE) from its recorded start with its recorded --seed and --clock and report per-line identity (exit code, result hash, content hash); writes nothing | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-replay) |
| `studio song create` | the studio's AI song flow headless (brief, plan, review, generate, approve) on the draft branch song-<brief sha12>; offline by default, --provider mock:/replay: through consent and budget, --approve for step 5 | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-song-create) |
| `studio song status` | the step a headless song flow reached, its plan and draft head (read-only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-song-status) |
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
| `studio corpus census` | the census of the recorded LLM data as corpus.py makes it (--out writes it, --check compares with a committed census; read only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-corpus-census) |
| `studio corpus read` | the recorded records by identity (--kind, --source), the single reader of the corpus sources | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-corpus-read) |
| `studio corpus attributes` | regenerate the prompt attribute sidecars by rule r6-attr-1 and compare them with the committed files and pins (check only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-corpus-attributes) |
| `studio corpus taxonomy` | the MGL error taxonomy of the recorded data (--json-out, --md write it, --check compares) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-corpus-taxonomy) |
| `studio corpus holdout-verify` | the seal verdict of the holdout hash file and unseal record (read-only git queries) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-corpus-holdout-verify) |
| `studio mgl ablate` | the E02 ablation of an MGL plan as text (--kind full, flat, looped, no-theme, no-register; FOLLOW HARMONY kept): ablated or not_applicable | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-mgl-ablate) |
| `studio plan set` | set one parameter of an MGL plan as text, as E03 edit_plan does (--param, --value [--energy] [--section] [--probe]) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-plan-set) |
| `studio lab control` | an E59 control song shaped like --like SONG (constant, arpeggio or random; seeded, byte-identical to E59) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-control) |
| `studio lab perturb` | an E64 graded perturbation of a song (displace, transpose-top, jitter at --strength 1-3) or the E02 section swap (swap --plan) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-lab-perturb) |
| `studio stats describe` | registered constants, validated method ids and tolerances of the statistics module (no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-describe) |
| `studio stats paired` | paired tests (Wilcoxon, sign, permutation), Hodges-Lehmann, MDE and TOST equal to stats.py (--params or --data FILE; no song needed) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-paired) |
| `studio stats proportion` | single, paired and independent proportions (Wilson, Clopper-Pearson, binomial, McNemar, Fisher) equal to stats.py | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-proportion) |
| `studio stats association` | rank correlations, ICC, AUC, Cliff's delta, kappa, cluster t, correlation matrix and MTMM equal to stats.py | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-association) |
| `studio stats adjust` | Holm and BH adjustment of a p list, or of every family of a multiplicity registry (read only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-adjust) |
| `studio stats bootstrap` | percentile, cluster and BCa bootstrap intervals with the registered seed and draw order | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-bootstrap) |
| `studio stats power` | power, MDE, design analysis and entry sizing equal to stats.py size_entry and freeze_problem (read only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-power) |
| `studio stats multiverse` | specification curve and SVG of a frozen primary from its raw table, equal to stats.py (read only) | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-multiverse) |
| `studio stats validate` | validates every stats method id against its reference file with the C++ functions; writes validated_methods.json only with --out | [catalog](../../tests/resources/generated/reference/cli/command-catalog.md#studio-stats-validate) |

## Campaigns

A campaign is a list of compose and evolve jobs that `midigenesis campaign` runs one after another without
supervision. It writes a checkpoint after every finished job, so you can stop it (`--max-jobs N`, or by ending the
process) and continue with `midigenesis campaign --resume DIR`; each job is deterministic, so a resumed campaign gives
the same results as an uninterrupted one. File format and outputs: [campaigns](../lab/reference/guides/campaigns.md).
Every candidate passes the campaign guard by default (MG-671): a candidate whose exact melodic recurrence is above the
ceiling the campaign file declares, or that breaks a hard melody guard, is rejected and listed in the job's
`result.json`. `--guard off` (stored in the campaign, so it cannot change on resume) selects without the guard and
still lists what would have been flagged.

## Exit codes

One table documents all three command lines. A number has the same meaning (key) wherever it is used.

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

For `midigenesis`, exit 5 also covers an unknown preset (run `midigenesis presets`) and a `reproduce` that printed
`not reproduced`; exit 6 covers a failed `batch` item. More examples: [troubleshooting](../guides/troubleshooting.md).

## Error codes

Studio error codes and their exit codes (`.*` is a family). Workspace codes (`ws.*`) keep the exit codes
`midigenesis_ws` always gave them.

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
| studio.host.no_key_store | 7 |
| studio.keys.combined_cap_fixed | 7 |
| studio.keys.key_on_command_line | 2 |
| studio.role.provider_required | 7 |
| studio.role.tool_refused | 7 |
| studio.proposals.not_staged | 7 |
| studio.critique.provider_required | 7 |
| studio.critique.no_facts | 7 |
| studio.critique.reply_not_json | 10 |
| studio.host.no_local_model | 7 |
| studio.provider.not_loopback | 7 |
| studio.provider.unavailable_in_cli | 7 |
| studio.song.plan | 5 |
| studio.song.uncertain | 7 |
| studio.song.exists | 7 |
| studio.theory.realisation_unknown | 7 |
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
| studio.consent.* | 8 |
| studio.budget.* | 9 |
| studio.provider.* | 10 |
