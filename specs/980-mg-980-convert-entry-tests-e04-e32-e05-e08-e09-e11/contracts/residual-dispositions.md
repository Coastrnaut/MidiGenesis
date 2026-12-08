# Contract: residual dispositions per site (MG-980)

Sources: `docs/lab/round7/residual-python-baseline.md` (B = baseline site, line at caac7aaba) and a scan of the current
file (S = plan section 8.5 rule, line on the worktree base). Each site is either in `residual_eNN.py` (R) or an `unneeded`
map row (U) with the reason. The implementing agent re-scans at the merge-base; a new site gets a row here and in the map
(the list may grow, never shrink).

Kinds: **R-describe** residual check reading the constant through `mg_evidence entry describe` (never a copy);
**R-oracle** residual check computing the expected value with the retained independent oracle
(`scripts/experiments/stats.py`) on fixture values; **R-surface** residual check on an internal call, expressed through a
surviving surface at implement (research.md R5); **U-override** replaced by a `--test-overrides` file; **U-restore**
restore of an override (each run is a fresh process); **U-step** converted to a C++ check on an `entry step` or stage
output; **U-fixture** replaced by a planted or real-shaped fixture; **U-stats** a stats fallback patch, unneeded because the
C++ statistics module provides the method (MG-899, MG-901).

## e04 (B 9 sites; S adds reads and aliases)

| Site | Line | Kind |
|---|---|---|
| `stats.cluster_mean_t` patch | S 28, 39 | U-stats |
| `RESAMPLES` set | B 123 | U-override |
| reads `ALL_SONGS`, `TRANSFORMS`, `LEVELS`, `MU` | S 124 | R-describe |
| reads `RELATED_BY_CONSTRUCTION`, `RELATED_SOURCE` | S 126, 127, 149 | R-describe |
| `folds` call | B 128, 129 | R-surface (calibration and test halves disjoint, 12 songs, deterministic) |
| `negative_targets` call | B 131 (S 132 read of `ALL_SONGS`) | U-step (plan-stage `negatives_by_pair`) |
| `auc_row` call, `stats.auc_mann_whitney` | B 184, S 186 | R-oracle: tests/r6/e04/residual_e04.py `# site 184`, check E04-RES (decided 2026-12-08, T028/T038) |
| `mg286_plans` set and restore | B 191, 193 (S 190) | U-fixture (`mg286-corpus`) |
| `BRIEFS`, `USE_TRANSFORMS`, `LEVELS` set | B 208 | U-override (`overrides/small.json`) |
| same, restore | B 220 | U-restore |

## e32 (B 4 sites)

| Site | Line | Kind |
|---|---|---|
| `folds` call | B 168, 213, 216 | R-surface (E32 folds equal the E04 folds: compares the two entries' surfaces, never a copied list): C++ check E32-003, the E32 result's folds against an E04 result's folds, both `entry analyze` (decided 2026-12-08, T038) |
| `RESAMPLES` set | B 199 | U-override |
| reads `TYPES`, `PLANT_SEEDS`, `MU`, `D_MDE` | S 214 | R-describe |

## e05 (B 4 sites)

| Site | Line | Kind |
|---|---|---|
| `stats.binomial_exact` patch | S 27, 31 | U-stats |
| `MOD.VALID` in the fake studio | S 55 | U-fixture (validity comes from the item plan fixture) |
| reads `INVALID`, `VALID`, `PER_CLASS`, `P0` | S 92 | R-describe |
| `make_items` call | B 95, 96 | U-step (`step items` twice, byte-identical item files) |
| read `BRIEFS` | S 99 | R-describe |
| `PER_CLASS` set | B 151 | U-override |
| `PER_CLASS` restore | B 164 | U-restore |

## e08 (B 6 sites)

| Site | Line | Kind |
|---|---|---|
| `stats.binomial_exact`, `rule_of_three` patch | S 25, 34 | U-stats |
| `RETRY_WAIT` set | B 144 | U-fixture (no wait in the C++ analysis; steps.json `sleeps` is recorded only, MG-945 contract) |
| reads `N_HISTORIES`, `N_CALIBRATION`, `P0`, `SEED` | S 145 | R-describe |
| `script` call (and read `OPS`) | B 147, 147, 148 (S 149) | U-step (`step history-scripts` twice; ops checked against describe `OPS`): C++ check E08-011, 200 histories at the no-loss case's non-registered seeds (decided 2026-12-08, T038) |
| `N_HISTORIES`, `N_CALIBRATION` set | B 202 | U-override (`real-6` capture) |
| same, restore | B 214 | U-restore |

## e09 (B 1 site)

| Site | Line | Kind |
|---|---|---|
| reads `BRIEFS`, `SEEDS`, `THRESHOLD`, `RELATED_DROP` | S 105, 107 | R-describe |
| `BRIEFS`, `SEEDS` set | B 108 | U-override |
| read `SEEDS` in the seed-sequence assertion | S 127 | U-override (expected list is the override file's hand-written list) |

## e11 (B 7 sites at baseline lines 83-128; the file moved with chore C21.5)

| Site | Line | Kind |
|---|---|---|
| reads `RANKERS` | S 77, 93 | R-describe |
| `rank_cell` call | S 94 | U-fixture (each ranker's real capture fed through `entry analyze`; per-cell status in result) or R-surface if the status is not in the result |
| `census_pool` call | S 97 | U-fixture (census row in result.json) or R-surface |
| `non_dominated`, `objectives_of` calls | S 103 | R-surface |
| `pools` call (B) | S 124, 125 (B 84) | U-step (`step pools`: 48 pools of 32, main-01 seeds): C++ check E11-005, the registered design, 64 distinct main-01 seeds (decided 2026-12-08, T038) |
| `tau` call (B) | S 127 (B 86) | R-oracle (`stats.kendall_tau_b` with the old None handling) |
| `FIGURES` set (B) | S 165 (B 83) | U-fixture (`figures-set`, steps.json `figures`) |
| `FIGURES` restore (B) | S 169 (B 83) | U-restore |

Baseline totals covered: e04 9, e32 4, e05 4, e08 6, e09 1, e11 7 (31 sites); none is in neither place.

## Added by the T002 re-scan at cac9854ca

Rows added by the T002 re-scan at cac9854ca (`evidence/rescan.md`). R = scan line at cac9854ca (the section 8.5 rule,
plus `getattr`/`hasattr` on an alias and a module loaded under another name). **U-retired** (new kind, used only here): an
old check that compared the old Python module with an edited copy of itself; it has no module left to edit, the map names
the retired id and the reason.

| Site | Line | Kind |
|---|---|---|
| e04: read `GENRES` in the planted `mg286_plans` loader (added by the T002 re-scan at cac9854ca) | R 219 | U-fixture (`source-c` recorded case: the loader's corpus is recorded in the run folder) |
| e32: `getattr(mod, "RAW_TABLE_NOT_REPRESENTABLE")` (added by the T002 re-scan at cac9854ca) | R 332 | R-describe (E32-002 reads it through `entry describe`) |
| e32: `analysis.py` text read with the declaration stripped, loaded as `old`; `old.RESAMPLES` set; `hasattr(old, ...)` read (added by the T002 re-scan at cac9854ca) | R 336-342 | U-retired (`E32-c35-stripped-module`: the C++ constant is used only by the describe table, e32.cpp:43, :69; old and new result bytes compared by research.r7_equiv_e32). Decided 2026-12-08 (T039): covered by research.r7_equiv_e32, which sets the oracle's RESAMPLES to 200, passes RESAMPLES 200 to the new side and compares the results (minus `overrides`) on every planted case, and checks RAW_TABLE_NOT_REPRESENTABLE in its describe census; live C++ check E32-C35 (the declared reason never enters result.json) for old line 348 |
| e11: read `RANKERS` in the C28 pool fixture (added by the T002 re-scan at cac9854ca) | R 122 | R-describe (E11-003) |
| e11: `rank_cell` call in the C28 pool fixture (added by the T002 re-scan at cac9854ca) | R 139 | U-fixture (C28 captures planted per ranker; E11-C28-keys, E11-C28-observed) |

## Decisions 2026-12-08 (T028, T029, T038, T039; lead's ruling: the recommended option, conservative where an oracle, registration or no-peek rule is involved)

Lead decision 2026-12-08 (reversible): one residual file only, `tests/r6/e04/residual_e04.py` (R-oracle, the e04
`auc_row` / `stats.auc_mann_whitney` site): the statistic comes only from scripts/experiments/stats.py, constants only from
`mg_evidence entry describe --entry E04`; it reads the cases.json and AUC rows of the recorded found-noisy run that
test_e04.cpp hands it and prints `residual_e04: OK checks=<n>`; test_e04.cpp runs it as `python -I` (output passed
through, one check E04-RES in group `analysis`). Every other R-* row is a C++ check: R-describe rows through
`entry describe` (E04-001/002, E32-001/002, E05-001, E08-001, E09-006/007, E11-003), R-surface rows through `entry
analyze` results (E04-021, E11-C21-front, E32-003), R-oracle e11 `tau` through hand-written expected values (E11-046,
justified in evidence/rescan.md). U-step rows not exercised before are now checks: E08-011 (`entry step --step
history-scripts`, twice, 200 histories at the no-loss case's non-registered seeds) and E11-005 (`entry step --step
pools`, the registered design, no overrides: a pure read of the constants, no registered input). No new residual file for
e32, e05, e08, e09 or e11. The e32 C35 stripped-module edit is recorded as covered by research.r7_equiv_e32 (row above);
its live part is E32-C35. Every baseline site keeps its map line (`site <line>: <name> unneeded: <reason>`, or for e04
site 184 the residual file's `# site 184: auc_row`).
