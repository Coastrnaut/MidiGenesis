# Contract: harmony-aware themes (MG-620)

## Grammar
`FOLLOW HARMONY [<harmony> [SNAP | TRANSPOSE]]` in a TRACK block. Mode words are case-insensitive and recognised only
after an explicit harmony name. Any other identifier there: `mgl.parse.expected` ("SNAP or TRANSPOSE ...").
Canonical form: `FOLLOW HARMONY <target>` plus ` SNAP` / ` TRANSPOSE` when a mode is set.

## Compile
- Theme track (no ENGINE) with FOLLOW HARMONY: notes realized per D3/D4 (research.md); no `mgl.compile.unrealized`
  note for that FOLLOW. Engine tracks / FOLLOW TRACK: unchanged, including the note.
- Warning `mgl.compile.theme_loop` (severity warning), once per (theme, harmony), path `/themes/<i>` (or
  `/phrases/<i>`): "THEME <T> lasts <a> whole notes but harmony <H> loops every <b> whole notes, so the melody starts
  each cycle over a different chord (track '<track>')"; hint: make the theme fit the loop, or add FOLLOW HARMONY.

## Lint
- `lint.theme.loop_length` uses `themeFitsLoop` for any theme length (message unchanged for whole-bar themes).
- `lint.theme.strong_beat_chord` checks realized pitches for FOLLOW HARMONY theme tracks.

## Invariants
- No FOLLOW HARMONY on a theme track: byte-identical MIDI and score.
- Starts, durations, velocities, motif ids unchanged; pitches within 0..127.
