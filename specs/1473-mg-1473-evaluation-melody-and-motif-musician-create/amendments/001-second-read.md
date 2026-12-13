# Amendment 001: second read (lead, 2026-12-13 01:02)

- Every amount 0: the notes come back exactly. Varied notes keep their durations (no cut at the bar line).
- A note the variation pushes out of its bar (an anticipation moved onto the bar line) is kept as it was (matched by id).
- A rebuilt bar keeps its own velocities.
- The command refuses drum tracks, bars past the end of the song and selections over a locked section, and names an
  assumed key.
- Tests: `core.melody.restyle_bars_keeps_relations` checks 4-7; `cli.restyle` parts 3-4. Written and compiled, not run.
