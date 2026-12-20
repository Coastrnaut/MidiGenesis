# Research: MG-1010

## R1 Independent reading
- Decision: read the oracle's `--dump` JSON (format, division, tracks of events with `kind`, `ch`, `key`, `vel`,
  meta `type`/`data`).
- Rationale: MG-861's reader shares no code with the exporter; the R8F06-AC04 text requires reading the file, not plan
  metadata. Probe: pop at `--tempo 100` gives one meta 81 with data `0927c0` (600000 us = 100 BPM).
- Alternatives: the CLI's own `score_notes`/project file (rejected: generator self-report).

## R2 Tempo
- Decision: first tempo = meta 81 at tick 0 on any track (BPM = 60e6 / us, three decimals); absent → 120.000 marked
  `default (no tempo event)`; count of further tempo events recorded.
- Alternatives: average tempo over time (rejected: hides the requested-vs-set mismatch).

## R3 Scale membership
- Decision: pitch class (key mod 12) against the requested tonic + mode intervals: major 0 2 4 5 7 9 11, minor
  0 2 3 5 7 8 10, dorian 0 2 3 5 7 9 10, phrygian 0 1 3 5 7 8 10, lydian 0 2 4 6 7 9 11, mixolydian 0 2 4 5 7 9 10,
  locrian 0 1 3 5 6 8 10, harmonic_minor 0 2 3 5 7 8 11. Note-on with vel > 0 on ch != 9 counts as pitched; ch 9 as
  drums.
- Alternatives: key-estimation (Krumhansl) (rejected for the baseline: a judgement, not a deviation from the request).

## R4 Out-of-scale listing
- Decision: `NAME:count` joined by `;`, ordered by pitch class, sharp names (C# D# F# G# A#); empty → `-`.

## R5 Staged acceptance
- Decision: committed status.tsv with AC04 `measured` (record name), AC05/AC06 `not evaluated` with the spec reasons;
  the driver checks it so a later edit claiming a pass without a session record fails review (rows marked
  `needs_review` for Q-R8-2 sign-off).

## R6 Meter, bars, sections and roles (2026-12-20)
- Decision: bar positions from ticks and time-signature events (meta 0x58: numerator, log2 denominator), ticks per bar
  = division x 4 x N / D; a time-signature event starts a new bar. Markers (0x06) give section starts and labels,
  track names (0x03) give role labels; section content is the count of pitched note-ons inside it, from the notes.
  Probe on the slot build: `generate --preset pop --meter 7/8` writes `07031808` (7/8) and markers `intro`, `verse1`, ...
- Rationale: the review asked for bar count and roles against the requested sections; positions and content from the
  file's events keep the measurement independent of the plan; labels alone never count as content.
- Alternatives: reading the project file's sections (rejected: generator self-report); inferring sections from
  note density (rejected: a judgement, not a deviation from the request).

## R7 Modulation (2026-12-20)
- Decision: not requestable (`generate` takes one `--key`); recorded `not evaluated` in status.tsv, needs review.
- Alternatives: an MGL or chord-plan workaround (rejected: not the generator's request path, would test something else).
