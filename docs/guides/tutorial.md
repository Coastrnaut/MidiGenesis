# Tutorial: your first song

This tutorial assumes a Release build ([build guide](build.md)). Every command block marked as a console session
below is run by the documentation checker (`mg_repo_check docs-check`, CTest `docs.check`) against the current build, in
an empty folder that holds a copy of [examples/](../../examples/README.md); the output lines shown are checked, and
`...` stands for text that differs between runs or machines (paths, timings).

## Part 1: command line

In the sessions below `midigenesis` is the command-line tool. In PowerShell, point a variable at it and call it with
`&`, for example `$mg = ".\build\windows-msvc\Release\midigenesis.exe"` and then `& $mg generate ...`
(`C:\MidiGenesis\bin\midigenesis.exe` when installed).

```console mg-verify
$ midigenesis --version
midigenesis 0.1.0
```

### 1. Generate

```console mg-verify
$ midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out ref.mid --project ref.mgproj
wrote ref.mid bars=160 tracks=7 notes=6970 seconds=300 engine=algorithmic
```

- `--preset` picks one of the <!--count:presets-->57 genre profiles (`midigenesis presets` lists them; see the
  [engines guide](engines.md#genre-presets-and-profiles)).
- `--key` takes `NOTE:scale`, for example `D:minor`, `F#:dorian` or `C` (major).
- `--form` overrides the preset form with `label:bars,...`, for example `--form "a1:8,a2:8,b:8,a3:8"`.
- `--title` sets the song title; `--strategy ROLE=ID` picks a catalog strategy for a role.
- `--project` also writes a `.mgproj` project. It stores the request, so the export below can be reproduced.
- The same arguments and `--seed` always produce byte-identical MIDI.

You can also start from a short text prompt. The command-line tool turns it into a request with the offline
rule-based planner and never contacts a model. It first prints how it read the prompt (the `prompt key:`,
`prompt tempo:` and `prompt preset:` lines), then the `wrote` line:

```console mg-verify
$ midigenesis generate --prompt "calm ambient piece at 70 bpm in C major, 1 minute" --seed 3 --out prompt.mid
prompt key: C major (stated "in C major")
prompt tempo: 70 BPM (stated "70 bpm")
prompt preset: ambient (matched "ambient")
wrote prompt.mid bars=18 tracks=5 notes=145 seconds=61.7143 engine=algorithmic
```

### 2. Validate, analyze, render

```console mg-verify
$ midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out ref.mid --project ref.mgproj
wrote ref.mid ...
$ midigenesis validate ref.mid
...
$ midigenesis analyze ref.mgproj
"hardGatePassed": true,
$ midigenesis render ref.mgproj --out ref.wav
wrote ref.wav seconds=301 peak_dbfs=-2.2445 clipped=0 instruments=midigenesis-osc-v1
```

`validate` prints warnings such as `score.overlap` (two notes of the same pitch overlapping) and still exits 0; it
exits 5 only on errors. `analyze` prints JSON with the metrics, a composite score and the hard gate;
`analyze --weights jazz` scores against another genre's weight profile, and `analyze --all` lists every metric of the
catalogue instead of the 39 baseline metrics. When the hard gate fails, `analyze` adds
`hardGateReasons` listing every reason; a range reason names the note, the instrument range used (from the track's
PROGRAM, or the role default when the PROGRAM is not a catalogued instrument for the role) and any REGISTER, and
`mgl compile` prints the same reasons after `gate: fail`. The metrics are explained estimates, not
judgements of quality ([metrics](../metrics/README.md)). `render` uses the built-in oscillator synth
(`midigenesis-osc-v1`), not a SoundFont; sampled preview with a user-installed FluidSynth is a studio feature
([instrument preview](instrument-preview.md)).

`midigenesis adherence ref.mgproj --brief brief.json` checks the piece against a brief and prints one JSON document
(`midigenesis.adherence/1`): the prompt items (tempo, key, meter, duration, genre, instruments) and the structure items
(sections by order with their bars, energy, roles, motif return and key; song roles and excluded pitch classes), each
hard or soft, with requested and actual values and, for structure items, the exact region. The brief is a JSON object
(`schema` `midigenesis.brief/1`, all fields optional: `prompt`, `tempo`, `key` such as `"D minor"`, `meter` such as
`"3/4"`, `duration_seconds`, `genre`, `instruments`, `plan` (a song plan object), `sections` (`label`, `bars`, `energy`,
`required_roles`, `excluded_roles`, `motif_return`, `key`), `required_roles`, `excluded_roles`,
`excluded_pitch_classes`, `energy_tolerance`) or an MGL plan file (its KEY, TEMPO, METER, SECTIONs and track ROLEs);
`--prompt TEXT` checks a prompt alone. A prompt is compiled offline; nothing contacts a model. Violations are reported
in the JSON (exit 0); exit 2 usage, 3 unreadable file, 4 malformed brief, 5 an invalid brief value (for example an
unknown field, `adherence.brief.field`). The key item compares the requested key with the declared key and shows the
key estimated from the notes. Over MCP the same check is `evaluate.adherence`.

```
{"schema":"midigenesis.brief/1","tempo":128,"key":"D minor","meter":"4/4","required_roles":["drums","bass"],
 "sections":[{"label":"intro","bars":16}]}
```

### 3. Export a production bundle and reproduce it

```console mg-verify
$ midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out ref.mid --project ref.mgproj
wrote ref.mid ...
$ midigenesis export ref.mgproj --dir . --name Composition_cli
...
bundle ...Composition_cli files=20
$ midigenesis reproduce Composition_cli/generation_settings.json
identical: identical canonical MIDI
```

Add `--no-audio` to skip `preview.wav`. When notes of the same key overlap on a track, the MIDI writer (SMF export
version 2) ends the earlier note one tick before the restart in the written file; `export` prints every such rewrite in
`full_composition.mid` as a `midi_rewritten:` line (track, key, note ids and the old and new ticks) before the
`bundle` line (about 280 lines for this song, shown as `...` above), so the difference from the stored score is never silent. Every export also writes `export_report.json`, which lists each
detail a written file drops, changes or fixes (tempo and key changes the score cannot hold, notes of one chord notated with
one length, duplicate pitches, same-key overlaps and more) as one item with file, kind, track, tick and pitch; `export`
prints its path and an `export_drop:` count per kind. Bundle contents: `full_composition.mid`, `tracks\NN_<role>.mid` (one file
per track, all with the same tempo map), `variations\` (alternative melody, bass and arrangement), `score.musicxml`,
`preview.wav`, `composition.json`, `chord_progression.json`, `musical_structure.json`, `quality_report.json`,
`generation_settings.json`, `export_report.json` and `manifest.json` (SHA-256 of every file). The independent oracle `oracle.cli_bundle`
checks this bundle in CTest. An import into REAPER has been observed by an automated check; other DAWs have not been observed
([DAW compatibility](../lab/reference/guides/daw-compatibility.md)).

### 4. Batch, audiovisual package

```console mg-verify
$ midigenesis batch examples/electronic_set.json --dir batch
bundle ...Trance full length files=19
bundle ...Techno short files=17
bundle ...Synthwave sketch files=18
batch done=3 failed=0
```

See [examples/](../../examples/README.md) for the config format. Batch bundles skip `preview.wav`.

`av` writes an audiovisual package (MIDI, preview audio, visual events) plus the frame-accurate visual feed used by
the projectM bridge ([visual bridge](../lab/reference/guides/visual-bridge.md)):

```console mg-verify
$ midigenesis generate --preset ambient --form a:4,b:4 --seed 9 --out short.mid --project short.mgproj
wrote short.mid bars=8 ...
$ midigenesis av short.mgproj --dir av --name short
av ...short feed_frames=... section_cues=2 beat_cues=... fps=30
```

### 5. Engines, strategies and plans

```console mg-verify
$ midigenesis catalog
...
292 strategies
$ midigenesis presets
...
57 presets
```

The catalog is described in [the strategy catalog](../lab/reference/catalog/README.md); plans in MGL are covered in the
[MGL reference](../mgl/README.md), and short pieces made this way are in [sample compositions](../samples/README.md).

## Part 2: the studio

The studio walkthrough moved to the [quickstart](quickstart.md) (MG-573): it follows the Studio 2.0 layout that the
studio opens with since MG-406 (the Create, Edit, Arrange and Review pages) and checks every menu name and
key against the current command map. The classic layout described here before is still available with
`--shell=classic`; its commands are listed in the [keyboard map](../lab/engineering/rounds/round3/ux/keyboard.md). How a song is stored,
saved and restored is in the [workspace format guide](../lab/reference/guides/workspace-format.md).
