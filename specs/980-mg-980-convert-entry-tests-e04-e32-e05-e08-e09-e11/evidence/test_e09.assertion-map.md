old: tests/r6/e09/test_e09.py assertions: 21 new: tests/r6/e09/test_e09.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry-run block: when --dev-bin names the slot binaries)

Subject: `mg_evidence entry describe|analyze --entry E09` (subprocess), fed recorded run folders built from
tests/r6/e09/fixtures/ (planted rank and metrics replies), and the bounded real dry run in the same program when the
studio binaries are given (`--dev-bin`, from _mg_he_args). Counting rule (FR-003): every `c.expect(` and `assert` site.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 42 | `def check(self, *a)` stub of the old fake studio (now: no assertion, fake studio removed; kRetired in test_e09.cpp, MG-980 T037) | analysis | E09-sim-042 | equivalent |
| 57 | "release (new: every recorded studio call is release midigenesis_ws)" | analysis | E09-001 | equivalent |
| 84 | "bounded dry run: the planted analysis has the line to bound (new: BRIEFS and SEEDS test overrides in place of the source edit)" | analysis | E09-002 | equivalent |
| 93 | "(multi-line condition)" | analysis | E09-003 | exact |
| 97 | "bounded dry run: per-metric.json rows" | analysis | E09-004 | exact |
| 99 | "bounded dry run: 2 rank calls and 4 metrics calls" | analysis | E09-005 | exact |
| 107 | "E09 sizes, seeds 20261203 + k (k = 0..19) and the frozen threshold (new: describe)" | analysis | E09-006 | equivalent |
| 109 | "sensitivity drops one song of each related pair" | analysis | E09-007 | exact |
| 121 | "US1-1 brief-dominated -> support with interval" | analysis | E09-008 | exact |
| 123 | "check: no p" | analysis | E09-009 | exact |
| 124 | "units: briefs x seeds" | analysis | E09-010 | exact |
| 126 | "related-pair sensitivity labelled, without main-03 and main-15" | analysis | E09-011 | exact |
| 129 | "one composite rank call per seed (new: the override file's seed list read back by the analysis)" | analysis | E09-012 | equivalent |
| 132 | "US2-1 per-metric ICC and known count" | analysis | E09-013 | exact |
| 133 | "US2-2 null cells missing, not 0" | analysis | E09-014 | exact |
| 134 | "US2-2 constant metric: ICC null with its reason" | analysis | E09-015 | exact |
| 138 | "US1-2 seed-dominated -> contrary:  ).get('estimate')}" | analysis | E09-016 | exact |
| 141 | "all equal -> not_estimable; 6 insensitive" | analysis | E09-017 | exact |
| 144 | "US1-3 no lab rank -> not_estimable after the catalog only" | analysis | E09-018 | exact |
| 148 | "crash excluded and listed" | analysis | E09-019 | exact |
| 154 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E09-020 | equivalent |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e09)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 108: BRIEFS, SEEDS unneeded: the old bound is the planted test-overrides file tests/r6/e09/fixtures/overrides/six-seeds.json (E09-A01)
