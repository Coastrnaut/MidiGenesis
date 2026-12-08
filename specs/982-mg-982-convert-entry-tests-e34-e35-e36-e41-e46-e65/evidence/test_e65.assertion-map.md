old: tests/r6/e65/test_e65.py assertions: 13 new: tests/r6/e65/test_e65.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence); dry run if(TARGET midigenesis_ws)

Subject: `mg_evidence entry describe|analyze --entry E65` (subprocess), fed planted run folders written by the test
(RunFolder: steps.json and real-shaped recorded replies with the old simulation's planted values). Counting rule
(FR-003): every `c.expect(` and `assert` site of the old file: 22; this map covers all 22. New sources:
tests/r6/e65/test_e65.cpp (fixture-fed, ids E65-*) and tests/r6/e65/test_e65_dry_run.cpp (T015/T038: the dry runs of
the real entry through the repository's runner with `--dev-bin`, research.r6_e65_dry_run under
`if(TARGET midigenesis_ws)`, ids E65D-*; lint with NEW_SOURCE naming both files). As the old test, the program asks
the build's studio catalog (`midigenesis_ws studio --help --json`) for `song create`: with it, the bounded run on a
planted root with the two R6-004 briefs main-01 and main-02 (old 91-113; the old source edits of BRIEFS and the
`[:1]` preset cut are the planted test overrides BRIEFS and PRESET_LIMIT 1, both declared overridable, read back by
`entry describe`); without it, the registered entry on a planted root (old 181-186). The old file stays on disk as the
old side until the gate-round proof (T032).
T035 (old 146 and 149): `entry step` cannot reach them (the only E65 step, `presets`, answers the preset list; the
re-targeted brief files and the `song create` arguments are written and made by the Python step list
scripts/experiments/e65/analysis.py, which the fixture-fed program does not run). They are converted as checks of the
real step list's output in the bounded dry run (E65D-08: every re-targeted brief file differs from its sidecar only in
`hints.genre`, which names the cell's preset; E65D-09: every recorded `song create` call has `--seed 20261203` and
`--until generate`), so they run only where the studio catalog lists `song create`, as the bounded dry run does.
Old 183 and 186 (confirmed, T038): two `c.expect(` sites of the registered-entry run without `song create`, rows
E65D-06 and E65D-07.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 50 | "release (new: simulated studio assert; the planted run records only release midigenesis_ws calls)" | analysis | E65-02 | equivalent |
| 93 | "bounded dry run: the planted analysis has the line to bound" (new: the two bounds from the planted test overrides, read back by describe; the planted root is frozen) | dry-run | E65D-01 | equivalent |
| 101 | "bounded dry run: support (0 silent fallbacks)" | dry-run | E65D-02 | exact |
| 107 | "bounded dry run: two presets x two briefs observed" | dry-run | E65D-03 | exact |
| 109 | "bounded dry run: 0 silent fallbacks over the 2 non-default cells" | dry-run | E65D-04 | exact |
| 112 | "bounded dry run: probe + 4 realisations, each scored with adherence" | dry-run | E65D-05 | exact |
| 120 | "E65 sizes and seed (new: describe)" | analysis | E65-01 | equivalent |
| 132 | "US1-1 support, 0 silent, 2 x 2 cells" | analysis | E65-02 | exact |
| 134 | "per-preset.json: default first, then the non-default presets" | analysis | E65-03 | exact |
| 137 | "a preset count other than 23 is a deviation" | analysis | E65-04 | exact |
| 138 | "check: no interval, no p" | analysis | E65-05 | exact |
| 146 | "re-targeting replaces the genre only" (new: every re-targeted brief the real step list wrote in the bounded dry run, T035) | dry-run | E65D-08 | equivalent |
| 149 | "one seed of the 20261203 family, realised to generate" (new: every recorded `song create` of the bounded dry run, T035) | dry-run | E65D-09 | equivalent |
| 153 | "US1-2 silent fallback named" | analysis | E65-07 | exact |
| 157 | "US1-3 announced fallback counted, not silent" | analysis | E65-08 | exact |
| 160 | "a preset below the default's rate is named" | analysis | E65-09 | exact |
| 162 | "US1-4 no genre block -> not_estimable" | analysis | E65-10 | exact |
| 165 | "crash excluded and listed" | analysis | E65-11 | exact |
| 167 | "no song create -> not_estimable after the catalog" | analysis | E65-12 | exact |
| 172 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E65-OFFLINE | equivalent |
| 183 | "dry run without song create -> not_estimable" | dry-run | E65D-06 | exact |
| 186 | "the catalog is the only studio call" | dry-run | E65D-07 | exact |

New checks beyond the old file: E65-06 (step presets), the condition-10 missing-key cases (T037,
evidence/contract-check.md E65 keys) E65-C10-1 (a catalog command without its `id`: exit 5 entry.validation.missing_key
naming `id` and recorded/call-0001.json) and E65-C10-2 (steps.json without its `probe` row: exit 5 naming `probe` and
steps.json; a dropped `genre` block, the case conversions.md names, is `no_genre_block` in
tools/evidence/entries/e65.cpp realise, the E65-10 case, and is not a missing-key exit), the O10 block (E65-O10-*), the
C5 raise (E65-C5), the freeze check (E65-FRZ), E65D-EXC and E65-EXC.

Mutation cases (T036): every planted case of the old test is wired in evidence/test_e65.mutations.txt: the group hooks
e65_cells-inv-1, e65_cells-inv-2 and e65_offline-inv-1, and the six planted cases old 152, 155, 159, 161, 163 and 166
with `--mutate E65-07` .. `E65-12` (per-check inversion, tests/harness/entry_run.h). The dry-run rows have no old-side
mutation case: the old side of the mutation run has no studio binaries, so its dry runs skip.

## Residual sites (docs/lab/round7/residual-python-baseline.md, e65)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 119: BRIEFS unneeded: the BRIEFS test override (main-01, main-02, kOverrides) is passed to `entry analyze`

T026/T027 decision: no tests/r6/e65/residual_e65.py. The BRIEFS R-surface row of contracts/residual-dispositions.md
applied only if `entry analyze` refused the two-brief plan; it accepts it with the BRIEFS test override
(evidence/contract-check.md clarification 2), so the site is U-fixture (site 119 above). The R-describe read (old 120)
is E65-01, the R-source import check (old 169-172) is the C++ text check E65-OFFLINE, and the planted-copy edits of the
bounded dry run (old 85-95) are the dry run's planted test overrides (E65D-01).
