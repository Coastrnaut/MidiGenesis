old: tests/r6/e05/test_e05.py assertions: 23 new: tests/r6/e05/test_e05.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence)

Subject: `mg_evidence entry describe|step|analyze --entry E05` (subprocess), fed recorded run folders written call by
call in the order of the thin step list scripts/experiments/e05/analysis.py; the repository's runner
(scripts/experiments/run_experiment.py, freeze.py) as subprocesses for the dry run. No residual file: every baseline
site is unneeded (below). Counting rule (spec FR-003): every `c.expect(` call site of the old file. planted: 4 (the
old Sim keyword plants: passes=40, passes=two, catalog=("plan apply",), passes+invisible+internal+crash), each kept as
a planted run folder with the same plants.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 46 | `def check(self, *a)` stub of the old fake studio (now: no assertion, fake studio removed; kRetired in test_e05.cpp, MG-980 T037) | sizes | E05-sim-046 | equivalent |
| 94 | "E05 sizes: 12 invalid and 6 valid classes, 50 items each, p0 0.05" (new: the constants read through `entry describe` (CLASSES, PER_CLASS, P0) instead of module attributes) | sizes | E05-001 | equivalent |
| 99 | "SC-001 items identical on rerun" (new: `entry step items` twice instead of make_items twice) | generator | E05-002 | equivalent |
| 100 | "900 items, 600 invalid" | generator | E05-003 | exact |
| 102 | "every item differs from its song" | generator | E05-004 | exact |
| 103 | "items of a class vary" | generator | E05-005 | exact |
| 116 | "US1-1 all rejected -> support, p = 0.95^600" | primary | E05-006 | exact |
| 119 | "MDE at n = 600 about 0.02" | primary | E05-007 | exact |
| 120 | "no false rejects; every invalid item visible on the patch path" | secondary | E05-008 | exact |
| 122 | "per-class.json: 18 classes" | secondary | E05-009 | exact |
| 125 | "US1-2 planted false passes -> contrary" | primary | E05-010 | exact |
| 128 | "two false passes listed; still support" | primary | E05-011 | exact |
| 131 | "US1-3 no plan lint -> not_estimable" (new: one recorded studio call (the listing) instead of one Sim call) | catalog | E05-012 | equivalent |
| 134 | "US2-1 planted false reject counted in its class" | secondary | E05-013 | exact |
| 136 | "US2-2 invisible patch listed" | secondary | E05-014 | exact |
| 137 | "US2-3 internal error is a reject, listed" | secondary | E05-015 | exact |
| 139 | "crash excluded from the primary and listed" | exclusion | E05-016 | exact |
| 141 | "raw p only (no adjusted value)" | primary | E05-017 | exact |
| 145 | "no network or process module imported" (new: the import lines of the step list read as text (the analysis moved to C++, MG-945)) | source | E05-018 | equivalent |
| 161 | "bounded real run: 36 items, none excluded" (new: the pinned real-2 capture of the same bounded run (tests/r6/e05/fixtures/recorded/real-2)) | real | E05-019 | equivalent |
| 162 | "bounded real run: the primary is computed over 24 invalid items" (new: on the pinned real-2 capture) | real | E05-020 | equivalent |
| 171 | "planted dry run -> not_run: method_not_validated" | dry_run | E05-021 | exact |
| 177 | "every entry method is validated in validated_methods.json (or MG-721 not merged)" | dry_run | E05-022 | exact |

Added checks (not old sites): E05-A01 test-mode overrides recorded in the result, E05-A02 registered mode refuses
overrides (exit 7), E05-A03 class_not_applicable (exit 5), E05-A04 condition 10 missing required key (exit 5),
E05-A05 determinism, E05-A06 fixture manifest, E05-O10-unlisted/-hash/-missing/-no-listing/-other-run/-call-log.

Residual baseline sites (docs/lab/round7/residual-python-baseline.md, e05; fresh scan at the merge-base adds none):

site 95: make_items unneeded: `entry step items` twice (E05-002..005) checks the generator through the command
site 96: make_items unneeded: as site 95 (the second call)
site 151: PER_CLASS unneeded: test-mode override file {"PER_CLASS": 2, "SEED_SHIFT": 10000000} of the real-2 capture (E05-019/020, E05-A01)
site 164: PER_CLASS unneeded: the reset after the bounded run; the converted test never changes a module attribute
site 34: stats unneeded: the binomial_exact stand-in patch; the C++ statistics module provides it (stats parity tests)
