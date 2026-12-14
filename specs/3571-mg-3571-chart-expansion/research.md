# Research: MG Chart expansion

## R1 One rules version for the corpus
- Decision: one version, `mgchart-timing/1`, equal to the builders of 2026-12-13.
- Rationale: MG-3570 research R1: the current builders rebuilt all 400 delivered files byte for byte.
- Alternatives: per-commit builder profiles (not needed; kept as the way a rules change is named).

## R2 Random draws
- Decision: `PyRandom(|SEED|)`; `randint(a, b) = a + randbelow(b - a + 1)`; per `Part.note`: one timing draw when the
  lane's looseness is non-zero, then one loudness draw per pitch when its spread is non-zero; notes placed in the
  builder's order (sections in order, after mutes, in `placed` order).
- Rationale: CPython `randint` calls `randrange`, which calls `_randbelow` once for a width of `b - a + 1`.
- Alternatives: re-seeding per lane (not what the builder does: one generator for the song).

## R3 Float ticks
- Decision: keep ticks as doubles (`at = t + step * 120`, swing, `late`, gestures at `k * n * 120 / 16`) and apply the
  builder's `int()` (truncation toward zero) where it does: `Part.note` start `max(0, int(t + dt))`, length
  `max(20, int(steps * 120))`, `cc`/`bend` ticks, tempo ticks, bend map keys.
- Rationale: the builder's notes and events are Python floats until those points; any other rounding moves ticks.

## R4 Writer order
- Decision: conductor events: title (meta 3), credit (meta 1), then `meta` in insertion order at priority 0, end of
  track at end with priority 9; lane tracks: name, then `events` at priority 1, then per pitch group (first appearance
  in the sorted note list) on at priority 3 and off at priority 2; stable sort by (tick, priority); no running status.
- Rationale: `kit.Song.save`.

## R5 Funk swing and late
- Decision: `sw = pattern swing, else section swing, else header swing`; straight when unit not in {0.5, 1, 2} or the
  pattern metre is n/8 with n divisible by 3; `at = t + swung(step, sw) * 120 + late * 120 / 100`, decided after the
  inside/stop checks on the unswung position.
- Rationale: funk `build`.

## R6 Score conversion
- Decision: one `mg::Track` per lane in lane order (channel from the lane, program 0, name = track name), notes after
  the writer's same-pitch trim (dropped below 5 ticks), controls from the lane events (CC, pitch bend as -8192..8191),
  tempo and metre map from the meta, sections from the markers; `motifId = "chart:<event id>@<occurrence id>"` for
  pattern notes, `"chart:derived@<section>"` for derived and layered notes.
- Rationale: FR-008, FR-013; occurrence-local identities let MG-3573 clone only the edited placement.
