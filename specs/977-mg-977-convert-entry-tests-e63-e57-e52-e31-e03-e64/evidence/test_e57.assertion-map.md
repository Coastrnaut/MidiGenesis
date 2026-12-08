old: tests/r6/e57/test_e57.py assertions: 25 new: tests/r6/e57/test_e57.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry run: if(TARGET midigenesis_ws))

Subject: `mg_evidence entry describe|analyze --entry E57` (subprocess), fed the recorded run folders of
tests/r6/e57/recorded/ (the step list's recording of the old simulated studio through the M6 harness), and the bounded
real dry run in tests/r6/e57/test_e57_dry_run.cpp. New source for map-lint:
`tests/r6/e57/test_e57.cpp;tests/r6/e57/test_e57_dry_run.cpp`. Counting rule (FR-003): every `c.expect(` and `assert` site.
Retired ids (kRetired in test_e57.cpp): E57-110 for the simulated studio's own asserts (fake studio removed; the recorded
calls are the step list's plan), E57-191 for the step list's derangement (Python step-list code, research.r7_equiv_e57).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 114 | "midigenesis_ws (new: retired: simulated studio assert, fake studio removed)" | analysis | E57-110 | equivalent |
| 149 | "hints: P-text none, the others both (new: retired: simulated studio assert on the hint flags; the call plan is the step list's)" | analysis | E57-110 | equivalent |
| 160 | "bounded dry run: the planted analysis has the line to bound (new: RANDOM_PLANS test override in place of the source edit)" | analysis | E57-160 | equivalent |
| 168 | "(multi-line condition)" | analysis | E57-168 | exact |
| 174 | "bounded dry run: six stand-ins realised and read by the real commands" | analysis | E57-174 | exact |
| 178 | "bounded dry run: random plans kept after the reproduce compile check" | analysis | E57-178 | exact |
| 181 | "never of record: mode" | analysis | E57-181 | exact |
| 188 | "E57 sizes: 30 random plans per seed 2026 and 7; six stand-ins (new: describe)" | analysis | E57-188 | equivalent |
| 191 | "derangement: a reproducible permutation with no fixed point (new: retired: step-list derangement (Python), research.r7_equiv_e57)" | analysis | E57-191 | equivalent |
| 205 | "US1-1 primary at seed 2026 with Wilson intervals and exact b, c" | analysis | E57-205 | exact |
| 210 | "US1-2 failed cells not satisfied ITT, absent per protocol" | analysis | E57-210 | exact |
| 211 | "files" | analysis | E57-211 | exact |
| 213 | "X8 rows beside, one decisive" | analysis | E57-213 | exact |
| 216 | "US2-1 every LLM arm vs six stand-ins per seed; local rows only at Qwen seeds, never pooled" | analysis | E57-216 | exact |
| 222 | "vs A0" | analysis | E57-222 | exact |
| 225 | "US2-2 matched minus deranged share per plan" | analysis | E57-225 | exact |
| 228 | "US2-3 random baseline, 7/8 plans dropped" | analysis | E57-228 | exact |
| 231 | "US2-4 stand-in misses classified" | analysis | E57-231 | exact |
| 232 | "genre for stand-ins only" | analysis | E57-232 | exact |
| 236 | "tempo/metre by construction" | analysis | E57-236 | exact |
| 238 | "sha256 mismatch excluded and listed" | analysis | E57-238 | exact |
| 241 | "P-hint key change -> contrary" | analysis | E57-241 | exact |
| 243 | "a crashed stand-in is excluded and leaves the census incomplete" | analysis | E57-243 | exact |
| 247 | "US1-4 sources absent -> not_estimable, no studio call" | analysis | E57-247 | exact |
| 252 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E57-252 | equivalent |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e57)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 188: derangement unneeded: retired: the derangement is step-list Python, checked by research.r7_equiv_e57 (E57-191)
site 189: derangement unneeded: as site 188 (E57-191)
