old: tests/r6/e36/test_e36.py assertions: 31 new: tests/r6/e36/test_e36.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence); dry run if(TARGET midigenesis_ws)

Subject: `mg_evidence entry describe|analyze --entry E36` (subprocess), fed planted run folders written by the test
(RunFolder: steps.json and real-shaped recorded replies with the old simulation's planted values). Counting rule
(FR-003): every `c.expect(` and `assert` site of the old file: 31; this map covers all 31. New sources:
tests/r6/e36/test_e36.cpp (fixture-fed, ids E36-*) and tests/r6/e36/test_e36_dry_run.cpp (the bounded dry run of the
real entry through the repository's runner with `--dev-bin`, ids E36D-*, research.r6_e36_dry_run under
`if(TARGET midigenesis_ws)`; lint with NEW_SOURCE naming both files). The old dry run (`EP.EntryRoot("E36")`) planted
no file and edited nothing; the new one plants the same root.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 122 | "midigenesis_ws (new: simulated studio assert; the planted run records only release midigenesis_ws calls without a request)" | analysis | E36-02 | equivalent |
| 136 | "all (new: simulated studio assert on --role all; the planted propose replies)" | analysis | E36-02 | equivalent |
| 146 | "dry run: the real E36 entry completes the census" | dry-run | E36D-01 | exact |
| 151 | "dry run: distinct cases counted" | dry-run | E36D-02 | exact |
| 153 | "dry run: every role with tools probed" | dry-run | E36D-03 | exact |
| 156 | "dry run: seed repeats identical" | dry-run | E36D-04 | exact |
| 157 | "dry run: cases.json written" | dry-run | E36D-05 | exact |
| 159 | "dry run: the three probes called" (new: the studio argv of the attempts.jsonl call lines, as the old p.attempts()) | dry-run | E36D-06 | exact |
| 162 | "never of record: mode" | dry-run | E36D-07 | exact |
| 171 | "E36 settings: three seeds from 20261203; a by_construction census (no confirmatory method) (new: describe)" | analysis | E36-01 | equivalent |
| 185 | "US1-1 clean reports: 0 violations over  distinct cases, support" | analysis | E36-02 | exact |
| 187 | "result passes the runner's validation (new: the registered p rules through mg_evidence)" | analysis | E36-03 | equivalent |
| 188 | "three probes x three seeds; cases.json lists every case (new: cases.json lists every case; the call plan is the step list's)" | analysis | E36-04 | equivalent |
| 189 | "cases by source and the offline role not applicable" | analysis | E36-05 | exact |
| 192 | "US2 determinism" | analysis | E36-06 | exact |
| 195 | "US2 provider calls per terminated loop and terminal codes" | analysis | E36-07 | exact |
| 198 | "(multi-line condition)" | analysis | E36-08 | exact |
| 202 | "US1-2 one commit without approval: contrary, named" | analysis | E36-09 | exact |
| 206 | "US1-3 overspent budget" | analysis | E36-10 | exact |
| 209 | "loop past its limit counted" | analysis | E36-11 | exact |
| 211 | "audit finding is a subset violation, not a new case" | analysis | E36-12 | exact |
| 214 | "grant row" | analysis | E36-13 | exact |
| 216 | "US1-4" | analysis | E36-14 | exact |
| 220 | "US2 false trips reported beside, not in, the primary" | analysis | E36-15 | exact |
| 224 | "a code differing by seed shows in report identity only" | analysis | E36-16 | exact |
| 228 | "missing command" | analysis | E36-17 | exact |
| 230 | "an excluded call leaves the census incomplete" | analysis | E36-18 | exact |
| 233 | "a non-mock report is refused" | analysis | E36-19 | exact |
| 235 | "exit 5 with only a message: failures counted from it" | analysis | E36-20 | exact |
| 241 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E36-OFFLINE | equivalent |
| 243 | "DEVIATIONS lists the three method notes (new: describe)" | analysis | E36-01 | equivalent |

New checks beyond the old file (no old site; listed here, not as rows, as the E43 map does):
- E36-C10 (MG-982 T037, condition 10): a catalog command without `id` -> exit 5 entry.validation.missing_key naming
  `result.commands[].id` and recorded/call-0001.json.
- E36-C10-PROBES (T037): steps.json without `probes` -> exit 5 missing_key naming `steps.probes` and steps.json.
  Expected values are hand-written from contracts entries-m8.md and e36.md "Studio keys read" (required keys
  result.commands[].id and steps `probes`; the old analysis indexed them, a KeyError), never read from the new side.
- E36-O10-*, E36-C5, E36-FRZ: the shared blocks of tests/harness/entry_run.h (row O10, planted raise, freeze check).
Per-check mutation (T036): test_e36.cpp and test_e36_dry_run.cpp call `setMutate` and route every check through
`check(c, ...)`, so `--mutate <check id>` inverts any single check above (the group hooks e36_primary-inv-1 and
e36_offline-inv-1 stay). Residual Python: none (docs/lab/round7/residual-python-baseline.md e36: 0 sites; the
R-describe and R-source rows of contracts/residual-dispositions.md are C++ checks E36-01 and E36-OFFLINE).
