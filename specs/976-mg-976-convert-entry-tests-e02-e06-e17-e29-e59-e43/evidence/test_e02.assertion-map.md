# Assertion map: research.r6_e02 (MG-976)

old: tests/r6/e02/test_e02.py assertions: 36 new: tests/r6/e02/test_e02.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND); dry run if(TARGET midigenesis_ws)

Counting rule (spec annex E02, 36 sites): every `c.expect(` of the old file, the Sim's `assert` line and the Sim's
`check` stub (the Sim's closing `raise AssertionError(args)` guards unknown calls and is not an assertion; the C13
checks inside `EP.raw_table_checks` live in the shared runner helper and are not counted). New sources:
tests/r6/e02/test_e02.cpp (fixture-fed, ids E02-*) and tests/r6/e02/test_e02_dry_run.cpp (ids E02D-*; lint with
NEW_SOURCE naming both files). Expected values are the old constants; `equivalent` rows say what differs. The rewrite,
segmentation and swap functions moved to `studio mgl ablate` (MG-918), `studio analyze form-score` (MG-920) and
`studio lab perturb --kind swap`, each with its own C++ tests; their rows check that the analysis carries what those
calls recorded (spec Session 2026-12-08).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 80 | Sim `check` stub (never called by the old analysis; the C++ analysis validates every key it reads instead) | e02_primary | E02-C10 | equivalent |
| 90 | Sim `assert config == "release" and program == "midigenesis_ws"` (the step list's calls, observed in the dry run's attempts) | e02_dry_run | E02D-08 | equivalent |
| 152 | "bounded dry run: the planted analysis has the line to bound" (now: the override file MAX_UNITS 2 and `--seeds` one seed apply) | e02_dry_run | E02D-01 | equivalent |
| 170 | "bounded dry run: a primary outcome on two songs" | e02_dry_run | E02D-02 | exact |
| 176 | "bounded dry run: every ablation of both songs written and compiled by the real reproduce" (written by the real `mgl ablate`) | e02_dry_run | E02D-03 | equivalent |
| 179 | "bounded dry run: 10 realisations segmented and read by the real adherence command" | e02_dry_run | E02D-04 | exact |
| 181 | "bounded dry run: primary on 2 units; S1 absent sources not_estimable" | e02_dry_run | E02D-05 | exact |
| 185 | "never of record: mode dry" | e02_dry_run | E02D-06 | exact |
| 187 | "C13: the manifest lists the raw table's sha256" | e02_dry_run | E02D-07 | exact |
| 204 | "rewrites of <song>" (failure branch; the rewrites are `mgl ablate`'s: the recorded ablated files and their sha256 are listed, flat declares one section) | e02_rewrites | E02-R1 | equivalent |
| 207 | "rewrites: flat one SECTION without section references, THEME and REGISTER removed, loop" (as row 204) | e02_rewrites | E02-R1 | equivalent |
| 209 | "an absent element leaves the text unchanged" (`mgl ablate` not_applicable -> listed not_ablatable, never realised) | e02_rewrites | E02-R2 | equivalent |
| 211 | "segmentation: planted boundaries and recurrence" (the planted `analyze form-score` boundaries 0, 4, 8 and labels 0, 1, 0 carried) | e02_rewrites | E02-R3 | equivalent |
| 213 | "brief order relabelled; score = share of the two targets" (count right, order wrong: 0.5; the brief order itself: E02D-09) | e02_rewrites | E02-R4 | equivalent |
| 218 | "RT-C17-1 swap moves notes only" (`lab perturb` result: not_applicable -> not swappable, perturbed -> swapped) | e02_rewrites | E02-R5 | equivalent |
| 232 | "US1-1 flat loses form -> support" | e02_primary | E02-01 | exact |
| 234 | "SC-003 runner validation" (`mg_evidence freeze result-p` instead of run_experiment.validate) | e02_primary | E02-02 | equivalent |
| 236 | "SC-002 every ablated file in the manifest with its sha256, written before the first realisation" (order from the recorded listing: every `mgl ablate` precedes the first `reproduce`) | e02_primary | E02-03 | equivalent |
| 239 | "FR-009 evidence files" | e02_primary | E02-04 | exact |
| 242 | "US2 secondaries with ids" | e02_primary | E02-05 | exact |
| 246 | "off-target families per element, all equivalent" | e02_primary | E02-06 | exact |
| 250 | "manipulation and by-construction checks" | e02_primary | E02-07 | exact |
| 254 | "RT-C15-1 equal looped metrics -> separation 0.5, upheld" | e02_primary | E02-08 | exact |
| 256 | "RT-C17-1 swapped notes scored by the plan-shaped check" | e02_primary | E02-09 | exact |
| 259 | "US3-2 S1/S2 via the loader, mismatch excluded" (the loader and the no-call rule are the step list's; the analysis lists the exclusion it was given and counts one S1 unit) | e02_strata | E02-10 | equivalent |
| 262 | "seam metrics reported per ablation" | e02_primary | E02-11 | exact |
| 265 | "US1-2 identical arms -> null" | e02_primary | E02-12 | exact |
| 268 | "US1-3 reversed -> contrary" | e02_primary | E02-13 | exact |
| 270 | "US1-4 fallback sign test" | e02_primary | E02-14 | exact |
| 273 | "US2-1 THEME effect, step-down flags THEME only" | e02_primary | E02-15 | exact |
| 277 | "US2-2 key change under flat listed as an off-target effect" | e02_primary | E02-16 | exact |
| 281 | "US2-4 uncompilable ablation listed, dropped" | e02_primary | E02-17 | exact |
| 284 | "US3-1 absent sources: S1/S2 not_estimable, S3 still runs" | e02_strata | E02-18 | exact |
| 287 | "a crash excludes the realisations, listed; the pair drops (n 23)" | e02_primary | E02-19 | exact |
| 293 | "p-named keys only at p_raw" (a key scan of the result instead of splitting its JSON text) | e02_primary | E02-20 | equivalent |
| 298 | "no network or process module imported" (the step list's imports) | e02_offline | E02-21 | equivalent |

Added checks without an old site (not counted): E02-K1 (describe: N_SEEDS, ABLATIONS as registered with FOLLOW HARMONY
not ablated, MARGIN, red-team thresholds; section 2 pin), E02-C13 (C13 raw table on the crash case: schema, reference,
main-03 kept as a technical_failure row; replaces `EP.raw_table_checks`, whose E39 declaration check stays with E39's
own tests), E02-O10-recorded.hash_mismatch / recorded.missing / recorded.unlisted / no_manifest / other_run and
E02-O10-calls (row O10), E02-C5 (condition 5, planted raise), E02-FRZ (freeze check), E02D-09 (the step list's
brief_order on the main-01 sidecar as the form-score target).

## Residual sites (docs/lab/round7/residual-python-baseline.md, e02: none)

The baseline lists no E02 site. The alias sites of the old test through `MOD` are covered so:

site 198: statements, sections, flat, looped, no_theme, no_register unneeded: moved to `studio mgl ablate` (MG-918), covered by its C++ tests and E02-R1, E02-R2
site 210: segment unneeded: moved to `studio analyze form-score` (MG-920), covered by its C++ tests and E02-R3
site 212: brief_order unneeded: the function stays in the step list; the dry run checks its target on the main-01 sidecar (E02D-09)
site 213: form_score unneeded: moved to `studio analyze form-score`; E02-R4 checks the score the analysis takes from it
site 215: swap_notes unneeded: moved to `studio lab perturb --kind swap`, covered by its C++ tests and E02-R5

No residual file: every site is expressed by describe, a planted input, the dry run or the moved logic's C++ test.
