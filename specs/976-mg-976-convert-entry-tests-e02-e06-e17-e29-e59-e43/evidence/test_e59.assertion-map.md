# Assertion map: research.r6_e59 (MG-976)

old: tests/r6/e59/test_e59.py assertions: 35 new: tests/r6/e59/test_e59.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND); dry run if(TARGET midigenesis_ws)

Counting rule (spec annex E59, 35 sites): every `c.expect(` of the old file, the two `assert` lines of its Sim and the
Sim's `check` stub. New sources: tests/r6/e59/test_e59.cpp (fixture-fed, ids E59-*) and tests/r6/e59/test_e59_dry_run.cpp
(ids E59D-*; lint with NEW_SOURCE naming both files). Expected values are the old constants; `equivalent` rows say what
differs. HEADLINE is not overridable: the planted metric ids are the registered headline ids (m.conf ->
harmony.chord_tone_ratio, m.guard -> melody.stepwise_ratio, absent.metric -> the eight other headline ids), spec Session
2026-12-08.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 45 | Sim `check` stub (swallowed ctx.check of the recorded-sources step; the planted absent reason is carried into per-metric.json) | e59_recorded | E59-14 | equivalent |
| 55 | Sim `assert program == "midigenesis_ws" and config == "release"` | e59_dry_run | E59D-06 | equivalent |
| 65 | Sim `assert args[:3] == ["analyze", "--all", "--input"]` | e59_dry_run | E59D-07 | equivalent |
| 120 | "bounded dry run: the planted analysis has the line to bound" (now: the planted test overrides apply) | e59_dry_run | E59D-01 | equivalent |
| 133 | "bounded dry run: not_estimable without a composite in studio analyze" (D9: the step list passes --composite, so the real run has a composite primary) | e59_dry_run | E59D-02 | equivalent |
| 139 | "bounded dry run: 2 songs + 6 controls, every one scored from SMF through --input" (controls now by `lab control`) | e59_dry_run | E59D-03 | equivalent |
| 145 | "bounded dry run: per-metric rows from the real registry; recorded sets not_estimable" | e59_dry_run | E59D-04 | exact |
| 148 | "bounded dry run: six controls listed with sha256" | e59_dry_run | E59D-05 | exact |
| 156 | "E59 sizes, seeds, resamples" (through `entry describe`) | e59_primary | E59-01 | equivalent |
| 162 | "rank AUC equals stats.auc_mann_whitney" (the C++ rank AUC on the planted null case against the hand-computed 12/18) | e59_primary | E59-02 | equivalent |
| 167 | "headline list fixed by the research ruling of 2026-12-06" (through `entry describe`) | e59_primary | E59-03 | equivalent |
| 187 | "US1-1 support: every song above every control" (p_raw 0.0, mde 0.90, AUC 1.0 per generator; E59-04b splits the AUC part) | e59_primary | E59-04 | exact |
| 190 | "one registered primary p, secondary p with ids, no adjusted key" (`mg_evidence freeze result-p`) | e59_primary | E59-05 | exact |
| 191 | "controls.json (18 controls with sha256) written before the first score" (order is the step list's: lab control calls precede every analyze call in the planted listing) | e59_primary | E59-06 | equivalent |
| 194 | "every control kept as a song" (keep_song is the step list's; the analysis observes all 18 controls) | e59_primary | E59-07 | equivalent |
| 195 | "a control has the reference's tempo, metre and length" (written by `studio lab control`; controls.json carries the recorded shape) | e59_primary | E59-08 | equivalent |
| 199 | "every arm scored from SMF through --input" (argv is the step list's, checked by E59D-07; here 21 items observed) | e59_primary | E59-09 | equivalent |
| 201 | "US2-1 a directed metric whose control median beats the songs is named" | e59_primary | E59-10 | exact |
| 203 | "above-median names per generator" | e59_primary | E59-11 | exact |
| 204 | "unknown values never read as 0; descriptors reported without interval or p" | e59_primary | E59-12 | exact |
| 207 | "headline secondaries: the directed metric with known values, per generator" | e59_primary | E59-13 | exact |
| 209 | "recorded sources absent -> recorded sets not_estimable" | e59_recorded | E59-14b | exact |
| 211 | "a headline metric unknown after import stays in the list as not_estimable with its count" (all ten registered headline ids) | e59_primary | E59-15 | equivalent |
| 215 | "the AUC = 0.5 permutation is not computed" | e59_primary | E59-16 | exact |
| 218 | "US1-2 null: one generator like the songs" | e59_primary | E59-17 | exact |
| 221 | "US1-3 contrary" | e59_primary | E59-18 | exact |
| 223 | "US1-4 no composite -> not_estimable, secondaries still recorded" (D9 declared: a missing composite key is exit 5, E59-19; an emitted null composite is not_estimable with secondaries, E59-19b) | e59_primary | E59-19b | equivalent |
| 225 | "not_estimable result passes the p checks" | e59_primary | E59-20 | exact |
| 228 | "a crash is excluded and listed; its controls are not observed" | e59_crash | E59-21 | exact |
| 232 | "US2-2 one reference set per provider, never pooled" | e59_recorded | E59-22 | exact |
| 234 | "hash-mismatched plan excluded and listed" (the exclusion is the step list's; the analysis lists c4 as excluded:mgl_sha256_mismatch) | e59_recorded | E59-23 | equivalent |
| 235 | "recorded plans resampled by prompt cluster" | e59_recorded | E59-24 | exact |
| 238 | "recorded sets do not change the primary" | e59_recorded | E59-25 | exact |
| 239 | "cluster counts are the prompts present per provider, named when not 30" | e59_recorded | E59-26 | exact |
| 248 | "no network or process module imported" (the step list's imports) | e59_offline | E59-27 | equivalent |

Added checks without an old site (not counted): E59-04b (AUC split of row 187), E59-19 (D9 missing composite key, exit 5),
E59-O10-recorded.hash_mismatch / recorded.missing / recorded.unlisted / no_manifest / other_run and E59-O10-calls (row O10),
E59-C10 (condition 10, missing required key), E59-C5 (condition 5, planted raise), E59-FRZ (freeze check).

## Residual sites (docs/lab/round7/residual-python-baseline.md, e59: 61, 159, 167, 168, 172, 241)

site 61: write_smf unneeded: moved to `studio lab control` (MG-919), covered by its C++ tests and E59-08 (recorded shape)
site 159: rank_auc unneeded: moved to the E59 C++ analysis; E59-02 checks it against a hand-computed AUC
site 167: RESAMPLES unneeded: speed only, registered value used (10,000; describe check E59-01); SONGS and SEEDS of the same line go through the override file
site 168: HEADLINE unneeded: not overridable; planted metric ids are the registered headline ids (E59-03, E59-15)
site 172: corpus unneeded: the loader stays in the step list; the planted recorded block of steps.json replaces the fake corpus (E59-22..E59-26)
site 241: corpus unneeded: as site 172 (restoring the module attribute)

No residual file: every site is expressed by describe, a planted input or the moved logic's C++ test.
