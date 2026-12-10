# Tasks: Op family D Python test converted (MG-1083c1)

**Input**: specs/1083c1-mg-1083c1-op-family-d-tests-converted/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: the feature is a test conversion; its proof is the old/new side-by-side and mutation logs (FR-004).

## Phase 1: Setup

- [ ] T001 Record the old side: run evidence.r7_op_plan, evidence.r7_op_transcript, evidence.r7_op_replay and evidence.r7_op_new_experiment (Python, with the evidence.r7_oracle_runner fixture) in the slot build through the test token; save the log to specs/1083c1-mg-1083c1-op-family-d-tests-converted/evidence/old-run.txt

## Phase 2: Foundational

- [ ] T002 Program skeleton tests/r6/r7/op_harness.cpp (contracts/harness-cli.md): arguments --case --evidence --bin --work --repo --python; MG_R7_ORACLE_RUNNER check; oracle launcher (two literal lines replaced exactly once each, research R2); run(tool, args) with MG_EVIDENCE_PYTHON, 1200 s timeout, CRLF -> LF; same_outputs; tree / tree_diff / compare_trees; both(); problem list with `FAIL OP-nnn` lines and the `r7_op_<case>: OK|FAILED (n problem(s))` lines
- [ ] T003 Planted runner root in tests/r6/r7/op_harness.cpp as plant.py --write-root (fixture registry with Index hashes, claim-table rules, validated methods text, fixture analyses with _common.py, fixture manifest, song.json, `freeze.py --write`); record() of the development sessions s and p with every labelled step of op_check.py
- [ ] T004 Register in tests/evidence/CMakeLists.txt: mg_r7_converted_test(NAME evidence.r7_op_* PROGRAM r7_op_harness RUNNER mg_core_tests SOURCES tests/r6/r7/op_harness.cpp ALLOW_INCLUDES ALLOW_LINKS FIXTURES tests/r6/runner/fixtures OLD_HARNESS tests/r6/r7/op_check.py SUBPROCESS_SCRIPTS scripts/experiments/freeze.py); the four add_test commands run `mg_core_tests r7_op_harness` with --repo and --python added; names, labels, timeouts, environment, FIXTURES_REQUIRED, pass and fail regexes and the registration conditions unchanged

## Phase 3: User Story 1 - Operator session equivalence (P1)

- [ ] T005 [US1] Case plan in tests/r6/r7/op_harness.cpp: both tools record, per-step outputs equal, p/plan.json equal, planted changed document and changed exit code detected
- [ ] T006 [US1] Case transcript in tests/r6/r7/op_harness.cpp: session files and blob names equal for s and p; no `sk-ant-` or local path (home, repository, bin, work in three spellings) and no absolute path (old ABSOLUTE pattern) in recorded files other than session.json; session.json keys within {bin, program, root, entry}; five tampered copies per session with equal verify outputs, untouched `verified`, others `chain_broken`; planted transcript byte detected
- [ ] T007 [US1] Case replay in tests/r6/r7/op_harness.cpp: base recorded with the old tool; root restored before each tool; planted copies s-blob (kept x.mid blob and hash rewritten, chain re-linked: sorted keys, no spaces, non-ASCII escaped), s-provider (`--provider anthropic` inserted after argv[4], re-linked), s-tampered (`"verb":"studio"` -> `"verb":"Studio"` once); replay/report/verify equal; replayed transcript, chain head and replay report equal; untouched s `replayed`; s-blob `replay_mismatch` with field files, s-provider `replay_mismatch` with field provider, s-tampered `op.replay.unverified`; planted replay report change detected

## Phase 4: User Story 2 - Experiment scaffold equivalence (P1)

- [ ] T008 [US2] Case new-experiment in tests/r6/r7/op_harness.cpp: every scaffold/freeze step of op_check.py with the same planted drafts (LINT_RUN, LINT_HELPER, LINT_SEEDED texts verbatim) and fixtures; add-only check per tool; experiment trees equal; lock of demo per tool; planted scaffold byte detected; lint rules exactly {unseeded-random, wall-clock, unlisted-read, subprocess-or-socket, hash-order} over files {run.py, helper.py, seeded.py}; the two lintdemo freeze outputs equal between tools and different from each other; planted changed lint finding detected
- [ ] T009 [US2] Assertion map specs/1083c1-mg-1083c1-op-family-d-tests-converted/evidence/op_check.assertion-map.md (old line, old check, new id, subject old -> new, expected source) for T005..T008

## Phase 5: Proof

- [ ] T010 Build through the build token; run the four new tests (evidence/new-run.txt); root comparison of the C++ planted root against `plant.py --write-root` (evidence/root-compare.txt, FR-008)
- [ ] T011 Mutation runner specs/1083c1-mg-1083c1-op-family-d-tests-converted/evidence/mutation-run.cmake: baseline and export copies with one studio.py literal changed each; old op_check.py and new r7_op_harness per case on each; agreement and new FAIL ids logged to evidence/mutation-log.txt (all agree)

## Phase 6: User Story 3 - Census and map (P1)

- [ ] T012 [US3] Delete tests/r6/r7/op_check.py
- [ ] T013 [US3] tests/governance/r8/python_census.tsv: drop the op_check.py row; tests/governance/r8/family_d.tsv: drop its row; tests/governance/r8/family_d_slices.tsv: drop MG-1083c1 with a completion comment; tests/governance/r8/mg965_reconciliation.tsv consumers equal the tree
- [ ] T014 [US3] Targeted tests: `^evidence\.r7_op_`, governance.r8_python_census(_selftest), governance.r6_no_python_tooling(_selftest), `^(governance|docs)\.` through the test token; log in evidence/targeted.txt; quickstart run record

## Dependencies

T001 before T012. T002, T003 before T005..T008. T004 before T010. T010, T011 before T012. T012 before T013, T014.

## Parallel opportunities

T009 beside T005..T008 (different file). T001 beside T002/T003 (no shared file).

## Implementation strategy

Cases first with the old Python still present, prove side by side and on mutants, then delete and update the census.
