old: tests/r6/e48/test_e48.py assertions: 23 new: tests/r6/e48/test_e48.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND AND TARGET mg_evidence) (dry run: AND TARGET midigenesis_ws)

Subject: `mg_evidence entry analyze --entry E48` on recorded runs (tests/r6/e48/recorded, the old simulated studio's
planted checkers as the step list recorded them), `entry step --entry E48 --step set|texts`, constants through `entry
describe`; the dry run is tests/r6/e48/test_e48_dry_run.cpp (map-lint NEW_SOURCE lists both files). Counting rule
(MG-966): every line of the old file with `expect(`, `assert ` or `check(` is one site, 23 on main 1b2de14e7. Old line
numbers are those of main. Expected values are hand-written constants.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 45 | `def check(self, *a)` stub of the simulated studio (now: no assertion, fake studio removed) | sim | E48-045 | equivalent |
| 55 | `assert program == "midigenesis_ws" and config == "release"` call shape (now: no assertion, fake studio removed) | sim | E48-055 | equivalent |
| 66 | `assert args[:2] == ["critique", "check"]` call shape (now: no assertion, fake studio removed) | sim | E48-066 | equivalent |
| 84 | frozen settings: 0.9 recall, 0.02 false flags, 24 songs x 5 seeds, LIMIT None (now: from `entry describe`) | settings | E48-084 | exact |
| 86 | the frozen R6-211 set has 600 statements (now: the set step's answer on the recorded run, no problems) | perfect | E48-086 | equivalent |
| 95 | US1-1 perfect checker: recall 200/200, false-flag 0/200, not-checkable n 200, support | perfect | E48-095 | exact |
| 98 | check weight: no p_raw, mde not_applicable | perfect | E48-098 | exact |
| 100 | one check call per statement with --facts-song, 600 (now: on the recorded calls' argv) | perfect | E48-100 | equivalent |
| 103 | US2 stored arm not run without the recorded corpus, reason "unavailable" | perfect | E48-103 | exact |
| 105 | US2-1 planted mock contradicted 120, faithful mock 0, label mock | perfect | E48-105 | exact |
| 107 | critic text arm run, 24 supported | perfect | E48-107 | exact |
| 109 | US3-1 consistency totals 960 unchanged, 48 flips, rate 0.05; repeat identical 24 | perfect | E48-109 | exact |
| 113 | US1-2 blind to contradictions: contrary, recall k 50, stage 2 withheld | planted | E48-113 | exact |
| 117 | US1-3 over-flagging 3% (6 of 200): contrary | planted | E48-117 | exact |
| 120 | missing commands -> not_estimable after one call (now: one recorded call) | planted | E48-120 | exact |
| 131 | unverified set (README.md edited in a planted root) -> not_estimable naming the manifest (now: steps.json root names the planted root) | planted | E48-131 | exact |
| 138 | D3 stored facts converted (F3 register collisions 0.478), F1 and F2 left out (now: `entry step --step texts` fact file and facts_left_out of the stand-in run) | stored | E48-138 | equivalent |
| 145 | stored arm on a stand-in: 4 statements, rate 2/4, splitter recall 2/2, model label (now: recorded stand-in run) | stored | E48-145 | exact |
| 148 | D3 item text in key order: "first. second." (now: `entry step --step texts` on a planted object written b before a) | stored | E48-148 | equivalent |
| 153 | no network or process module imported by the analysis (now: by the step list scripts/experiments/e48/analysis.py; the C++ analysis is under the T1 allow-list) | settings | E48-153 | equivalent |
| 162 | bounded dry run: the planted analysis has the line to bound (now: LIMIT is an overridable constant) | dry | E48-162 | equivalent |
| 171 | bounded dry run: a valid result | dry | E48-171 | exact |
| 176 | bounded dry run: >= 12 critique checks and two consistency calls | dry | E48-176 | exact |

New checks without an old site: E48-FRZ (block 8: `mg_evidence freeze check` on the repository, the frozen.json pins, T029), E48-F (fixture manifest), E48-B00, E48-LS1 (load_stored source sha256 pin, ruling),
E48-P01 (LIMIT 12 planted run), E48-D01 and E48-D02 (FACT_MAP and STORED_DIR from `entry describe`), E48-O10.* (five refusals, call log), E48-K01 (condition 10), E48-R01 (condition 5,
__raise), E48-R02 (registered mode refuses test overrides).

Residual decision: no residual_e48.py. On main the step list keeps only `load_stored` (pinned by its source sha256 in
E48-LS1); stored_facts, item_text and the stored arm moved to tools/evidence/entries/e48.cpp (MG-940) and are asserted
through `entry step --step texts` and the recorded stand-in run, so no assertion needs Python.

Residual baseline (docs/lab/round7/residual-python-baseline.md, e48, lines at the baseline's revision):
site 134: stored_facts unneeded: moved logic's own C++ code (tools/evidence/entries/e48.cpp storedFacts), asserted through the texts step and facts_left_out (E48-138)
site 142: stored_arm unneeded: planted input (recorded stand-in run, case stored-stand-in, E48-145)
site 146: item_text unneeded: moved logic's own C++ code (tools/evidence/entries/e48.cpp itemText), asserted through the texts step on a planted object (E48-148)

Annex extras (evidence/residual-census.md E48):
old 134-135 reads FACT_MAP, STORED_DIR: describe check; `entry describe --entry E48` compared with the hand-written paths of the old analysis text (92e93de18 lines 20-21): FACT_MAP tests/r6/e48/stored-fact-map.json (E48-D01), STORED_DIR tests/r6/critique/stored (E48-D02)
