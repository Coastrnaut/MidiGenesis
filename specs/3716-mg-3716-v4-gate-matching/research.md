# Research: MG-3716

## R1 Why any add or remove failed note_count

- Decision: count against the parent's sections with a window of half the onset tolerance before each section start.
- Rationale: rebuilding the pilot pairs (084 c01/c02, 166 c01/c03) with the frozen lock binary and listing events shows
  that one added or removed note changes the first-version builder's seeded humanizer stream, so every later attack
  moves by 1-5 ticks and every velocity by a few steps. Attacks on a section's first beat (cymbal crash, hi-hat, organ
  chord, EP chord) sounded 1-2 ticks before the bar line in one version and after it in the other, moving 1-5 notes
  between sections. One-note lane-sections then changed by 100 percent.
- Alternatives: (a) round the band up to one note (rejected: contradicts the ledger acceptance "beyond 15 percent
  fails"); (b) read each note's placement section from the chart trace (rejected: MIDI inputs have no trace, and the
  check reads the exported MIDI for both kinds); (c) a full-tolerance window (rejected: a thirty-second pickup written
  one tolerance before the bar line could flip with a few ticks of jitter).

## R2 Why a re-pitched note read as moved

- Decision: pair left-over notes by onset within the tolerance, same pitch first, then any pitch.
- Rationale: 114 c02 rebuilt: the talk lane's (29279 Bb4, 29520 Ab4) became (29279 Ab4, 29520 Gb4); the old step paired
  the parent's Ab4 at 29520 with the child's Ab4 at 29279. The old tolerated-move step also required equal length and
  velocity, which humanizer velocity changes broke, so removed notes paired with same-pitch notes a beat away (166 c03:
  the clav Eb4 "moved" 962 ticks in every bar).
- Alternatives: pitch-first matching with a smaller window (rejected: still fails the re-pitch case).

## R3 Fixtures

- Decision: four original first-version funk charts (no CHART line, so the builder humanizes): v1, repitch (114 c02's
  move), add (one bass note per bar in section A; section B's crash goes from 1 tick after to 2 ticks before its bar
  line), thin (2 of 7 bass notes per bar removed, 29 percent).
- Rationale: verified with the frozen lock binary (old gates): repitch fails onset_shift, add fails note_count on the
  cymbal lane-sections, thin fails note_count on bass and shows spurious shifts.
