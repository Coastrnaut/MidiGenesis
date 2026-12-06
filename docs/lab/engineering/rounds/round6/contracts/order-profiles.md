# Order-profile catalogue (frozen)

Feature MG-702 (R6-057). Frozen before any album experiment runs: its sha256 is recorded in
`order-profiles.frozen.json`, and `governance.r6_order_profiles_frozen` fails when this text changes without a
complete deviation entry, when a registered result of a guarded album experiment (E31, E32) predates the freeze
record, or when the profiles listed here and the profiles the program accepts differ.

An order profile scores the tracks of an album in one order from their readings (energy, tempo, key; measured from
the song version, or planned when a track has none). A lower score is better. A profile is always chosen explicitly
(`--order-profile NAME` on `midigenesis_ws studio album arc`); there is no default, and without a profile nothing is
scored (`no profile chosen`). Scores are guards and descriptions, never quality judgements.

## Profiles

### `classic-v1`

Number of failures of the classic order rules: opener_strongest, energy_alternates (per step), tempo_peak_interior,
closer_calmer, closer_not_weakest, neighbours_distinct (per pair). The rules are the MG-629 classic arc rules that
depend on the order (the tempo band and key set rules do not depend on the order and are not part of the score).

### `rise-v1`

Number of steps whose energy falls by more than the margin (album `margin`, default 0.05).

### `arch-v1`

With p the first highest-energy position: steps before p that fall by more than the margin, plus steps after p that
rise by more than the margin, plus 1 when p is the first or last position of an album of 3 or more tracks.

## Baseline and percentile

- Orders compared: every order of the album's tracks when the album has at most 8 tracks (720 orders for 6, 40,320
  for 8); above 8, 10,000 orders drawn by Fisher-Yates shuffles from the portable seeded generator, seed 20261203
  unless `--seed N` is given (the seed is reported).
- Percentile = 100 x (orders scoring worse + half the orders scoring equal, the observed order included) / orders
  compared. A high percentile means few orders score better than the album order. With 0 orders the percentile is
  null.
- The report lists the score distribution (score -> number of orders); its counts sum to the orders compared.

## Changes

A change to this text after the freeze needs a deviation entry in `order-profiles.frozen.json` (date, reason, old
sha256, new sha256, experiment reference) and is reported as a deviation by every album experiment that used the
catalogue.
