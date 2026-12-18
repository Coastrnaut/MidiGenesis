# Tasks: Common arm evidence envelope, noise controls and study-status refusal (MG-3679)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/envelope.md, quickstart.md

## Phase 1: Foundational (blocks every story)

- [ ] T001 Envelope module in include/midigenesis/orchestration/arm_envelope.h and src/orchestration/arm_envelope.cpp: schema `mg.arm.envelope/1`; the nine label keys (dialect, route, model, cli_version, effort, flags, format_version, judge_version, brief_pool_sha256); treatment "gen, morph or conformance"; outcome states "delivered, refused, failed, alias, omitted, pending"; canonical hash `envelope_sha256` over the JSON without that field; `completeDraft` (fills schema, state, study_eligible, written_at, reasons from controls, hash; refuses a draft that holds a filled field); `checkEnvelope` (envelope.schema, envelope.override incl. `override`/`overrides` anywhere, envelope.edited, envelope.reconcile); `checkStudy` (study.purpose, study.unpinned, study.label, study.controls); `controlReasons` ("3 unchanged and 3 same-seed per fixture and build" for morph/conformance; disagreement on differing output hashes); `poolEnvelopes` (envelope.treatment_mixed, envelope.label_mixed); `writeEnvelope` (atomic). Qt-free; std::stable_sort only
- [ ] T002 Qt-free check tests/core_standalone/arm_envelope_check.cpp registered as `core.arm_envelope` in tests/core/CMakeLists.txt: valid draft, each planted fault of SC-003 with its code, controls 3+3 agree / disagree / incomplete, gen without controls, pool mixed treatment and label

## Phase 2: User Story 1 - One envelope per arm from both drivers (P1)

- [ ] T003 [US1] `midigenesis envelope write|check|pool` in src/cli/envelope_cli.cpp (+ envelope_cli.h), dispatched from src/cli/main.cpp and listed in src/CMakeLists.txt; exit 0 ok, 3 flagged, 2 refused; outputs per contracts/envelope.md
- [ ] T004 [US1] Factory runner writes `envelope.json` at the end of every run/rerun invocation in src/ai/factory/factory_run.cpp: label from the arm and pin (dialect from an MG-3653 pool's profile, else the arm's `dialect`, else `unknown`; judge_version `none`), cells = pool cells, outcomes from cell states (replied -> delivered with the reply/joined sha256; refused/failed with code; held/sending/pending -> pending), builds from BuildProvenance + RunOptions.programSha256, coverage = completion, verdict = completion line; treatment `conformance` for purpose conformance else `gen`
- [ ] T005 [US1] Experiment arm writes `envelope-draft.json` and runs `midigenesis envelope write` in scripts/experiments/review/arm.py (treatment `morph`, label from the identity and the template reference, parent hash `reference.source.sha256`, outputs = sha256 of each item's verified MIDI files, builds from `tool_hashes`); a refused draft exits 2
- [ ] T006 [US1] CLI test tests/cli/envelope.cmake (`cli.envelope` in tests/cli/CMakeLists.txt): a 4-cell mock factory run writes an envelope that `envelope check` passes (`envelope ok gen complete cells 4 delivered 4`); edited byte -> envelope.edited; pool of two treatments refused

## Phase 3: User Story 2 - Study status refused without protocol and pin lock (P1)

- [ ] T007 [US2] Study hashes at plan time: `planRun` takes protocol_sha256 and pin_lock_sha256 (pinned in run.json), refuses purpose study without both (`study.unpinned`) before any file is written, in src/ai/factory/factory_run.cpp and include/midigenesis/ai/factory.h; `--protocol-sha256`, `--pin-lock-sha256` in src/cli/factory_batch_cli.cpp
- [ ] T008 [US2] Study rows: tests/core_standalone/factory_run_check.cpp (study refused, folder empty, 0 sends; study with hashes planned and its envelope passes `checkStudy` only with a known dialect) and `envelope check --study` rows in tests/cli/envelope.cmake

## Phase 4: User Story 3 - Controls and pooling (P2)

- [ ] T009 [US3] Declared controls in scripts/experiments/review/arm.py: identity `controls` = [{kind unchanged|same_seed, item, repeats (default 3)}] run in `controls/<kind>-<n>/`, never as item attempts, recorded with fixture (parent sha256), build and output hash
- [ ] T010 [US3] Arm test rows in scripts/experiments/review/tests/arm_test.py: two-item arm writes an envelope that passes; 3+3 controls recorded with item attempts unchanged; a planted control output difference gives `controls.disagreement`

## Phase 5: Polish

- [ ] T011 Document `midigenesis envelope` and the study flags in docs/cli/README.md (one short section)
- [ ] T012 Build Release and run `core.arm_envelope`, `cli.envelope`, `core.factory_run`, `core.experiment_arm`, `cli.factory_*` through the test token

## Dependencies

T001 -> T002, T003, T004, T007; T003 -> T005, T006, T009; T004 + T007 -> T008; T009 -> T010; all -> T012.
Parallel: T002 beside T003; T004 beside T005.

## Implementation strategy

MVP = Phase 1 + US1 (envelopes from both drivers); then the study refusal; then controls.
