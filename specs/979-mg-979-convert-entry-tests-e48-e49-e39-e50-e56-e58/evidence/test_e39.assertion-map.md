old: tests/r6/e39/test_e39.py assertions: 29 new: tests/r6/e39/test_e39.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND AND TARGET mg_evidence) (runner block inside the program, no dry-run name)

Subject: `mg_evidence entry analyze --entry E39` on the planted roots of the old test (tests/r6/e39/recorded/roots: the
claim-reason registry, planted source results and raw tables, the family table; the controls read in place from
tests/r6/e39/controls/) with a run folder holding only steps.json, constants through `entry describe`; the runner block
runs the registered entry through scripts/experiments/run_experiment.py on a planted root with the mg_evidence folder as
--dev-bin (no studio binary, never of record). Counting rule (MG-966): every line of the old file with `expect(`,
`assert ` or `check(` is one site, 29 on main 1b2de14e7 (the pre-spec count 25 predates chores C29 and C35). Old line
numbers are those of main. Expected values are hand-written constants. The in-process cases ran with RESAMPLES 99 (old:
module attribute set; new: each case's test overrides).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 110 | E39's six frozen dimensions and levels (216 specifications), 1,999 resamples (now: from `entry describe`) | settings | E39-110 | exact |
| 123 | SC-001 controls labelled robust and fragile | planted | E39-123 | exact |
| 125 | US2/AC1 zero handling moves the fragile control most | planted | E39-125 | exact |
| 129 | E02 labelled robust over 216, share 1, not sampled, outcome support | planted | E39-129 | exact |
| 131 | US1/AC3 per-primary not_run with reasons (E03, E04, E06, E08) | planted | E39-131 | exact |
| 134 | a frozen estimate of exactly zero has no sign: share not_estimable | planted | E39-134 | exact |
| 136 | US2/AC2 a skipped dimension is listed (108 specifications) | planted | E39-136 | exact |
| 139 | SC-002 every claim-reason member appears once, exploratory ones not | planted | E39-139 | exact |
| 143 | C13 condition 4: not-representable primaries named with their reason, mixed under M-2 | planted | E39-143 | exact |
| 147 | C13 condition 3: a frozen estimate within 1e-12 of zero has sign zero | planted | E39-147 | exact |
| 150 | chore C20: the sign-zero case (E63) still carries an integer zero_differences (now: a JSON integer spelling) | planted | E39-150 | exact |
| 152 | C13 conditions 1-2: zero differences counted, zeros disclosed, E50 substitute level labelled | planted | E39-152 | exact |
| 167 | chore C29: 3 zero pairs under the preregistered seed median are counted as 3 (now: the planted seed-median table of case c29-median, written zero_differences) | cases | E39-167 | equivalent |
| 169 | FR-005 secondaries reported | planted | E39-169 | exact |
| 174 | FR-006 no p-value, no adjusted value, family null, moves [] (now: `mg_evidence freeze result-p`, the C++ freeze.result_p_problems) | planted | E39-174 | equivalent |
| 176 | SC-003 source results, manifests and raw tables unchanged | planted | E39-176 | exact |
| 179 | the Holm-adjusted p is shown beside the label, read-only (frozen-beside.json) | planted | E39-179 | exact |
| 182 | C13 condition 1: the frozen estimate and raw p come from the source's result.json | planted | E39-182 | exact |
| 184 | curves/ENN.json and .svg written | planted | E39-184 | exact |
| 187 | FR-007 a mislabelled control voids the run | cases | E39-187 | exact |
| 193 | FR-010 nothing analysable -> not_estimable | cases | E39-193 | exact |
| 205 | C35 E32 manifest raw_tables declares the reason (now: the planted E32 manifest of case c35-declared, whose reason equals E32's RAW_TABLE_NOT_REPRESENTABLE from `entry describe --entry E32`) | cases | E39-205 | equivalent |
| 214 | C35 E39 lists E32 with the declared reason, mixed | cases | E39-214 | exact |
| 217 | C35 a planted E32 manifest without the reason is not_run (no raw table) | cases | E39-217 | exact |
| 228 | C13 manifest raw_tables: declared, none, listed (now: listed on the planted E02 manifest E39-228a, declared on the C35 manifest E39-228b, none on the runner block's manifest E39-228c) | runner | E39-228a | equivalent |
| 238 | FR-009 no network or process module imported (now: a text scan of the step list; the analysis is C++ under the T1 allow-list) | settings | E39-238 | equivalent |
| 248 | runner dry run: controls labelled, no primary | runner | E39-248 | exact |
| 254 | deviations D1-D5 written to deviations.md | runner | E39-254 | exact |
| 255 | control curves written; no studio call | runner | E39-255 | exact |

New checks without an old site: E39-FRZ (block 8: `mg_evidence freeze check` on the repository, the frozen.json pins, T029), E39-F (fixture manifest), E39-F.root (root rows), E39-S01 (only RESAMPLES overridable),
E39-B00, E39-228b, E39-228c, E39-OV1 (test-mode overrides recorded in result.json), E39-O10 (no recorded call log),
E39-R01 (condition 5: a control without frozen_estimate, exit 1 TypeError), E39-R02 (registered mode refuses test
overrides), E39-R03 (a fixed constant is not overridable), E39-R04 (--root required).

Residual baseline (docs/lab/round7/residual-python-baseline.md, e39, lines at the baseline's revision):
site 101: RESAMPLES unneeded: override file (each case's test overrides set RESAMPLES 99; the runner block keeps 1,999)

Annex extras and post-baseline sites (not in the residual baseline; listed so every helper call of the old test has a
disposition, evidence/residual-census.md E39):
site 166: mod.declaration unneeded: chore C29 module call replaced by the planted case c29-median.json (E39-167, test_e39.cpp:268-269)
site 167: mod.zero_differences unneeded: chore C29 module call replaced by the planted case c29-median.json (E39-167, test_e39.cpp:268-269)
site 172: freeze.result_p_problems unneeded: replaced by the C++ result check `mg_evidence freeze result-p` (E39-174, test_e39.cpp:223-230)
site 204: run_experiment.Run.raw_tables unneeded: runner block with planted manifests (E39-205 test_e39.cpp:275-277, E39-228a 251, E39-228b 287-288, E39-228c 337-340; old 223-227 the same calls)
