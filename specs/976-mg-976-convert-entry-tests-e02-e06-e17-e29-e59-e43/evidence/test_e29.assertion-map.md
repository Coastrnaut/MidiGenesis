# Assertion map: research.r6_e29 and research.r6_e29_dry_run (MG-976)

old: tests/r6/e29/test_e29.py assertions: 39 new: tests/r6/e29/test_e29.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND); dry run if(TARGET midigenesis_ws)

Counting rule (spec annex E29, 39 sites): every `c.expect(` of the old file (33, the `EP.raw_table_checks` call counted
once) and the six `assert` lines of its simulated host. New sources: tests/r6/e29/test_e29.cpp (fixture-fed, ids E29-*)
and tests/r6/e29/test_e29_dry_run.cpp (ids E29D-*; lint with NEW_SOURCE naming both files). Expected values are the old
constants. The planted traces follow the old host's rules (repair fixes one failed note check per evaluation, resample
draws a new realisation, O stops at the first failure, the seam check, identical L and R, the crash key); the old host's
per-(brief, seed) note outcomes came from Python's `random.Random(f"{brief}|{seed}")` with share 0.35 satisfied, the new
ones from the first two bytes of sha256("brief|seed") below 90 of 256 (no Python RNG in a test program), so the rows
whose condition is unchanged are `exact` and the outcome-generating input differs only in its draws. Overrides:
SONG_IDS (eight briefs) and CASES 6, both overridable through `entry describe`. The six host `assert` lines checked the
step list's calls (release builds, export arguments, the call verbs, a kept `.mid` per run); the step list now makes
those calls, so they are checked on the real calls of the bounded dry run (E29D-08, E29D-10..13).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 58 | Sim `keep_song`: `assert Path(path).suffix == ".mid" and Path(path).is_file()` (a kept SMF per run: manifest song count) | e29_dry_run | E29D-08 | equivalent |
| 65 | Sim `workspace_import`: `assert config == "release"` (setup attempts of the real run) | e29_dry_run | E29D-10 | equivalent |
| 101 | Sim `studio`: `assert config == "release" and program == "midigenesis_ws"` (call attempts of the real run) | e29_dry_run | E29D-11 | equivalent |
| 105 | Sim export: `--format mid` and `--branch auto/run-*` (export calls of the real run) | e29_dry_run | E29D-12 | equivalent |
| 107 | Sim export: `assert out.is_dir()` (the real studio refuses a missing folder; one song kept per run) | e29_dry_run | E29D-08 | equivalent |
| 131 | Sim: `assert args[:2] == ["auto", "curve"]` (every studio call is auto run/log/curve or the export) | e29_dry_run | E29D-13 | equivalent |
| 174 | "registered design: 24 briefs, budget 12/24, best-of-12, 48 cases" (through `entry describe`) | e29_primary | E29-01 | equivalent |
| 181 | "US1-1 L reaches satisfaction earlier: support" (estimate > 0, p < 0.05, n 8, census k >= 5) | e29_primary | E29-02 | exact |
| 184 | "primary carries method, 95% interval and MDE" | e29_primary | E29-03 | exact |
| 186 | "result tables and traces written" (the five tables and traces.jsonl: the record's `written` list) | e29_primary | E29-04 | equivalent |
| 190 | "anytime curves: best-so-far is monotone per arm" | e29_primary | E29-05 | exact |
| 193 | "O is 12 single runs per cell at seeds s..s+11" (the calls are the step list's; traces.jsonl holds 12 O evaluations in each of the 24 cells) | e29_primary | E29-06 | equivalent |
| 197 | "US2-3 stop-rule table has the 13 registered rules" | e29_primary | E29-07 | exact |
| 200 | "US2-3 10% rerun census reproduces the traces" (3 of 3) | e29_primary | E29-08 | exact |
| 202 | "failed-constraint cases: L restores by round 2, per-round shares" | e29_primary | E29-09 | exact |
| 206 | "FR-009 one kept song per realised run" (keep_song is the step list's: the real run's song count) | e29_dry_run | E29D-08 | equivalent |
| 209 | "FR-006 objective-seam-ids.json beside the result lists the seam ids and the guard ids" | e29_guards | E29-11 | exact |
| 212 | "guard report without loop seam ids" | e29_guards | E29-12 | exact |
| 214 | "fault counts per code; recorded stratum not_estimable without sources (US3 AS1)" | e29_primary | E29-13 | exact |
| 217 | "secondaries L-R, L-G, L-S and the McNemar test carry one raw p each under an id; no adjusted value" | e29_primary | E29-14 | exact |
| 222 | "US1-2 equal AUC: null with MDE" | e29_primary | E29-15 | exact |
| 225 | "US1-3 O above L: contrary" | e29_primary | E29-16 | exact |
| 227 | "US1-4 census k < 5: not testable" | e29_primary | E29-17 | exact |
| 230 | "US1-5 no studio auto run: not_estimable with coverage" (the step list's early `no_command` record) | e29_primary | E29-18 | exact |
| 235 | "US2-1 a seam id read by the loop is listed and dropped from the guard report" | e29_guards | E29-19 | exact |
| 240 | "US2-2 identical L and R traces are by_construction" | e29_primary | E29-20 | exact |
| 243 | "US2-4 a crash is excluded and listed" (the exclusion list is the step list's; the analysis lists main-02 seed 2 arm L as excluded in coverage) | e29_crash | E29-21 | equivalent |
| 246 | C13 `EP.raw_table_checks(..., failed=["main-02"])` (raw.json written with schema mg.multiverse.raw/1, the failed brief a technical_failure row, the preregistered specification (seed mean, Wilcoxon: Hodges-Lehmann of the per-brief seed means) equal to the frozen estimate to 1e-12; the old with/without-table identity is the step list's write, the C++ analysis always writes it) | e29_crash | E29-22 | equivalent |
| 252 | "US3-2 sha256 mismatch excluded and listed" (the exclusion record is the step list's; the stratum lists c3) | e29_recorded | E29-23 | equivalent |
| 254 | "US3-3 ITT and per-protocol counts apart, labelled with model and date" | e29_recorded | E29-24 | exact |
| 260 | "no network or process module imported" (the step list's imports) | e29_offline | E29-25 | equivalent |
| 275 | "bounded dry run: the analysis has the line to bound" (now: the planted SONG_IDS override applies) | e29_dry_run | E29D-01 | equivalent |
| 285 | "bounded dry run: an outcome word" | e29_dry_run | E29D-02 | exact |
| 290 | "one brief: only the census can make it not_estimable" | e29_dry_run | E29D-03 | exact |
| 294 | "bounded dry run wrote {f}" (five files) | e29_dry_run | E29D-04 | exact |
| 296 | "every arm ran on the real studio auto commands" | e29_dry_run | E29D-05 | exact |
| 300 | "O holds 12 realisations" | e29_dry_run | E29D-06 | exact |
| 302 | "never of record: mode dry" | e29_dry_run | E29D-07 | exact |
| 304 | "FR-009 one exported song kept per realised run" | e29_dry_run | E29D-08 | exact |

Added checks without an old site (not counted): E29-O10-recorded.hash_mismatch / recorded.missing / recorded.unlisted /
no_manifest / other_run and E29-O10-calls (row O10), E29-C10 (condition 10: an `auto run` result without `run`, exit 5
naming the key and file; the old analysis raised KeyError there, condition 5), E29-C5 (the planted raise hook),
E29-FRZ (freeze check).

Mutation proof (evidence/mutants-e29.txt, log evidence/e29.mutation-log.txt): one inverted planted input per group.
The old dry run was started by a `--dry` argument that mutation-run.cmake does not pass; its `dry` line therefore
replaces the trigger condition with one that is true and appends the inverted bound, so the old side runs its dry run
with two briefs bounded and one planted (fails); the `e29-dry-base` baseline's old side runs the non-dry old test.

## Residual sites (docs/lab/round7/residual-python-baseline.md, e29: 135, 147, 175, 176)

site 135: corpus unneeded: the recorded-sources check stays in the step list (corpus.py); its absent record is planted in steps.json (E29-13)
site 147: corpus unneeded: the planted recorded block of steps.json (rows c1 bindable, c2 unbindable, c3 excluded) replaces the fake corpus (E29-23, E29-24)
site 175: SONG_IDS unneeded: override file (eight briefs; describe check E29-01)
site 176: CASES unneeded: override file (CASES 6 is overridable through `entry describe`; E29-09 checks n = 6)

No residual file: every site is expressed by describe, the override file or a planted input.
