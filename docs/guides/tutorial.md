# Tutorial: your first song

This tutorial assumes a Release build ([build guide](build.md)). The CLI commands are the same ones the
`cli.*` CTest tests run ([tests/CMakeLists.txt](../../tests/CMakeLists.txt)). They were re-run for this
guide, and the output shown is from the reference host.

## Part 1: command line

```powershell
$mg  = ".\build\windows-msvc\Release\midigenesis.exe"   # or C:\MidiGenesis\bin\midigenesis.exe when installed
$out = "$env:TEMP\mg-tutorial"; New-Item -ItemType Directory -Force $out | Out-Null
& $mg --version                                         # midigenesis 0.1.0
```

### 1. Generate

```powershell
& $mg generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 `
     --out "$out\ref.mid" --project "$out\ref.mgproj"
# wrote ...\ref.mid bars=160 tracks=7 notes=6970 seconds=300 engine=algorithmic
```

- `--preset` picks one of 10 genre presets ([engines guide](engines.md#genre-presets)).
- `--key` takes `NOTE:scale`, for example `D:minor`, `F#:dorian` or `C` (major).
- `--form` overrides the preset form with `label:bars,...`, for example `--form "a1:8,a2:8,b:8,a3:8"`.
- `--title` sets the song title.
- `--project` also writes a `.mgproj` project. It stores the request, so the export below can be reproduced.
- The same arguments and `--seed` always produce byte-identical MIDI.

You can also start from a short text prompt. The CLI turns it into a request with the offline rule-based
planner and never contacts a model:

```powershell
& $mg generate --prompt "calm ambient piece at 70 bpm in C major, 1 minute" --seed 3 --out "$out\prompt.mid"
# wrote ...\prompt.mid bars=18 tracks=5 notes=145 seconds=61.7143 engine=algorithmic
```

### 2. Validate, analyze, render

```powershell
& $mg validate "$out\ref.mid"                       # structural check; exit 5 only on errors
& $mg analyze  "$out\ref.mgproj"                    # JSON: metrics, composite score, hardGatePassed
& $mg render   "$out\ref.mgproj" --out "$out\ref.wav"
# wrote ...\ref.wav seconds=301 peak_dbfs=-2.2445 clipped=0 instruments=midigenesis-osc-v1
```

`validate` prints warnings such as `score.overlap` (two notes of the same pitch overlapping) and still exits
0. `analyze --weights jazz` scores the song against another genre's weight profile. The metrics are
explained estimates, not judgements of quality. `render` uses the built-in oscillator synth
(`midigenesis-osc-v1`), not a SoundFont.

### 3. Export a production bundle and reproduce it

```powershell
& $mg export "$out\ref.mgproj" --dir "$out" --name Composition_cli      # add --no-audio to skip preview.wav
# bundle ...\Composition_cli files=19
& $mg reproduce "$out\Composition_cli\generation_settings.json"
# identical: identical canonical MIDI
```

Bundle contents: `full_composition.mid`, `tracks\NN_<role>.mid` (one file per track, all with the same
tempo map), `variations\` (alternative melody, bass and arrangement), `score.musicxml`, `preview.wav`,
`composition.json`, `chord_progression.json`, `musical_structure.json`, `quality_report.json`,
`generation_settings.json` and `manifest.json` (SHA-256 of every file). The independent oracle
`oracle.cli_bundle` checks this bundle in CTest.

MusicXML passes structural checks but has not been validated against the official XSD. Importing into a DAW
has not been observed yet ([DAW compatibility](daw-compatibility.md)).

### 4. Batch

```powershell
& $mg batch examples\electronic_set.json --dir "$out\batch"
# bundle ...\batch\Trance full length files=18  (...)  batch done=3 failed=0
```

See [examples/](../../examples/README.md) for the config format. Batch bundles skip `preview.wav`.

### 5. List the engines

```powershell
& $mg catalog          # id, category, version, name for each strategy; last line "260 strategies"
```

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
