# Tasks: Explicit research inputs, no implicit docs defaults (MG-1022)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/explicit-inputs.md
**Start rule**: WIN-tagged. Do not start T001 until the lead's go after Sat Dec 12 23:59 EST.
**Tests**: requested (SC-001..SC-004); synthetic inputs only; nothing reads out/r6-holdout (prune it in every search).

## Phase 1: Setup

- [x] T001 Merge round8/integ, then list every in-repository caller of the six commands (`git grep` of the command names and the studio.py wrappers, excluding out/ and recorded captures under tests/evidence/entries) and record the count in specs/1022-mg-1022-explicit-research-inputs-remove-implicit/tasks.md notes (SC-004)

## Phase 2: Foundational

- [x] T002 Add the shared required-input check (returns `studio.usage.input_missing`, message `missing input --<option> (<what>)` per missing option in contract order, called before any file is opened) next to the existing option guard in src/cli/studio_corpus.cpp and reuse it from src/cli/studio_stats_power.cpp and src/cli/studio_theory_fixtures.cpp

## Phase 3: User Story 1 - inputs only from options (P1)

**Independent test**: cli.r8_explicit_inputs equal-output cases in a root without docs.

- [x] T003 [US1] corpus attributes: take tuning prompts, holdout prompts and preregistration paths as parameters (remove kTuningPrompts, kHoldoutPrompts, kPrereg); sidecar `source_file` keeps the root-relative form of the given path in src/analysis/corpus_attributes.cpp, include/midigenesis/analysis/corpus.h, src/cli/studio_corpus.cpp
- [x] T004 [US1] corpus holdout-verify: `--evidence-build` path parameter (remove kEvidenceBuild) in src/analysis/corpus_holdout.cpp, include/midigenesis/analysis/corpus.h, src/cli/studio_corpus.cpp
- [x] T005 [US1] corpus taxonomy: `--p1 FILE|none` required (remove kP1File default) in src/analysis/corpus_taxonomy.cpp, include/midigenesis/analysis/corpus.h, src/cli/studio_corpus.cpp
- [x] T006 [P] [US1] stats power `--entry`: `--experiments` required in that form (remove the docs default) in src/cli/studio_stats_power.cpp
- [x] T007 [P] [US1] theory fixtures check and write-manifest: `--definitions` required and read from the given path (remove kV1DefinitionsPath; keep kV1DefinitionsSha256) in src/cli/studio_theory_fixtures.cpp
- [x] T008 [US1] CLI/MCP schemas and help text of the six commands name the required options and no docs default in src/cli/studio_corpus.cpp, src/cli/studio_stats_power.cpp, src/cli/studio_theory_fixtures.cpp
- [x] T009 [US1] Update every caller from T001 to pass the inputs explicitly (scripts/experiments/studio.py wrappers and their callers, tests/cli/CMakeLists.txt, tests/governance/CMakeLists.txt, tests/r6/experiments.cmake, tests/r6/holdout/*, engineering runbook command lines) with unchanged outputs

## Phase 4: User Story 2 - missing input refused by name (P1)

**Independent test**: 8 refusal cases.

- [x] T010 [US2] Write tests/cli/r8_explicit_inputs.cmake: synthetic root (copies of synthetic fixtures under `inputs/`, no `docs/`), 6 equal-output cases against a reference root holding the same files at the old docs locations (exit, stdout, written files byte-equal), 8 missing-input cases (exit 2, code and option named, no file written), 1 case with the docs file present but the option missing (still refused); pass line `r8_explicit_inputs: OK (6/6 equal, 8/8 refused by name, 1/1 docs default ignored)`
- [x] T011 [US2] Register `cli.r8_explicit_inputs` (TIMEOUT 900) in tests/cli/CMakeLists.txt

## Phase 5: User Story 3 - planted docs dependency caught (P2)

**Independent test**: governance.r8_reader_docs_reads and its self-test.

- [x] T012 [US3] New repo check `docs-reads` in tools/repo_check/checks/docs_reads.cpp: scans the 7 files of spec Clarifications for `"docs/` literals, `DEFECT docs_read <file>:<line>: "<literal>"`, pass line `docs reads: 7 files, 0 docs literals`; `--self-test` plants one literal in a copy and expects the defect
- [x] T013 [US3] Register `governance.r8_reader_docs_reads` and `governance.r8_reader_docs_reads_selftest` in the Round 8 repo_check batch file under tests/repo_check/batches/ and add both dispositions rows (keep; invariant R8F07-AC04 part) to tests/governance/dispositions.json

## Phase 6: Polish

- [x] T014 Build through the token, run cli.r8_explicit_inputs, governance.r8_reader_docs_reads*, cli.r7_corpus*, the theory fixture and stats power tests, governance.r6_cli_parity*, cli.r6_parity_*, the e32/e47/e48/e52 entry tests and `^(governance|docs)\.`; record counts here; report generated-view staleness (command catalog) to the lead instead of editing it
- [x] T015 Confirm by search that no product source names `docs/lab/engineering/protocol`, `docs/lab/p1`, `docs/lab/round6/experiments-r6.md`, `evidence-build.json` or `theory-definitions.md` as a path (comments citing history are allowed) and record the result here

## Dependencies

T001 -> T002 -> T003..T008 (T006, T007 parallel with T003..T005: different files) -> T009 -> T010/T011 -> T012/T013 (can
run in parallel with US1/US2: new files) -> T014 -> T015.

## Implementation Strategy

MVP: US1 + US2 together (removing a default without the refusal would be unsafe). US3 adds the guard.

## Notes

- T001 (SC-004): in-repository callers of the six commands found by `git grep` of the command names and the studio.py
  wrappers (out/ and the recorded captures under tests/evidence/entries excluded): 10 files. 6 updated to pass the
  inputs explicitly: tests/cli/studio/corpus/corpus_check.cpp, tests/cli/studio/corpus/corpus_cli.cmake,
  tests/core_standalone/mg1032_registration_check.cpp, tests/r6/corpus/corpus_loader_check.cpp, the holdout stand-in
  test under tests/r6 (verifyRoot passes --evidence-build), tests/theory/fixtures/theory_fixtures_check_cli.cmake.
  4 already explicit: taxonomy_fixture.cpp, registry_refusal.cmake, power.txt, test_stats_parity.py. The generated
  wrappers in scripts/experiments/studio.py (api block) and the command catalog are generated views: left to the
  lead's regeneration (cmake/regen_generated.cmake); no experiment script calls these wrappers. The captured help.json
  files under tests/evidence/entries are records and are not rewritten.
- Deviation from T010's count: 9 refusal cases, not 8 (check-definitions takes --definitions too, spec Clarifications
  session 2026-12-10); pass line `r8_explicit_inputs: OK (6/6 equal, 9/9 refused by name, 1/1 docs default ignored)`.
  Taxonomy's inputs.p1.path is compared as the given path (it records the input path).
- T015: `git grep` of the five docs paths over src/ and include/ finds no read. The 7 reader files have 0 docs
  literals (only the example path `{outdir}/evidence-build.json` and a history comment naming theory-definitions.md).
  Other hits are comments citing history or recorded provenance labels, not reads: blind_listening.*, human_study.h,
  paired_stats.h, comparative_benchmark.h, theory/checkers*, studio_validity.cpp:120 (label text) and
  src/theory/fixtures_v1.cpp DEFINITIONS (the path recorded in the manifest, never opened). tools/evidence
  (mg_evidence: build_record, cleanroom, experiments.h, reproduce) keeps its own registration paths; those are the
  research tool's inputs, outside this feature's 7 reader files (historical mode handed to F46).
- T014 (2026-12-10, slot-3, Release Ninja build of 278dc58fa + 75b52c0ae + the cli.r8_explicit_inputs fixes): targeted
  run of cli/mcp/studio/governance/docs/theory/r6/r7/r8/evidence plus core.r6_corpus/r7_corpus/r7_theory/r7_stats/
  r6_theory/util_run_bounded/mg1032 and the holdout-named tests, -LE generated-staleness: 953 of 960 passed; the 7 others
  reran at -j 4: cli.r8_explicit_inputs `OK (6/6 equal, 9/9 refused by name, 1/1 docs default ignored)`, cli.r6_studio_
  catalog_sufficiency, governance.r6_stats_parity, governance.r6_spec_frozen_at_gate, governance.r7_tests_no_holdout_names
  and core.r6_theory_v2_checkers pass (the first-run failures were timeouts under machine load); governance.r6_evidence_
  build_record fails only EBR-007 (live repository after the freeze), the known integ-next failure, not this feature.
  The first targeted run found that the studio option mapping dropped the four new corpus options (fixed in 75b52c0ae).
  Generated views (command catalog, studio.py api block, evidence-release cli.md, parity docs) are left for the lead's
  regeneration.
