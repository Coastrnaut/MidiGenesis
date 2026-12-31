---
description: "Task list for MG-5342: the bridge's parent ends the bridge after refusing an over-long line"
---

# Tasks: The bridge's parent ends the bridge after refusing an over-long line

**Input**: `specs/5342-mg-5342-bridge-parent-ends-on-long-line/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - A broken message ends the bridge (P1, MVP)

**Goal**: one refusal, then the end. **Independent test**: test_cli_bridge_host. No setup or foundation is needed.

- [ ] T001 [US1] Slot lineOverTheBoundEndsTheBridge (whole with a call after it, in pieces, exactly at the bound) in `tests/qt/test_cli_bridge_host.cpp` (FR-001, FR-002, FR-003); red at the commit of the tests
- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_cli_bridge_host no. 1491, test_cli_bridge_server no. 1492, test_cli_tool_loop no. 1494 Passed) Refused state in `tests/tools/cli_bridge/bridge_host.cpp` (FR-001, FR-002)

## Phase 2: Polish

- [x] T003 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: bridge_host.h:71) Describe the end in the comments of `tests/tools/cli_bridge/bridge_host.h`
- [x] T004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_cli_bridge_host no. 1491, test_cli_bridge_server no. 1492, test_cli_tool_loop no. 1494 Passed) Build and run the test selection of `quickstart.md` green

## Dependencies

T001 first (red), then T002 and T003; T004 last.
