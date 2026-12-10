# Tasks: Explicit research inputs, no implicit docs defaults (MG-1022)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/explicit-inputs.md
**Start rule**: WIN-tagged. Do not start T001 until the lead's go after Sat Dec 12 23:59 EST.
**Tests**: requested (SC-001..SC-004); synthetic inputs only; nothing reads out/r6-holdout (prune it in every search).

## Phase 1: Setup

- [ ] T001 Merge round8/integ, then list every in-repository caller of the six commands (`git grep` of the command names and the studio.py wrappers, excluding out/ and recorded captures under tests/evidence/entries) and record the count in specs/1022-mg-1022-explicit-research-inputs-remove-implicit/tasks.md notes (SC-004)

## Phase 2: Foundational

- [ ] T002 Add the shared required-input check (returns `studio.usage.input_missing`, message `missing input --<option> (<what>)` per missing option in contract order, called before any file is opened) next to the existing option guard in src/cli/studio_corpus.cpp and reuse it from src/cli/studio_stats_power.cpp and src/cli/studio_theory_fixtures.cpp

## Phase 3: User Story 1 - inputs only from options (P1)

**Independent test**: cli.r8_explicit_inputs equal-output cases in a root without docs.

- [ ] T003 [US1] corpus attributes: take tuning prompts, holdout prompts and preregistration paths as parameters (remove kTuningPrompts, kHoldoutPrompts, kPrereg); sidecar `source_file` keeps the root-relative form of the given path in src/analysis/corpus_attributes.cpp, include/midigenesis/analysis/corpus.h, src/cli/studio_corpus.cpp
- [ ] T004 [US1] corpus holdout-verify: `--evidence-build` path parameter (remove kEvidenceBuild) in src/analysis/corpus_holdout.cpp, include/midigenesis/analysis/corpus.h, src/cli/studio_corpus.cpp
- [ ] T005 [US1] corpus taxonomy: `--p1 FILE|none` required (remove kP1File default) in src/analysis/corpus_taxonomy.cpp, include/midigenesis/analysis/corpus.h, src/cli/studio_corpus.cpp
- [ ] T006 [P] [US1] stats power `--entry`: `--experiments` required in that form (remove the docs default) in src/cli/studio_stats_power.cpp
- [ ] T007 [P] [US1] theory fixtures check and write-manifest: `--definitions` required and read from the given path (remove kV1DefinitionsPath; keep kV1DefinitionsSha256) in src/cli/studio_theory_fixtures.cpp
- [ ] T008 [US1] CLI/MCP schemas and help text of the six commands name the required options and no docs default in src/cli/studio_corpus.cpp, src/cli/studio_stats_power.cpp, src/cli/studio_theory_fixtures.cpp
- [ ] T009 [US1] Update every caller from T001 to pass the inputs explicitly (scripts/experiments/studio.py wrappers and their callers, tests/cli/CMakeLists.txt, tests/governance/CMakeLists.txt, tests/r6/experiments.cmake, tests/r6/holdout/*, engineering runbook command lines) with unchanged outputs

## Phase 4: User Story 2 - missing input refused by name (P1)

**Independent test**: 8 refusal cases.

- [ ] T010 [US2] Write tests/cli/r8_explicit_inputs.cmake: synthetic root (copies of synthetic fixtures under `inputs/`, no `docs/`), 6 equal-output cases against a reference root holding the same files at the old docs locations (exit, stdout, written files byte-equal), 8 missing-input cases (exit 2, code and option named, no file written), 1 case with the docs file present but the option missing (still refused); pass line `r8_explicit_inputs: OK (6/6 equal, 8/8 refused by name, 1/1 docs default ignored)`
- [ ] T011 [US2] Register `cli.r8_explicit_inputs` (TIMEOUT 900) in tests/cli/CMakeLists.txt

## Phase 5: User Story 3 - planted docs dependency caught (P2)

**Independent test**: governance.r8_reader_docs_reads and its self-test.

- [ ] T012 [US3] New repo check `docs-reads` in tools/repo_check/checks/docs_reads.cpp: scans the 7 files of spec Clarifications for `"docs/` literals, `DEFECT docs_read <file>:<line>: "<literal>"`, pass line `docs reads: 7 files, 0 docs literals`; `--self-test` plants one literal in a copy and expects the defect
- [ ] T013 [US3] Register `governance.r8_reader_docs_reads` and `governance.r8_reader_docs_reads_selftest` in the Round 8 repo_check batch file under tests/repo_check/batches/ and add both dispositions rows (keep; invariant R8F07-AC04 part) to tests/governance/dispositions.json

## Phase 6: Polish

- [ ] T014 Build through the token, run cli.r8_explicit_inputs, governance.r8_reader_docs_reads*, cli.r7_corpus*, the theory fixture and stats power tests, governance.r6_cli_parity*, cli.r6_parity_*, the e32/e47/e48/e52 entry tests and `^(governance|docs)\.`; record counts here; report generated-view staleness (command catalog) to the lead instead of editing it
- [ ] T015 Confirm by search that no product source names `docs/lab/engineering/protocol`, `docs/lab/p1`, `docs/lab/round6/experiments-r6.md`, `evidence-build.json` or `theory-definitions.md` as a path (comments citing history are allowed) and record the result here

## Dependencies

T001 -> T002 -> T003..T008 (T006, T007 parallel with T003..T005: different files) -> T009 -> T010/T011 -> T012/T013 (can
run in parallel with US1/US2: new files) -> T014 -> T015.

## Implementation Strategy

MVP: US1 + US2 together (removing a default without the refusal would be unsafe). US3 adds the guard.
