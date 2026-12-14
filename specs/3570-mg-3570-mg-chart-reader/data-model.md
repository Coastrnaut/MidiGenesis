# Data model: MG Chart reader

- **ChartDocument**: dialect; lines (decoded); title ("Untitled"); tempo (120.0); metre (4,4); seed (1); scale
  (optional sorted pitch classes); sounds (lane -> options; preview only); alias and alias kind (PART names); layers;
  patterns (ordered, unique names); sections; problems (Diagnostic, in the builder's order); finished.
- **Pattern**: name, part (lane), kind (drums | guitar | notes | anvil), metre, unit, vel, length, swing (optional),
  late, bar (cursor), bars, pump (optional), events, controls, line, span, copiedFrom.
- **WrittenEvent**: id, bar, step (in sixteenths, after unit), length, pitches, vel (clamped 1..127 with pattern vel),
  voice (main | mute | open | large | small | far), marks, line.
- **Control**: bar, step, kind (BEND DIP SWELL CC), values, line.
- **Section**: name, bars (1..200), metres per bar, tempo changes (a, b, values), swing (optional), uses, mutes,
  derived, line.
- **Use (occurrence)**: id, a, b, st, en, pattern name, flags (over loop once), up, vel, fade (two numbers),
  start (from-1), skip (bar set), line, position on the line.
- **Derive**: to lane, from lane, options (up steps min max vel later len top).
- **Diagnostic**: line (0 for song-level), span, message; `text()` gives the builder's problem line
  `line N: message   [first 90 characters of the stripped line]`.
Validation rules are the builder's (see contracts/chart-reader.md); nothing is invented.
