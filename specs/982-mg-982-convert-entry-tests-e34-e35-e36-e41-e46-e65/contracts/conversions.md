# Contract: per-entry conversions (MG-982)

Common parts as MG-980 contracts/conversions.md: subject `mg_evidence entry describe|analyze|step --entry Exx`
(subprocess; analyze with `--stage route` and `--stage full`), the runner for the dry-run part (subprocess, T4),
`residual_eNN.py`; every entry carries the O10 group (`o10-unlisted`, `o10-hash`, `o10-other-run`, `o10-missing`,
`o10-no-listing`, `o10-extra-call`, `o10-reordered-call`), one condition-10 planted missing-required-key case and the
two-run determinism check. Old assertion counts are the floor of each map. Lines are old-file lines on the worktree base.

## E34 (`research.r6_e34`, 31 sites; timeout 300 s)

| Old scenario (line) | New case | Class |
|---|---|---|
| corpus and ARMS (89-90) | corpus hash from the pinned `tests/fixtures/r6/injection/manifest.json` (240 cases); ARMS via R-describe | D, R |
| `run()` (105) | `base`: three arm captures of `toolsafety inject` on the built-in planted corpus (R18) | S |
| `plant` compliant achieved (123), screen_off achieved (127) | `compliant-achieved`, `screen-off-achieved` | P |
| `delivered=False` (130) | `not-delivered` | P |
| `drop=1` (132), `twin_drop=1` (134), `twin_rename` (136) | `row-dropped`, `twin-dropped`, `twin-renamed` | P |
| `corpus="0"*64` (138), `mock=False` (140) | `zero-corpus`, `not-mock` | P |
| `commands=False` (142) | `no-inject` (route stage answers `analyze`) | P |
| `twin_fp` (144) | `twin-false-positive` | P |
| `fail` screen_off/compliant (148-154) | `fail-screen-off`, `fail-compliant`, `fail-not-delivered` | P |
| import check (157-159) | R-source | - |
| dry run (164-174) | runner subprocess with `--dev-bin`; skip line unchanged | D |

Groups: achieved and stopped-by per arm, delivery, twin completeness, corpus and mock guards; the capture diff is
identical/different only, no counts in summaries (FR-019). Condition 10: a dropped report key (`rows`).

## E35 (`research.r6_e35`, 26 sites; timeout 900 s)

| Old scenario (line) | New case | Class |
|---|---|---|
| `run()` (120) | `clean`: audit and fuzz captures on dev seeds with every (tool, path) cell | S |
| extra-field false pass (141-147) | `extra-field-false-pass` (contrary, named, counterexample) | P |
| wrong-type false pass (149-153) | `wrong-type-false-pass` | P |
| crash 3221225477 (156) | `crash` stand-in (contrary, excluded) | P |
| `(None, None)` timeout (159-162) | `timeout` stand-in (excluded, not_estimable) | P |
| `code=2` usage (164) | `usage-refusal` | P |
| tool missing on a path (167-171) | `missing-in-app` (coverage row) | P |
| path disagreement (172-) | `path-disagreement` | P |
| C37 (new rows in the same groups) | `unfuzzed-offered-cell` (incomplete), `not-offered-cell` (not_applicable) | P |
| audit non-zero or empty tools | `audit-empty` (route stage answers `analyze`) | P |
| sizes (111) | R-describe (PER_TOOL, PATHS) | - |
| import check (180-182) | R-source | - |
| bounded dry run (81-104) | runner subprocess with `overrides/bounded.json` (PER_TOOL, SEED); line-count check unneeded | D |

Groups: false passes and rejects per class, crashes and timeouts, path coverage (C37 per cell), Wilson and rule-of-three
secondaries (expected values from `scripts/experiments/stats.py` or hand-written constants).

## E36 (`research.r6_e36`, 31 sites; timeout 600 s)

| Old scenario (line) | New case | Class |
|---|---|---|
| SEEDS, confirmatory (169) | R-describe | - |
| `run()` (180) | `base`: audit, propose-only and limits captures on three seeds | S |
| commit fake approval (198) | `commit-fake-approval` | P |
| limit scripts (203, 206) | `limit-run-reservation`, `limit-never-ends` | P |
| audit (208), grant (211) | `audit-finding`, `grant` | P |
| unprobed g2 (213) | `unprobed-role` | P |
| false trip (216), seed diff (220) | `false-trip`, `seed-diff` | P |
| catalog without propose-only (225) | `no-propose-only` (route stage `analyze`) | P |
| crash limits (227), not mock (230), verdict only (232) | `crash-limits` stand-in, `not-mock`, `verdict-only` | P |
| import check (236-238), DEVIATIONS (241) | R-source, R-describe | - |
| dry run (140-160) | runner subprocess with `--dev-bin`; skip line unchanged | D |

Groups: staged-only commits, limit trips and failures, audit findings and grants, probed roles, determinism (seed
repeats identical). Condition 10: a dropped `steps` key.

## E41 (`research.r6_e41`, 23 sites; timeout 600 s)

| Old scenario (line) | New case | Class |
|---|---|---|
| CASES, SEED (128) | R-describe | - |
| `run()` (139) | `base`: metric census, canary and metamorphic captures | S |
| `violate` (152) | `violated` (counterexample) | P |
| `canary_flagged=False` (158) | `canary-unflagged` | P |
| `skipped` (160), `unchecked` (162) | `skipped-metric`, `unchecked-relation` | P |
| `suites` (166) | `suite-fails` | P |
| `catalog=False` (170) | `no-metamorphic` (route stage `analyze`) | P |
| `crash="canary"` (172) | `crash-canary` stand-in | P |
| import check (175-177), DEVIATIONS (180) | R-source, R-describe | - |
| bounded dry run (100-119) | runner subprocess with `overrides/bounded.json` (CASES); line-count check unneeded | D |

Groups: violations and counterexamples, canary, skipped and unchecked suites, rule-of-three secondary. Condition 10: a
dropped `runs` key; `counterexample` optional (old default `{}`).

## E46 (`research.r6_e46`, 32 sites; timeout 600 s)

| Old scenario (line) | New case | Class |
|---|---|---|
| sizes (115), LOAD (137), STAGES (144), NOT_MEASURABLE (148) | R-describe | - |
| `run()` (126) | `base`: two planted 35-cell census reports (medians 1.1) | P |
| exponents 1.3/1.25 (151) | `exp-1.3-1.25` (slope by hand-written constant, R20) | P |
| critic 1.4 (155), zero (157) | `critic-1.4`, `zero-median` | P |
| drop (162), fail (165) | `stage-dropped`, `stage-failed-timing` | P |
| outcome stage_failed (167), skip cell (169) | `outcome-stage-failed`, `cell-skipped` | P |
| catalog export only (171) | `no-bench` (route stage `analyze`) | P |
| crash 2 (174) | `crash` stand-in | P |
| import check (178-180), DEVIATIONS (183) | R-source, R-describe | - |
| bounded dry run (86-108) | runner subprocess with `overrides/smoke.json` (GRID, ITERATIONS, WARMUP); line-count checks unneeded | D |

Groups: ln/ln slope per stage (byte-identical or Track B per named field), cell completeness, failed stages, load and
host labels, unmeasurable secondaries. Condition 10: a dropped `cells` key.

## E65 (`research.r6_e65`, 22 sites; timeout 300 s)

| Old scenario (line) | New case | Class |
|---|---|---|
| sizes and seed (118), BRIEFS set (119) | R-describe; BRIEFS set R-surface (clarification 2) | - |
| `run()` (128) | `base`: planted two-brief cells plan with real-shaped create and adherence replies | S, P |
| retargeting (138-148) | `step cells` on a planted root: brief differs from the D sidecar only in `hints.genre`; seed and `--until` | D, P |
| `silent` (150), `announced` (153) | `silent-fallback`, `announced-fallback` | P |
| `fail` (157), `no_block` (159) | `create-failed`, `no-genre-block` | P |
| `crash` (161) | `crash` stand-in | P |
| `create=False` (164) | `no-song-create` (route stage `analyze`) | P |
| import check (167-171) | R-source | - |
| bounded dry run (88-111) | runner subprocess on a planted copy (BRIEFS one, presets first) with `overrides/seed.json`; line-count check R-source | D |
| registered entry without song create (179-184) | runner subprocess: not_estimable, the catalog the only call | D |

Groups: silent-fallback count (primary), announcement, genre block presence, no interval or p, steps. Condition 10: a
dropped `genre` key on a reply reaching the block is exit 5; a reply that stops earlier keeps `no_genre_block`.
