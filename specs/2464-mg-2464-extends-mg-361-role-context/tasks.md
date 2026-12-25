---
description: "Task list for MG-2464 Extends MG-361 Role context"
---

# Tasks: MG-2464 Extends MG-361 Role context

**Input**: Design documents from `specs/2464-mg-2464-extends-mg-361-role-context/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/role-tool-lineage.md, quickstart.md

**Tests**: required by the ledger acceptance (backlog.r8_191.ac01, backlog.r8_191.ac02).

**Feature CTest regex**: `^(backlog\.r8_191\.ac0[12]|core\.role_tools)$`

**Planted faults** (each must make its test fail; faults are planted inside the test driver only, by wrapping the handlers or checking a stripped copy of the run, never by a switch in product code):
- F1 (ac01, lineage): the propose handler records a StagedProposal without lineage (the MG-361 passed behaviour).
- F2 (ac01, report): refused tool names are dropped from the run (no missing operations reported).
- F3 (ac02, binding): the song check is skipped, so a base revision of song B is accepted in a song-A run.

## Phase 1: Setup

- [X] T001 Add the test driver skeleton tests/core_standalone/role_lineage_check.cpp (two modes `ac01`, `ac02`, prints `role_lineage_check <mode>: OK`), modelled on tests/core_standalone/role_tools_check.cpp
- [X] T002 Register `backlog.r8_191.ac01` and `backlog.r8_191.ac02` in tests/core/CMakeLists.txt (`mg_test_program(mg_core_tests role_lineage_check ...)`, link mg_mcp, PASS_REGULAR_EXPRESSION `role_lineage_check ac0N: OK`)

## Phase 2: Foundational

- [X] T003 Add `ProposalLineage` (`callIndex`, `tool`, `tracks` of `{track, name, change: changed|added|removed}` sorted by track id, `noop`, `recorded` default false) and `MissingOperation` (`role`, `tool`, `reason: not_in_role_set|inadmissible|unknown`, `calls`) to include/midigenesis/mcp/role_tools.h; add `lineage` to `StagedProposal` and `boundWorkspace`, `missing` to `RoleToolRun`
- [X] T004 Add JSON writers and readers for both entities in src/mcp/tools/role_tools.cpp; a record without `lineage` reads `{"recorded":false,"tracks":[]}` and without `missing_operations` reads `[]` (FR-009)

## Phase 3: User Story 1 - lineage (P1)

**Goal**: every staged proposal names the tracks it edits. **Independent test**: `backlog.r8_191.ac01` lineage part.

- [X] T005 [US1] In the propose handler of buildRoleClientTools (src/mcp/tools/role_tools.cpp) compute lineage with `ws::diffVersions(song, base_revision, candidate_revision)`: union of `VersionDiff::tracks` and the `fromTrack`/`toTrack` of `VersionDiff::notes`; names from the candidate (base when removed); `callIndex` = position in `run.calls`; `noop` when the diff is empty; `recorded = true`
- [X] T006 [US1] For chart.patch proposals (no candidate revision) record lineage from the patch's staged candidate when it names tracks, else `tracks: []` with `recorded = true`, in src/mcp/tools/role_tools.cpp
- [ ] T007 [P] [US1] Add `editedTracks` to `RoleToolSession::Staged` in include/midigenesis/orchestration/role_tool_session.h and fill it from the footprint's tracks in `RoleToolSession::stage` (src/orchestration/roles/role_tool_session.cpp)
- [ ] T008 [US1] Under `ContentScope::StatisticsOnly` lineage keeps track ids and names only (FR-011), in src/mcp/tools/role_tools.cpp
- [X] T009 [US1] Driver ac01 lineage cases in tests/core_standalone/role_lineage_check.cpp: one-track proposal, two-track proposal in track order, added track, no-op, old record read with `recorded:false`, a proposal on a locked track refused with nothing staged; fault F1 fails it

## Phase 4: User Story 2 - missing-operation report (P1)

**Goal**: refused names are reported per role. **Independent test**: `backlog.r8_191.ac01` report part.

- [X] T010 [US2] Add `std::vector<MissingOperation> missingOperations(const ToolRegistry&, std::string_view role, const ai::ToolLoopResult&)` in include/midigenesis/mcp/role_tools.h and src/mcp/tools/role_tools.cpp: events with `executed == false` and note "unknown tool"; reason `not_in_role_set` when the provider name maps to an admissible registry tool not in the role's set, `inadmissible` when it maps to an inadmissible tool, else `unknown`; "at most 32 per role", names clipped to 64 characters, characters outside `[A-Za-z0-9_-]` escaped as `\xNN`
- [X] T011 [US2] Write `missing_operations` into the run JSON per role (contracts/role-tool-lineage.md) in src/mcp/tools/role_tools.cpp; the same function is used for the session binding's loop result
- [X] T012 [US2] Driver ac01 report cases in tests/core_standalone/role_lineage_check.cpp: scripted mock rhythm role calls `harmony_progression`, an export tool and a nonexistent name (the nonexistent one three times: one entry with `calls: 3`); reasons match; `orch::roleToolNames("rhythm")` identical before and after; fault F2 fails it

## Phase 5: User Story 3 - two open songs (P1)

**Goal**: a candidate belongs only to its song. **Independent test**: `backlog.r8_191.ac02`.

- [X] T013 [US3] Set `run.boundWorkspace` from the main head's `workspace` in buildRoleClientTools; in the propose handler refuse a base revision that `song.snapshotAt(base)` cannot read or whose workspace differs, with `mcp.roletools.song_mismatch`, before `registry.call` (src/mcp/tools/role_tools.cpp)
- [X] T014 [US3] Driver ac02 in tests/core_standalone/role_lineage_check.cpp: two song workspaces in temp stores; the same role profile run on each with scripted mocks; song B head token, branch list and candidate list byte-identical after 3 song-A runs; each run's proposals name only its own song; a B base in an A run is refused and nothing staged; closing song B during an A run leaves the A run and B's stored state unchanged; fault F3 fails it

## Phase 6: Polish

- [ ] T015 Add the driver to tests/r6/end_user_paths/honesty-reasons.json; add rows for both tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them
- [ ] T016 Regenerate tests/resources/generated/reference/interfaces/interface-index.json if `mcp.roletools.song_mismatch` is indexed; run `^governance\.(interface_index|r6_test_honesty)$`
- [ ] T017 Run the feature regex `^(backlog\.r8_191\.ac0[12]|core\.role_tools)$` and the mcp suite through the test token

## Dependencies

- T001-T004 before all stories. US1, US2, US3 are independent after Phase 2; T009, T012, T014 share the driver file, so they run in order.
- Parallel: T007 (orchestration files) beside T005/T006 (mcp files).

## Implementation Strategy

MVP is US1 plus T001-T004. Then US2, then US3, then Polish. No provider calls anywhere: scripted mocks only.
