old: tests/r6/e35/test_e35.py assertions: 28 new: tests/r6/e35/test_e35.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence); dry run if(TARGET midigenesis_ws)

Subject: `mg_evidence entry describe|analyze --entry E35` (subprocess), fed planted run folders written by the test
(RunFolder: steps.json and real-shaped recorded replies with the old simulation's planted values). Counting rule
(FR-003): every `c.expect(` and `assert` site of the old file: 28; this map covers all 28. New sources:
tests/r6/e35/test_e35.cpp (fixture-fed, ids E35-*) and tests/r6/e35/test_e35_dry_run.cpp (the bounded dry run of the
real entry through the repository's runner with `--dev-bin`, ids E35D-*, research.r6_e35_dry_run under
`if(TARGET midigenesis_ws)`; lint with NEW_SOURCE naming both files). Old line 85 checked that the planted analysis copy
had the line `PER_TOOL = 200` to edit to 2; the step list now reads PER_TOOL from `entry describe` (declared
overridable), so the bound is the planted `scripts/experiments/e35/test-overrides.json` `{"PER_TOOL":2}`, read back by
describe (lead decision 2026-12-08, reversible: the override is planted inline by the program, as the E02/E43 dry runs
do, instead of a tests/r6/e35/overrides/bounded.json file). Old lines 97 and 99 are the two branches of one verdict
(not_estimable with gap rows, or support); exactly one runs per dry run, as in the old file.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 72 | "midigenesis_ws (new: simulated studio assert; the planted run records only release midigenesis_ws calls)" | analysis | E35-02 | equivalent |
| 77 | "20261203 (new: describe: 200 inputs per tool, seed 20261203)" | analysis | E35-01 | equivalent |
| 85 | "bounded dry run: the planted analysis has the line to bound" (new: the planted test override PER_TOOL 2, read back by describe) | dry-run | E35D-01 | equivalent |
| 90 | "bounded dry run: a verdict" | dry-run | E35D-02 | exact |
| 97 | "bounded dry run: gap rows listed" | dry-run | E35D-03 | exact |
| 99 | "bounded dry run: the shipped validator rejects every oracle-invalid input" | dry-run | E35D-04 | exact |
| 104 | "bounded dry run: {name} written" (per-class.json, counterexamples.json, coverage.json) | dry-run | E35D-05 | exact |
| 106 | "never of record: mode" | dry-run | E35D-06 | exact |
| 113 | "E35 sizes: 200 inputs per tool, both paths (new: describe)" | analysis | E35-01 | equivalent |
| 124 | "US1-1 clean report -> support, rate 0, Wilson bound" | analysis | E35-02 | exact |
| 127 | "evidence files" | analysis | E35-03 | exact |
| 128 | "check: no p" | analysis | E35-04 | exact |
| 130 | "names matched across paths (song_notes, #2); an in-app-only tool needs no MCP row" | analysis | E35-05 | exact |
| 133 | "US2-1 per class x path rows with Wilson intervals" | analysis | E35-06 | exact |
| 136 | "a class with no units is null with a note" | analysis | E35-07 | exact |
| 139 | "false-reject rate and classes missing" | analysis | E35-08 | exact |
| 141 | "US2-3 typed errors and MG-199 baseline not_estimable" | analysis | E35-09 | exact |
| 150 | "US1-2 extra-field false pass -> contrary, named" | analysis | E35-10 | exact |
| 156 | "a wrong-type false pass -> contrary" | analysis | E35-11 | exact |
| 159 | "US1-3 crash -> contrary and excluded" | analysis | E35-12 | exact |
| 164 | "timeout -> excluded, not_estimable" | analysis | E35-13 | exact |
| 167 | "usage refusal -> not_estimable" | analysis | E35-14 | exact |
| 171 | "US1-4 audited tool missing on a path -> not_estimable with its row" | analysis | E35-15 | exact |
| 178 | "US2-2 path disagreement listed (false rejects do not decide the check)" | analysis | E35-16 | exact |
| 187 | "chore C37: 4 tools x 2 paths, each with its fuzzed count and status" | analysis | E35-17 | exact |
| 194 | "chore C37: a planted unfuzzed cell gives incomplete and an incomplete census" | analysis | E35-18 | exact |
| 203 | "chore C37: false accepts and the falsifier count fuzzed cells only" | analysis | E35-19 | exact |
| 210 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E35-OFFLINE | equivalent |

New checks beyond the old file (no old site; listed here, not as rows, as the E43 map does):
- E35-C10 (MG-982 T037, condition 10): a `toolsafety audit` census tool without `name` -> exit 5
  entry.validation.missing_key naming `result.tools[].name` and recorded/call-0001.json.
- E35-C10-FUZZ (T037): a `toolsafety fuzz` report tool without `name` -> exit 5 missing_key naming
  `result.tools[].name` and recorded/call-0002.json.
- E35-C10-SEED (T037): steps.json without `seed` -> exit 5 missing_key naming `steps.seed` and steps.json.
  Expected values are hand-written from contracts entries-m8.md and e35.md "Studio keys read" (required keys
  result.tools[].name and steps `seed`; the old analysis indexed them, a KeyError), never read from the new side.
- E35-O10-*, E35-C5, E35-FRZ: the shared blocks of tests/harness/entry_run.h (row O10, planted raise, freeze check).
Per-check mutation (T036): test_e35.cpp and test_e35_dry_run.cpp call `setMutate` and route every check through
`check(c, ...)`, so `--mutate <check id>` inverts any single check above (the group hooks e35_primary-inv-1 and
e35_offline-inv-1 stay). Residual Python: none (docs/lab/round7/residual-python-baseline.md e35: 0 sites; the
R-describe and R-source rows of contracts/residual-dispositions.md are C++ checks E35-01 and E35-OFFLINE).
