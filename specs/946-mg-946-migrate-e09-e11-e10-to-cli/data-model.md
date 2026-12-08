# Data model: E09, E11 and E10 migration (MG-946)

Shared entities (recorded input, steps file, constants description, overrides block, equivalence report) are as in
specs/930-mg-930-migrate-e02-to-cli/data-model.md.

## E09

- **Composite cell**: brief, seed, status (`observed`, `no_score`, `excluded:timeout`, `excluded:exit N`), score
  (finite number, not boolean).
- **Metric values**: brief -> seed -> metric id -> value (null when unknown); briefs with no observed metrics call are
  left out of the per-metric table.
- **Metric row**: id (sorted), known, briefs_used (briefs with at least 2 known values), icc (9 places or null),
  seed_sd (9 places or null), reason (`fewer than 2 briefs with at least 2 known values`, `no variance (all known
  values equal)`).
- **Primary**: ICC(1) estimate, interval, method, n_briefs, n_seeds, seeds; sensitivity without RELATED_DROP.

## E11

- **Pool**: id `<song>-<block>`, song, seeds (SEED_BASE + offset + i, i < POOL_SIZE).
- **Cell**: pool, ranker, status (`observed`, `excluded:timeout`, `excluded:exit N`, `missing_output`),
  missing_objectives (count).
- **Candidate**: id (`cand_id`), objectives {name: oriented value or null}.
- **Pool row**: pool, top_pass {ranker: bool or null}, discordant, missingness, kendall {`a~b`: tau or null}, conflict,
  composite_top3_nondominated, random_expected.
- **Census**: by_ranker {top_pass, observed, pools, rate}, discordant count (0 by construction), conflict pools,
  top-3 totals, paper comparison {made, differences}.

## E10

- **Request**: title, preset, seed, tempo (float), key {tonic 0..11, scale lowercase}, meter [n, d], form.
- **Campaign configuration**: schema `midigenesis.campaign`, version 1, name `E10-<arm>`, evolution, jobs
  [{id `<song>-s<seed>`, evolutionSeed, request}].
- **Cell**: song, seed, arm, composite, pass_rate, known, passes, generations_run, flagged, status (`observed`,
  `excluded: ...`, `unknown: ...`), event (bool or null).
- **Raw row** (C13): unit song, comparator `random`, value (unguarded event minus random event, or null for a dropped
  song), seed, ok flag.
- **Primary**: HL estimate and interval, p_greater, n, nonzero, zeros, mde (4 places); secondaries guarded-random and
  McNemar; outcome null / support / contrary / not_estimable.
