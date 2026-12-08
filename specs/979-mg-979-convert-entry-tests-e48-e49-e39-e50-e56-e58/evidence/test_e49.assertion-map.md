old: tests/r6/e49/test_e49.py assertions: 33 new: tests/r6/e49/test_e49.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND AND TARGET mg_evidence) (dry run: AND TARGET midigenesis_ws)

Subject: `mg_evidence entry analyze --entry E49` on recorded runs (tests/r6/e49/recorded, the old simulated studio's
planted cases at the frozen counts, plus the n = 300 reduced case of the ruling, as the step list recorded them),
constants through `entry describe`; the dry run is tests/r6/e49/test_e49_dry_run.cpp (map-lint NEW_SOURCE lists both
files). Counting rule (MG-966): every line of the old file with `expect(`, `assert ` or `check(` is one site, 33 on main
1b2de14e7. Old line numbers are those of main. Expected values are hand-written constants (28 seed documents, first
main-01.mgl, seed 20261209 of grammar call 7).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 47 | `def check(self, *a)` stub of the simulated studio (now: no assertion, fake studio removed) | sim | E49-047 | equivalent |
| 57 | `assert config == "release" and program == "midigenesis_ws"` call shape (now: no assertion, fake studio removed) | sim | E49-057 | equivalent |
| 68 | `assert args[:2] == ["mgl", "fuzz"]` call shape (now: no assertion, fake studio removed) | sim | E49-068 | equivalent |
| 71 | `assert 1 <= want <= 5000 and seed >= 20261203` request shape (now: no assertion, fake studio removed) | sim | E49-071 | equivalent |
| 72 | `assert ("--mgl" in opt) == (mode == "bytes")` request shape (now: no assertion, fake studio removed) | sim | E49-072 | equivalent |
| 100 | bounded dry run: the planted analysis has the TARGET line (now: TARGET is an overridable constant) | dry | E49-100 | equivalent |
| 107 | bounded dry run: a census outcome (support or contrary) | dry | E49-107 | exact |
| 112 | bounded dry run: bytes 40 cases, grammar >= 40, round-trip over 2 documents | dry | E49-112 | exact |
| 115 | bounded dry run: calls.json and counterexamples.json written | dry | E49-115 | exact |
| 117 | bounded dry run: deviations.md lists the method notes (5000, 10 s) | dry | E49-117 | exact |
| 119 | never of record: manifest mode dry | dry | E49-119 | exact |
| 126 | E49 frozen counts: TARGET 20,000, SEED0 20261203, MAX_CASES_PER_CALL 5000 (now: from `entry describe`) | settings | E49-126 | exact |
| 129 | seed documents: the 24 R6-004 songs plus the stored Round 5 MGL (now: the result's seed_documents, 28, first main-01.mgl) | clean | E49-129 | equivalent |
| 141 | US1-1 clean census: support, rate 1, no failures, n = grammar + bytes cases = 40,000, bound 3/n | clean | E49-141 | exact |
| 144 | successive seeds until 20,000 counted cases: grammar 200 calls, uniform 80, bytes 20,000 cases, grammar invalid 2000 | clean | E49-144 | exact |
| 148 | one bytes call per seed document (now: on the recorded calls' argv, 28) | clean | E49-148 | equivalent |
| 149 | US2-1 every document holds P1..P5 (round-trip documents 28, every rate 1.0) | clean | E49-149 | exact |
| 151 | calls.json and an empty counterexamples.json written (now: the envelope's written list and the run's counterexamples.json) | clean | E49-151 | exact |
| 153 | no p_raw, no interval, mde not_applicable | clean | E49-153 | exact |
| 154 | US3 unmeasured secondaries named with reasons (now: the keys equal `entry describe` UNMEASURED, each with a reason) | clean | E49-154 | exact |
| 156 | US3 pooled expected-code match rate 1.0 over >= 2000 invalid cases | clean | E49-156 | exact |
| 164 | US1 planted kind (six kinds on grammar call 7) -> contrary, listed with arm grammar, seed 20261209, index 11, kind | planted | E49-164 | exact |
| 168 | each kind counted under its predicate | planted | E49-168 | exact |
| 170 | primary failure counted (and no rule-of-three bound) for crash, timeout, unbounded and unclassified only | planted | E49-170 | exact |
| 174 | an ablation-arm failure makes the census contrary but stays out of the arm 1-3 primary | planted | E49-174 | exact |
| 178 | US3 expectation misses are a secondary only: support, 2 misses, rate < 1 | planted | E49-178 | exact |
| 183 | US1-4 excluded call (timeout, crash) -> incomplete, one exclusion naming the reason, coverage written (now: the envelope's exclusions) | planted | E49-183 | exact |
| 186 | an arm short of its count -> not_estimable naming grammar | planted | E49-186 | exact |
| 188 | missing command named (mgl roundtrip) | planted | E49-188 | exact |
| 193 | US2-2 failed P2 named: contrary, non_idempotent_formats 1, document ends with the first seed document, property P2 | planted | E49-193 | exact |
| 196 | a document that does not load is listed, not a failure | planted | E49-196 | exact |
| 202 | no network or process module imported by the analysis (now: by the step list scripts/experiments/e49/analysis.py; the C++ analysis is under the T1 allow-list) | settings | E49-202 | equivalent |
| 204 | DEVIATIONS lists the call cap and the time budget (now: from `entry describe`) | settings | E49-204 | exact |

New checks without an old site: E49-FRZ (block 8: `mg_evidence freeze check` on the repository, the frozen.json pins, T029), E49-F (fixture manifest), E49-S01 (every fixture is a simulated reply, class P; no
capture seed on tests/fixtures/r6/manifest.json run_seeds), E49-B00, E49-N300 (ruling: the n = 300 reduced case with
TARGET 300 and MAX_CASES_PER_CALL 100 through the test overrides), E49-O10.* (five refusals, call log), E49-K01
(condition 10: a fuzz reply without `cases`), E49-R01 (condition 5, __raise), E49-R02 (registered mode refuses test
overrides), and for the D16 ruling (2026-12-08, amendments/002.md) E49-D16-describe, E49-D16-refused,
E49-D16-recorded and, in the dry run, E49-D16 and E49-D16b (SEED_SHIFT 10000000 recorded, every fuzz seed off the lists).

Residual baseline (docs/lab/round7/residual-python-baseline.md, e49, lines at the baseline's revision):
site 126: seed_documents unneeded: planted input (the step list lists the seed documents; asserted from the result's seed_documents, E49-129)
site 188: seed_documents unneeded: planted input (the first seed document written out as main-01.mgl, E49-193 and E49-196)
