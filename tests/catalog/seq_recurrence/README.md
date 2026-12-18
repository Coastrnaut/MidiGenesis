# MG-3643 fixtures: recurrence by transposed sequence (`seq_recurrence`)

The CTest `catalog.mg3643_seq_recurrence_fixtures` (program `seq_recurrence_check fixtures ROOT`) reads every `*.notes`
file in this folder and in `research/`. For each lead it replaces bars 5..8 with the engine's output (default
parameters, seeds 1..5, catalogue fixture context: D minor, 128 BPM, 4/4, i-VI-III-VII, register 60..91) and requires:

- the lane's recurrence term (`melody.motif_recurrence`) rises, and
- the normalised lead interval entropy (`melody.interval_entropy`, 13 bins, bits / log2(13)) falls by at most 0.2
  (owner decision 160),

both computed from the engine's melody metrics on the lane's top line (highest note per onset), as CHART does.

## Dev fixtures (this folder)

Synthetic leads written for this feature (no chart, song or private data): `stepwise.notes`, `arch_leaps.notes`,
`wide.notes`. Format: one note per line, `start duration pitch velocity`, 480 ticks per beat, 8 bars; `#` lines are
comments.

## Research's fixtures: slot `research/`

Research's fixtures and checks go in `tests/catalog/seq_recurrence/research/` and are used as given (AC-4): they are never
edited to pass. A fixture in `.notes` form runs with the rule above; fixtures in another form, or research's own checks,
get an adapter in `seq_recurrence_check` that reads them unchanged. A failing research fixture fails the CTest and is
reported to the lead.

## Measured results (dev fixtures)

Defaults, bars 5-8 replaced, seeds 1..5 (catalog.mg3643_seq_recurrence_fixtures):

| fixture | recurrence before | after (min..max over seeds) | entropy before | entropy drop (max) |
|---|---|---|---|---|
| stepwise | 0.0000 | 0.0556..0.3333 | 0.5391 | -0.0115 (entropy rose on every seed) |
| arch_leaps | 0.0000 | 0.0645..0.3871 | 0.8087 | +0.0855 |
| wide | 0.0000 | 0.0606..0.3636 | 0.7778 | +0.0393 |

All 15 cases raise recurrence; the largest entropy drop is 0.0855, inside the 0.2 limit.
