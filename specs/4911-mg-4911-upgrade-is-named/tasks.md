---
description: "Task list for MG-4911: the upgrade of a song and its safety copy are named"
---

# Tasks: The upgrade of a song and its safety copy are named

**Input**: `specs/4911-mg-4911-upgrade-is-named/` (spec.md, plan.md, research.md, data-model.md, contracts/upgrade-note.md, quickstart.md)

**Tests**: required. Plants are patch files outside the repository (quickstart.md), never committed.

**Rule**: the code was written before this list. A task is ticked only from a build or test log, which its line then names.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: backlog.mg_4911.ac01_upgrade_is_named no. 4289 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Register `backlog.mg_4911.ac01_upgrade_is_named` in `tests/cli/CMakeLists.txt`

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) The one wording is MG-5235's `songUpgradeLine` in `src/workspace/migration_safety.cpp`; no second one is added (FR-001)

## Phase 3: User Story 1 - The upgrade and the copy are named (P1, MVP)

**Goal**: one note on the error stream. **Independent test**: `ctest -R mg_4911`

- [ ] T003 [US1] Test `upgradeIsNamed` in `tests/cli/ws_provider/test_mg4909_older_format.cpp`: MG-5235's line with the version before and the copy's folder, `--json` still one document, no second line, a restore from the named folder works, a studio command names it too. Plant p1 turns it red
- [x] T004 (gate 32; g34d) [US1] The shared writing open in `src/cli_ws/ws_cli.cpp` keeps MG-5235's line (FR-001, FR-002)
- [x] T005 (gate 32; g34d) [US1] Carry the note from `src/cli_ws/studio_host.cpp` through `src/cli/studio/studio_core.h` and print it in `src/cli/studio/studio_core.cpp`
- [x] T006 (gate 32; g34d) [P] [US1] The tool server in `src/cli_ws/mcp_main.cpp` keeps MG-5235's line

## Phase 4: User Story 2 - A command that only reads says what to do (P2)

**Goal**: a next step in the refusal. **Independent test**: the first lines of `upgradeIsNamed`

- [x] T007 (gate 32; g34d) [US2] Name both formats and what upgrades the song in the refusal in `src/workspace_qt/sqlite_store.cpp`; `info` in `tests/cli/ws_provider/test_mg4909_older_format.cpp` expects it (FR-004)

## Phase 5: User Story 3 - The import tells real from false loss (P2)

**Goal**: no false loss line. **Independent test**: `ctest -R legacy_import`

- [ ] T008 [US3] Test `checkVersionZeroTempo` in `tests/core_standalone/workspace_legacy_import_check.cpp`: numbers applied and not listed; a text tempo listed with 120 BPM. Plants p2 and p3 turn it red
- [x] T009 (gate 32; g34d) [US3] Leave out the applied values and name a value that is no number in `src/workspace/legacy_import.cpp` (FR-005)

## Phase 6: Polish

- [x] T010 (text: docs/architecture/README.md:895 to 902; g34d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) [P] `docs/architecture/README.md` describes the line and the ways to restore a copy as MG-5235 left them (FR-006)
- [x] T011 (gate 32; g34d) Build the targets of `quickstart.md` and run `mg_4909|mg_4911|legacy_import|older_song|workspace_migration|test_ws_cli` green
- [ ] T012 Run the three plants of `quickstart.md` and record the red test of each (SC-004)

## Dependencies

T002 before US1. US2 and US3 are independent of US1. T011 before T012.
Parallel: T006 with T004; US3 with US1; T010 at any time.

## Implementation strategy

US1 alone is useful; US2 and US3 follow in the same join.
