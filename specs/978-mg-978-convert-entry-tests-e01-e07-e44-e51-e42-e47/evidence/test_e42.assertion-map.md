old: tests/r6/e42/test_e42.py assertions: 24 new: tests/r6/e42/test_e42.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND AND TARGET mg_evidence) (dry run: AND TARGET midigenesis_ws)

Subject: `mg_evidence entry analyze --entry E42` on recorded runs (tests/r6/e42/recorded, the old simulated parser's
planted cases as the step list recorded them; plan files class P), `entry step --entry E42 --step pair-fields` (class I,
per-record identical or different), constants through `entry describe`; the dry run is tests/r6/e42/test_e42_dry_run.cpp
(map-lint NEW_SOURCE lists both files). Counting rule (MG-966): every line of the old file with `expect(`, `assert ` or
`check(` is one site, 24 on main 1b2de14e7. Old line numbers are those of main. Expected values are hand-written
constants (the 49 tempo-flip pair ids written out from the frozen briefs).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 63 | `def check(self, *a)` stub of the simulated studio (now: no assertion, fake studio removed) | sim | E42-063 | equivalent |
| 74 | `assert config == "release" and program == "midigenesis_ws"` call shape (now: no assertion, fake studio removed) | sim | E42-074 | equivalent |
| 79 | `assert args[:2] == ["song", "create"]` at seed 20261203 (now: every recorded song create argv carries --seed 20261203, 269 calls) | perfect | E42-079 | equivalent |
| 98 | bounded dry run: the planted analysis has the BRIEFS line to bound (now: RESAMPLES overridable, BRIEFS frozen; the missing BRIEFS override is a reported gap) | dry | E42-098 | equivalent |
| 105 | bounded dry run: a check verdict (support, null or contrary) | dry | E42-105 | exact |
| 109 | bounded dry run: 2 briefs x 10 pairs observed (now: 24 x 10, BRIEFS cannot be bounded) | dry | E42-109 | equivalent |
| 112 | bounded dry run: pairs.json and agreement.json written | dry | E42-112 | exact |
| 114 | bounded dry run: two mock pipeline rows labelled mock, is_model_result False | dry | E42-114 | exact |
| 117 | never of record: manifest mode dry | dry | E42-117 | exact |
| 124 | E42 sizes: 24 briefs, five explicit fields, threshold 0.90, 10,000 resamples (now: from `entry describe`) | settings | E42-124 | exact |
| 136 | US1-1 perfect parser -> support, estimate 1, lower bound 1, 240 units in 24 clusters | perfect | E42-136 | exact |
| 139 | evidence files agreement.json and pairs.json (now: the envelope's written list) | perfect | E42-139 | exact |
| 140 | check: no p_raw, mde not_applicable | perfect | E42-140 | exact |
| 142 | US2-1 per field (7) and per class (3) with intervals | perfect | E42-142 | exact |
| 146 | US2-3 mock pipeline check labelled and kept apart; setup import, consent record, budget set (now: steps.json mock record and the recorded consent and budget argv, in order) | perfect | E42-146 | equivalent |
| 150 | mock rows never enter any rate (240 units) | perfect | E42-150 | exact |
| 154 | US1-2 ignored tempo form -> contrary naming tempo, tempo field below 0.9 | planted | E42-154 | exact |
| 158 | SC-002 tempo flips on exactly the affected pairs (now: the 49 ids written out) | planted | E42-158 | equivalent |
| 161 | US2-2 tempo fallen to the probe value counted as silent default (rate > 0) | planted | E42-161 | exact |
| 169 | US1-3 interval straddling 0.90 -> null at 10,000 resamples | planted | E42-169 | exact |
| 173 | a parse failure is scored as disagreement, never dropped (parse_failure paraphrase, agree False, rate > 0) | planted | E42-173 | exact |
| 176 | a crashed original excludes its 10 pairs: 230 units, 23 clusters, one exclusion "crash exit 3221225477" (now: the envelope's exclusions) | planted | E42-176 | exact |
| 185 | US1-4 changed set (main-07.json in the planted root) -> not_estimable before any call (now: no recorded call) | planted | E42-185 | exact |
| 191 | no network or process module imported by the analysis (now: by the step list scripts/experiments/e42/analysis.py; the C++ analysis is under the T1 allow-list) | settings | E42-191 | equivalent |

New checks without an old site: E42-F (fixture manifest), E42-B00, E42-P01 (class P probe plan equals the old
plan_text), E42-I01 (class I pair-fields rows identical per record), E42-I02 (registered-mode pair-fields with test
overrides refused, exit 7), E42-O10.* (five refusals, call log), E42-K01 (condition 10), E42-R01 (condition 5,
__raise), E42-R02 (registered mode refuses test overrides). Parked, printed only: E42-I03 (the merged step accepts a
registered-mode run of a planted folder without overrides; the ruling's refusal is a contract gap for the lead).

Residual baseline (docs/lab/round7/residual-python-baseline.md, e42, lines at the baseline's revision):
site 150: RESAMPLES unneeded: override file (tempo-defect and parse-failure-and-crash cases carry RESAMPLES 1000 in their test overrides)
site 161: RESAMPLES unneeded: override file (mild-defect case runs at the frozen 10,000, no override)
site 163: RESAMPLES unneeded: override file (restore of RESAMPLES; no module state in the new test)
