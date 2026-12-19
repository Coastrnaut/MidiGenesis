# Data Model: MG-3708

## DrumMap
- entries: FROM pitch (0..127) -> TO pitch (0..127) or drop; unlisted pitches unchanged.
- sha256 of the file bytes.
- Validation: two tab-separated fields; FROM unique; numbers decimal without sign.

## PartOptions
- part: "drums"; map: optional DrumMap; windowBars: optional 1..64.

## Window
- index (0-based), startBar (source bar), composition (extract shifted to bar 0), notes, droppedNotes.

## Part-mode row (BatchRow + part fields)
- file, sha256, leadTrack (empty), part, window (int or empty), windowStartBar (int or empty), notes, droppedNotes,
  status, values[], statuses[].
- Failed row: status `error: io|parse|drum-part|window: ...`, window cells empty, every status `not scored`.

## Part summary additions
- part, drum_map_sha256 | null, window_bars | null, windows, partial_windows_skipped.

## GrooveListEntry (outside the repository)
- path (relative to info.csv folder), drummer, style (primary label).

## GrooveCounts
- per drummer: beats, fills, fill_beat_ratio (null without beats), eval_excluded; per style: beats listed.

## WindowDescriptives (core)
- ghostShare | null, velocityGap | null, hatIqr | null, onsets per group (kick, snare, hat) x position 0..15: offsets in
  ms; non44Onsets.

## StatisticsFile
- See contracts/groove-statistics-file.md.
