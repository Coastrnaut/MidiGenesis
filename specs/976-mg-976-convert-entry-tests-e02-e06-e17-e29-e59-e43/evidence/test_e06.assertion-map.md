old: tests/r6/e06/test_e06.py assertions: 31 new: tests/r6/e06/test_e06.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry run: if(TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp))

Subject: `mg_evidence entry describe|step|analyze --entry E06` (subprocess), fed planted run folders (cases.json, steps.json,
recorded workspace and MCP answers per case, in case order: FR-017), and the bounded real dry run in
tests/r6/e06/test_e06_dry_run.cpp (four frozen pairs by the CASE_IDS test override). New source for map-lint:
`tests/r6/e06/test_e06.cpp;tests/r6/e06/test_e06_dry_run.cpp`. Counting rule (FR-003): every `c.expect(` and `assert` site
(the Sim stub asserts at lines 106 and 130 included). No residual file.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 106 | Sim studio stub: release `midigenesis_ws` only (new: every logged dry-run call is release midigenesis_ws) | calls | E06D-06 | equivalent |
| 130 | Sim stub: lock remove passes --allow-lock-override (new: the step list's lock remove) | calls | E06-25 | equivalent |
| 182 | "cases.json is the frozen output of make_cases()" (new: the cases step on the lab lock-cases reply) | cases | E06-01 | equivalent |
| 186 | "frozen sizes 990 pairs" | analysis | E06-02 | exact |
| 190 | "p0 0.10 and seed 20261203" | analysis | E06-03 | exact |
| 191 | "expected decision fixed per case" | analysis | E06-04 | exact |
| 193 | "refusal classes (conflict reasons, stale apart)" | analysis | E06-05 | exact |
| 220 | "US1-1 all commit -> rate 0 with interval and raw p" | analysis | E06-06 | exact |
| 223 | "US1-1 at n = 20 a zero rate is not distinguished from 0.10 (one-sided p 0.12): null" | analysis | E06-07 | exact |
| 225 | "primary pools both principals" | analysis | E06-08 | exact |
| 227 | "US3 overlapping proposals refused by the lock" | analysis | E06-09 | exact |
| 229 | "US2 no loss, no disjoint refusal" | analysis | E06-10 | exact |
| 230 | "US3 RT-C07-2 commits counted" | analysis | E06-11 | exact |
| 232 | "US3 secondaries with ids and raw p" | analysis | E06-12 | exact |
| 234 | "no adjusted value recorded" | analysis | E06-13 | exact |
| 235 | "cases-result.json, every pair observed" | analysis | E06-14 | exact |
| 236 | "MCP principal: read, propose, promote preview and apply" | analysis | E06-15 | equivalent |
| 238 | "locks-off pairs add and remove the lock" | analysis | E06-16 | equivalent |
| 243 | "US1-1 all commit at n = 400 -> support" | analysis | E06-17 | equivalent |
| 246 | "US1-2 a fifth refused -> contrary:" | analysis | E06-18 | exact |
| 251 | "US2-1 lost concurrent change -> contrary" | analysis | E06-19 | exact |
| 254 | "US2-2 disjoint refusal -> contrary" | analysis | E06-20 | exact |
| 257 | "US1-3 missing commands -> not_estimable after the catalog only" | analysis | E06-21 | equivalent |
| 260 | "crash excluded, listed and left out of n" | analysis | E06-22 | exact |
| 264 | "tampered cases.json -> not_estimable" | analysis | E06-23 | exact |
| 270 | "no network or process module imported" | analysis | E06-24 | equivalent |
| 294 | "bounded dry run: the planted analysis has the line to bound" (new: the CASE_IDS test override, four frozen pairs, describe) | dry-run | E06D-01 | equivalent |
| 315 | "bounded dry run: an outcome, 4 observed rows" | dry-run | E06D-02 | exact |
| 319 | "bounded dry run: adjacent and disjoint proposals commit, nothing lost, locks intact" | dry-run | E06D-03 | exact |
| 323 | "bounded dry run: MCP calls logged with the launch grants" | dry-run | E06D-04 | exact |
| 326 | "bounded dry run: the person's lock step logged" | dry-run | E06D-05 | exact |

Notes: line 243 checked n = 400 on the old simulated case set; the planted case set holds every frozen adjacent locks-on
pair (n = 300), so E06-17 checks support at n = 300. Lines 236 and 238 are walked by the analysis over recorded calls
(the old Sim recorded them). New checks beyond the old file: E06-C10, E06-C5, E06-O10-*, E06-FRZ, E06D-07 (mode dry).
