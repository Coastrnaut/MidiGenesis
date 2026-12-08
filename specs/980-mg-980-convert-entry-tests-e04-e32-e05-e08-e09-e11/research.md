# Research: MG-980 entry-test conversion (e04, e32, e05, e08, e09, e11)

All decisions are reversible lead defaults of the 2026-12-07 autonomous run (the conservative option where a no-peek or
registration rule is involved).

## R1 One CTest name per entry, residual as a subprocess step

- Decision: `research.r6_eNN` stays the only name; the C++ program runs `python -I residual_eNN.py --evidence <exe>` and
  maps its `residual_eNN: OK checks=<n>` line to one check group (each residual check keeps its own map row).
- Rationale: T2 (no name added or removed, gate regexes unchanged); the plan says "the converted and residual tests
  together keep the CTest name and verdict of the old file".
- Alternatives: a second CTest `research.r6_eNN_residual` (rejected: changes `ctest -N`, needs an ADDED list in
  props-compare and a new gate regex).

## R2 OK-line rule

- Decision: keep `PASS_REGULAR_EXPRESSION "r6_eNN: OK"`; the program prints `r6_eNN: OK checks=<n>` only after every check
  and the residual step held; add `FAIL_REGULAR_EXPRESSION "FAIL "` as the one declared property difference.
- Rationale: CTest ignores the exit code when a pass expression is set; the FAIL expression makes a printed failure fail
  the test even if an OK line from a sub-step is printed too. Planted failing cases (the mutation cases) prove the program
  does not pass silently.
- Alternatives: no FAIL expression (kept as fallback if research rules T2 forbids property additions).

## R3 Fixture layout and manifest

- Decision: `tests/r6/eNN/fixtures/recorded/<case>/` run folders realised by the MG-975 kit layout; `overrides/<case>.json`
  for test-mode overrides; `MANIFEST.json` (`mg.r7.entry_fixtures/1`, data-model.md) with sha256, class and origin per
  file; real-shaped captures also appended to `tests/r6/r7/recorded-fixtures.json` for regeneration.
- Rationale: 6.4 condition 1 (pinned, regenerated), 5.5 (class recorded), O10 (listing, hash, run id per file).
- Alternatives: one flat folder per entry (rejected: planted variants of the same call collide).

## R4 Module-attribute sets become override fixtures where declared overridable

- Decision: sets of constants that `entry describe` marks overridable (E04 LEVELS, USE_TRANSFORMS, BRIEFS, RESAMPLES; E32
  RESAMPLES; E05 PER_CLASS; E08 N_HISTORIES, N_CALIBRATION; E09 BRIEFS, SEEDS) become override files, map rows `unneeded`
  naming the file; restore lines (`mod.X = original`) are `unneeded` (each run is a fresh process). Sets of constants not
  overridable stay residual or are shown unneeded with the reason (E08 RETRY_WAIT: the C++ analysis never sleeps; the
  steps.json `sleeps` count is recorded only, MG-945 contract).
- Rationale: FR-010; the M5 ruling that registered mode refuses overrides and test mode records them.

## R5 Internal calls

- Decision: an internal call whose computation an `entry step` or a stage output exposes converts to a C++ check on that
  output (E05 `make_items` -> `step items` twice byte-identical; E08 `script` -> `step history-scripts`; E11 `pools` ->
  `step pools`; E04 `negative_targets` -> plan-stage `negatives_by_pair`). A call with no surviving surface (E04 `folds`,
  `auc_row`; E32 `folds`; E11 `tau`, `rank_cell`, `census_pool`, `non_dominated`, `objectives_of`) stays residual; where
  the expected value needs a statistic, the residual computes it with the retained independent oracle
  (`scripts/experiments/stats.py`, parity oracle per T4), never with the C++ code under test.
- Open item for research (non-blocking, reported in the hand-back): after MG-960..965 removes `analysis.py`, a residual
  assertion on an internal call must target a surface that survives (describe, step, the thin step script). The default is
  to express it through `entry describe` or a stage output at implement; if none exists, the site is listed in the
  equivalence report as "residual until removal" and the removal feature carries its replacement C++ test (plan rule:
  moved logic gets new C++ tests).

## R6 E08 bounded real capture

- Decision: capture 6 histories and 3 calibration rounds (overrides) on a planted root with D songs at the song paths;
  pinned replies; volatile pointers only timing/clock and `environment`; regeneration registered only
  `if(TARGET midigenesis_ws)`.
- Rationale: lead ruling "E08 bounded real-studio run on dev inputs, replies kept as sha256 fixture"; 5.5.

## R7 E11 shared attribute file (C28)

- Decision: the attribute file that C28's test reads (lab rank candidate and seed attributes, pool form) is one committed
  file under `tests/r6/e11/fixtures/`, referenced by both tests' registrations; never copied. The four existing
  `lab-rank-dev-*.json` captures stay byte-unchanged (6.2 item 6) and join the regeneration registry.
- Rationale: lead ruling "E11 attribute-file test shared with C28".

## R8 E32 without dry run

- Decision: the converted E32 test keeps the old scope (simulated path only); the route-missing `not_run` record is a
  fixture case. No runner dry run is added until the route items exist (tests/r6/e32/README.md).
- Rationale: T2 (same verdict, same scope); adding a dry run would change what the test checks.

## R9 Holdout token

- Decision: committed fixtures use `@HOLDOUT@`, expanded at run time to a planted stand-in folder under the work dir; the
  MG-966 `governance.r7_tests_no_holdout_names` covers the fixture folders.
- Rationale: brief and 6.3 holdout row.

## R10 Estimate

- Decision: 2.75 h, no split (rule 7: only features over 3 h split).
