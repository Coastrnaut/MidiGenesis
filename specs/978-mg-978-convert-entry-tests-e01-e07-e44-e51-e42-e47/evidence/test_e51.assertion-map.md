old: tests/r6/e51/test_e51.py assertions: 27 new: tests/r6/e51/test_e51.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND AND TARGET mg_evidence) (dry run: AND TARGET midigenesis_ws)

Subject: `mg_evidence entry analyze --entry E51` on recorded runs (tests/r6/e51/recorded, the old simulated studio's
planted scenarios as the step list recorded them), constants through `entry describe`; the dry run is
tests/r6/e51/test_e51_dry_run.cpp (map-lint NEW_SOURCE lists both files). Counting rule (MG-966): every line of the old
file with `expect(`, `assert ` or `check(` is one site, 27 on main 1b2de14e7. Old line numbers are those of main.
Expected values are hand-written constants (Wilson bounds of 14/14 written out, pid the first rg. passage).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 46 | `def check(self, *a)` stub of the simulated studio (now: no assertion, fake studio removed) | sim | E51-046 | equivalent |
| 53 | `assert program == "midigenesis_ws" and config == "release"` call shape (now: no assertion, fake studio removed) | sim | E51-053 | equivalent |
| 78 | frozen settings: test split, nine rules, 0.90 bar, 10,000 resamples, seed, 24 songs x 3 seeds, LIMIT None (now: from `entry describe`) | settings | E51-078 | exact |
| 93 | US1-1 perfect product: precision = recall = 1 for all nine rules | perfect | E51-093 | exact |
| 95 | US1-1 Wilson bounds from the observed counts (now: tp 14 and the hand-computed bound 0.7846891972623643) | perfect | E51-095 | equivalent |
| 96 | US1-1 outcome support or null, reason not starting with "rule" | perfect | E51-096 | exact |
| 100 | US1-3 both controls outside the passing range, strict present | perfect | E51-100 | exact |
| 102 | disagreements.json written with counts and songs | perfect | E51-102 | exact |
| 104 | cad.type from the MGL file (--input), voice rules from --notes (now: on the recorded calls' argv) | perfect | E51-104 | equivalent |
| 108 | cad.type per subtype HC and PAC present, HC recall 1 | perfect | E51-108 | exact |
| 110 | three-way agreement per rule: agree == candidates > 0 | perfect | E51-110 | exact |
| 112 | mde not_applicable and no p_raw | perfect | E51-112 | exact |
| 116 | US1-2 a missed rule fails (contrary) and is named | planted | E51-116 | exact |
| 122 | US1-3 PASS = 0: a control inside the passing range voids the scoring (now: PASS through the case's test overrides) | planted | E51-122 | equivalent |
| 125 | missing theory commands -> not_estimable after one call (now: one recorded call) | planted | E51-125 | exact |
| 135 | US2-1 planted product false positive is a product_error | planted | E51-135 | exact |
| 136 | US2-1 counted in disagreements.json | planted | E51-136 | exact |
| 140 | `def check(self, doc, version=1)` of the blind reference stub (now: no assertion, recorded reference findings without vl.range) | sim | E51-140 | equivalent |
| 141 | `real_ref().check(doc, ...)` inside the blind reference stub (now: no assertion, as 140) | sim | E51-141 | equivalent |
| 148 | US2 a planted reference miss is a reference error, reference vl.range recall 0 | planted | E51-148 | exact |
| 150 | `mod.category(...)` definition_difference (now: covered through the per-unit categories of disagreements.json in E51-135/E51-148, and the planted finding without rule_id analysed as the old script did; the function is internal to tools/evidence/entries/e51.cpp) | planted | E51-P02 | equivalent |
| 153 | kappa on a hand-computed 2x2 table is 0.5 (now: the LIMIT = 2 planted run analyses with its kappa written; the formula is internal to e51.cpp) | planted | E51-P01 | equivalent |
| 154 | kappa of perfect agreement is 1 (now: written kappa estimate 1.0 for every rule on the perfect run) | perfect | E51-154 | exact |
| 159 | no network or process module imported by the analysis (now: T1 allow-list, governance.r7_test_oracle_allowlist) | settings | E51-D01 | equivalent |
| 172 | bounded dry run: the planted analysis has each line to bound (now: each bound is an overridable constant) | dry | E51-172 | equivalent |
| 180 | bounded dry run: a valid result | dry | E51-180 | exact |
| 184 | bounded dry run: passages checked (>= 9) and one song exported | dry | E51-184 | exact |

New checks without an old site: E51-F (fixture manifest), E51-B00, E51-O10.* (five refusals, call log), E51-K01
(condition 10), E51-R01 (condition 5, __raise), E51-R02 (registered mode refuses test overrides).

Residual baseline (docs/lab/round7/residual-python-baseline.md, e51, lines at the baseline's revision):
site 79: PASS unneeded: override file (the control-inside case's test overrides set PASS = 0.0)
site 117: PASS unneeded: override file (restore of PASS after the control case; no module state in the new test)
site 119: SONG_SEEDS unneeded: override file (SPLIT, RESAMPLES, SONGS, SONG_SEEDS in each case's test overrides)
site 142: reference unneeded: planted input (recorded reference findings without vl.range, case reference-miss)
site 145: reference unneeded: planted input (restore of the reference; no module state in the new test)
site 148: category unneeded: moved logic's own C++ code (tools/evidence/entries/e51.cpp), categories asserted from disagreements.json
site 149: category unneeded: moved logic's own C++ code, as site 148
site 150: kappa unneeded: planted input (perfect run: kappa 1.0 per rule written in the result)
site 152: kappa unneeded: planted input (LIMIT = 2 run analysed with its kappa; hand 2x2 formula internal to e51.cpp)
