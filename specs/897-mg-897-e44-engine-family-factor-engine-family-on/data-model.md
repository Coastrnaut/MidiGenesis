# Data Model: MG-897

## EngineFamily

`declared | primary | alternate | contrast` (contract order). Name <-> value; unknown names are refused.

## FamilyCounts (per realisation)

| field | meaning |
|---|---|
| engine_cells | non-muted ENGINE cells compiled |
| substituted | cells realised with the family's pick |
| kept_declared | cells whose pick equals the declared engine or that have no pick (0 for `declared`) |
| fallback | substituted cells that fell back in at least one section (MG-636) |
| authored_cells | THEME and PHRASE cells (unchanged notes) |

Invariant: for a non-declared family, substituted + kept_declared = engine_cells.

## E44 row (additions)

`family` (name), `counts` (FamilyCounts), beside song, seed, status, piece_sha256 and metric values.

## E44 secondary.families

`families`, `seeds`, `songs`, `planned_rows` (480), `expected_rows`, `observed_rows`, `clusters` (24),
`per_family[name]`: `counts` (summed), `observed`, `planned`, `distinct_realisations`, `per_song[song]`
(kept_declared, fallback, authored_cells).
