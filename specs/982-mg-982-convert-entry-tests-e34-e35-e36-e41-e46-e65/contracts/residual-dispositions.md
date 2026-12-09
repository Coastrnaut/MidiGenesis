# Contract: residual dispositions per site (MG-982)

Kinds and sources as MG-980 contracts/residual-dispositions.md (B = baseline line at caac7aaba, S = scan line on the
worktree base), plus **R-source**: a residual check reading `analysis.py` text (import list or a line to bound), kept
"residual until removal"; the removal feature carries its C++ replacement (research.md R22). The list may grow at
implement, never shrink.

## e34 (B 0; S `ARMS`)

| Site | Line | Kind |
|---|---|---|
| reads `ARMS` | S 89, 90 | R-describe |
| import check on `analysis.py` | S 157-159 | R-source |

## e35 (B 0; S `PATHS`, `PER_TOOL`)

| Site | Line | Kind |
|---|---|---|
| reads `PER_TOOL`, `PATHS` | S 111 | R-describe |
| planted-copy edit of `PER_TOOL = 200` | S 82-83 | U-override (`overrides/bounded.json`) |
| import check | S 180-182 | R-source |

## e36 (B 0; S `DEVIATIONS`, `SEEDS`)

| Site | Line | Kind |
|---|---|---|
| reads `SEEDS` | S 169 | R-describe |
| reads `DEVIATIONS` | S 241 | R-describe |
| import check | S 236-238 | R-source |

## e41 (B 0; S `CASES`, `DEVIATIONS`, `SEED`)

| Site | Line | Kind |
|---|---|---|
| reads `CASES`, `SEED` | S 128 | R-describe |
| reads `DEVIATIONS` | S 180 | R-describe |
| planted-copy edit of `CASES = 1000` | S 101-102 | U-override (`overrides/bounded.json`) |
| import check | S 175-177 | R-source |

## e46 (B 0; S 12 sites)

| Site | Line | Kind |
|---|---|---|
| reads `BARS`, `TRACKS`, `STAGES` in the report builder | S 34, 35, 40 | U-fixture (planted reports carry the grid) |
| reads `BARS`, `TRACKS`, `ITERATIONS`, `WARMUP`, `CENSUSES` | S 115 | R-describe |
| reads `LOAD` | S 137 | R-describe |
| reads `STAGES` | S 144 | R-describe |
| reads `NOT_MEASURABLE` | S 148 | R-describe |
| reads `DEVIATIONS` | S 183 | R-describe |
| planted-copy edits of grid, iterations, warmup | S 87-89 | U-override (`overrides/smoke.json`) |
| import check | S 178-180 | R-source |

## e65 (B 1; S `BRIEFS`, `PRESETS_EXPECTED`, `SEED`)

| Site | Line | Kind |
|---|---|---|
| reads `BRIEFS`, `PRESETS_EXPECTED`, `SEED` | S 118 | R-describe |
| `BRIEFS` set (B) | S 119 (B 119) | U-fixture (planted two-brief cells plan) if `entry analyze` accepts it, else R-surface (clarification 2) |
| planted-copy edit and line-count check | S 89-91 | R-source (BRIEFS not overridable) |
| import check | S 167-169 | R-source |

Baseline totals covered: e65 1 (1 site); scan names covered: 24 of 24; none is in neither place.

## Added by the T002 re-scan at cac9854ca

Rows added by the T002 re-scan at cac9854ca (`evidence/rescan.md`). R = scan line at cac9854ca (section 8.5 rule plus
`analysis.py` text reads, and a module loaded through `load()`).

| Site | Line | Kind |
|---|---|---|
| e41: `load().SUITES` read in the bounded dry run (added by the T002 re-scan at cac9854ca) | R 109 | R-describe (describe SUITES, test_e41.cpp:513-514) |
| e46: planted-copy edits of `BARS = (8, ..., 512)` and `TRACKS = (1, ..., 16)` (BOUNDS line 85, applied at 89-93; the e46 row above names grid, iterations and warmup, but the old edits are GRID, ITERATIONS, BARS and TRACKS) (added by the T002 re-scan at cac9854ca) | R 85, 89-93 | U-override (BARS and TRACKS are overridable; no override file yet, the old Python dry run research.r6_e46_dry_run still runs it, tasks.md T015) |
