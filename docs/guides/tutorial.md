# Tutorial: your first song

This tutorial assumes a Release build ([build guide](build.md)). Every command block marked as a console session
below is run by the documentation checker (`scripts/docs_check.py`, CTest `docs.check`) against the current build, in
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

- `--preset` picks one of the <!--count:presets-->52 genre profiles (`midigenesis presets` lists them; see the
  [engines guide](engines.md#genre-presets-and-profiles)).
- `--key` takes `NOTE:scale`, for example `D:minor`, `F#:dorian` or `C` (major).
- `--form` overrides the preset form with `label:bars,...`, for example `--form "a1:8,a2:8,b:8,a3:8"`.
- `--title` sets the song title; `--strategy ROLE=ID` picks a catalog strategy for a role.
- `--project` also writes a `.mgproj` project. It stores the request, so the export below can be reproduced.
- The same arguments and `--seed` always produce byte-identical MIDI.

You can also start from a short text prompt. The command-line tool turns it into a request with the offline
rule-based planner and never contacts a model:

```console mg-verify
$ midigenesis generate --prompt "calm ambient piece at 70 bpm in C major, 1 minute" --seed 3 --out prompt.mid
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
`analyze --weights jazz` scores against another genre's weight profile. The metrics are explained estimates, not
judgements of quality ([metrics](../metrics/README.md)). `render` uses the built-in oscillator synth
(`midigenesis-osc-v1`), not a SoundFont; sampled preview with a user-installed FluidSynth is a studio feature
([instrument preview](instrument-preview.md)).

### 3. Export a production bundle and reproduce it

```console mg-verify
$ midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out ref.mid --project ref.mgproj
wrote ref.mid ...
$ midigenesis export ref.mgproj --dir . --name Composition_cli
bundle ...Composition_cli files=19
$ midigenesis reproduce Composition_cli/generation_settings.json
identical: identical canonical MIDI
```

Add `--no-audio` to skip `preview.wav`. Bundle contents: `full_composition.mid`, `tracks\NN_<role>.mid` (one file
per track, all with the same tempo map), `variations\` (alternative melody, bass and arrangement), `score.musicxml`,
`preview.wav`, `composition.json`, `chord_progression.json`, `musical_structure.json`, `quality_report.json`,
`generation_settings.json` and `manifest.json` (SHA-256 of every file). The independent oracle `oracle.cli_bundle`
checks this bundle in CTest. Importing into a DAW has not been observed yet ([DAW compatibility](daw-compatibility.md)).

### 4. Batch, audiovisual package

```console mg-verify
$ midigenesis batch examples/electronic_set.json --dir batch
bundle ...Trance full length files=18
bundle ...Techno short files=16
bundle ...Synthwave sketch files=17
batch done=3 failed=0
```

See [examples/](../../examples/README.md) for the config format. Batch bundles skip `preview.wav`.

`av` writes an audiovisual package (MIDI, preview audio, visual events) plus the frame-accurate visual feed used by
the projectM bridge ([visual bridge](visual-bridge.md)):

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
52 presets
```

The catalog is described in [the strategy catalog](../catalog/README.md); plans in MGL are covered in the
[MGL reference](../mgl/README.md), and short pieces made this way are in [sample compositions](../samples/README.md).

## Part 2: the studio

Start `midigenesis_studio.exe`, either the installed copy or the build-tree copy with Qt on `PATH` (see the
[build guide](build.md#3-build-and-test)). The behaviour below is covered by `test_studio`
([tests/gui/test_studio.cpp](../../tests/gui/test_studio.cpp)), which runs offscreen. A manual walkthrough
with a screen reader and keyboard only is still pending (MG-119).

Layout: the arrangement **timeline** is on top, the **piano roll** is below it, **Tracks** is docked left,
**Chords** and **Models**/**Library** are docked right, and **Quality**, **Variations** and **Jobs** are
tabbed at the bottom.

1. **Compose.** Choose *Generate > Compose...* (`Ctrl+G`). In the wizard, either type a prompt and click
   *Apply prompt* to fill the fields, or set Genre, Key, Scale, Tempo (40-200 BPM), Duration (60-1200 s),
   Seed, Complexity, Creativity and Instruments yourself. The wizard shows an approximate bar count. The
   job runs in the background (see the *Jobs* tab). The document changes only when the job completes.
2. **Navigate the timeline.** Drag to select a bar range. Left and Right move the selection by one bar.
   `+` and `-` zoom.
3. **Edit in the piano roll.** Click a track in *Tracks* to show it. Double-click to add a note. Drag a note
   to move it, or drag its right edge to resize it. Delete removes a note. Left and Right move it by the
   snap step, Up and Down transpose it, and `+` and `-` change velocity. Undo and Redo are `Ctrl+Z` and
   `Ctrl+Y`.
4. **Mute, solo, lock.** Use the check boxes in *Tracks*. Preview playback respects mute and solo. Locked
   tracks and notes are never changed by edits or regeneration. In *Chords*, locked chords cannot be edited.
5. **Regenerate a selection.** Select bars in the timeline and a track in the piano roll, then choose
   *Generate > Regenerate selection* (`Ctrl+R`). Only unlocked notes that start inside the range are
   replaced. Everything else stays byte-identical.
6. **Preview.** *Transport > Play/Pause* (`Space`) and *Stop* (`.`) render the song offline and play it on
   the default audio device. The preview stops when the document changes. A smoke test started playback on a
   real output device (a remote-session audio redirect), but no person has yet confirmed hearing it on
   local speakers.
7. **Quality dashboard.** The *Quality* tab lists each metric with its value, weight and explanation, and
   updates after every change. `unknown` means there is not enough data. Unknown metrics are left out of
   the composite score, not counted as zero.
8. **Variations.** The *Variations* tab ranks candidate versions and *Use selected* applies one, which you
   can undo. In this version no menu command fills it with candidates yet. The tests fill it
   programmatically. The exported bundle's `variations\` folder holds alternative MIDI versions.
9. **Save and export.** *File > Save* (`Ctrl+S`) writes a `.mgproj`. *File > Export bundle...* writes the
   same bundle layout as the CLI. To get a bundle that `reproduce` can check, use the CLI `export` on a
   project made with `generate --project`. The studio export does not record the compose request.
10. **View.** Choose Light, Dark or High contrast theme, *Reduce motion*, or *Save layout*.

While there are unsaved changes, the studio autosaves to a recovery journal every 60 s. See
[troubleshooting](troubleshooting.md#recovery-journal).
