# Tasks: MG-2327 Documented exit examples asserted

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/exit-examples.md
**Tests**: requested (`backlog.r8_054.ac04_documented_exit_examples`; planted fault: batch failure exit 0).

## Phase 1: Setup

- [X] T001 Confirm the behaviour behind each example in src/cli/main.cpp (`validate` SMF read gives midi.bad_header and exit 4; `cmdBatch` returns 4 for a non-batch config and 6 when an item failed)

## Phase 2: User Story 1 - trust the troubleshooting table (P1)

- [X] T002 [US1] Write tests/cli/documented_exit_examples.cmake (`cmake_minimum_required(VERSION 3.25)`, inputs -DEXE -DGUIDE -DDIR): make song.wav ("RIFF0000WAVE"), not-batch.json, batch.json (one valid item, one with preset "nope"); assert `validate song.wav` exit 4 naming midi.bad_header, `batch not-batch.json --dir` exit 4 with "not a midigenesis.batch config" and an empty dir, `batch batch.json --dir` exit 6 with `batch done=1 failed=1` and `item 'bad' failed:`; read GUIDE and require the `| 4 |` row to name `validate song.wav` and `midigenesis.batch` and the `| 6 |` row to name the failed batch item; print "documented_exit_examples: OK"
- [X] T003 [US1] Register `backlog.r8_054.ac04_documented_exit_examples` beside cli.exit_codes in tests/cli/CMakeLists.txt (TIMEOUT 300, PASS_REGULAR_EXPRESSION)

## Phase 3: Polish

- [X] T004 Honesty reason in tests/r6/end_user_paths/honesty-reasons.json if `mg_repo_check test-honesty` asks; core-step row if the core filter drops the test (it is not in the core-only build: the legacy executable is not built there, check with core.gate_core_step_dropped_list)
- [X] T005 Build `midigenesis` and run the test; planted fault (expected 6 changed to 0 in a scratch copy of the script) fails

## Dependencies

T001 -> T002 -> T003 -> T004, T005.
