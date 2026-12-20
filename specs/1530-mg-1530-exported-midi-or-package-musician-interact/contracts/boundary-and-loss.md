# Contract: MG-1530

## Boundary-aware melody (AC-1)
- CLI: `midigenesis generate ... --boundary-melody`. Without it output is byte-identical to before.
- Rule per lead track and section [start, end): N = lead notes starting in it. If N is empty: nothing. Last = latest start
  (tie: higher pitch). Pitch -> nearest pitch class of the chord sounding at its start (chord with start <= t < start+duration,
  else the latest chord starting before t, else the key's tonic triad); tie -> lower. If |N| >= 2: duration = max(duration,
  end - start); if it is still <= median(N durations, mean of the middle two when even) the note is removed and the rule
  repeats on the new last note (stops at one note).
- Recorded: request `"boundaryMelody": true`; metadata `melody_endings=boundary`. `reproduce` gives the identical hash.

## Track loss preview (AC-3)
- `trackLossPreview(song, options)` -> one entry per track, in track order. `defaults` lines: `track name written as
  "<role>"`, `<n> velocities written as 1` / `as 127`, `<n> pitch bend values clamped`. `missingControllers` lines:
  `CC <n>: <k> events not in <where>` / `program change: <k> events not in <where>`; where = `the MIDI files`
  or `score.musicxml`. Empty lists print as "none".
- Dialog: list `exportLossPreview` (accessible name "Export loss preview"), per track two rows "<track>: filled with defaults: ..." and "<track>: controllers
  missing: ...".

## Loss summary (AC-4)
- key_change items -> keyNames; else target ending in `.mid` -> midi; target `score.musicxml` -> musicxml; anything else ->
  midi (no such target today). Sum = items.size().
- CLI `export`: `export_summary: midi_losses=<a> musicxml_losses=<b> key_name_changes=<c>` after the export_drop lines.
