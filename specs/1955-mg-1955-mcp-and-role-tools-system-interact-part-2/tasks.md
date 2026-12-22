# Tasks: Role tools read the draft they are bound to (MG-1955)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/role-tool-binding.md, quickstart.md
**Tests**: requested (FR-011: `mcp.role_tools_draft_snapshot`, two planted reverts).

## Phase 1: Setup

- [x] T001 Add RESUME.md to specs/1955-mg-1955-mcp-and-role-tools-system-interact-part-2/

## Phase 2: Foundational

- [x] T002 Declare `RoleToolBinding` (branch, default "main"), `BoundSongVersion` (branch, revision, token, snapshot),
  `boundSongVersion(song, branch)`, `withReadNote(outcome, version)` and `RoleToolRun::boundBranch`, `readRevision` in
  include/midigenesis/mcp/role_tools.h; add the `binding` parameter (default {}) to `buildRoleClientTools`
- [x] T003 Implement `boundSongVersion` (one read of the branch head; missing branch -> `mcp.roletools.branch`; the
  orch::Snapshot copy built as today; null when the head cannot be read as a song) and `withReadNote` (`read_from`
  {branch, revision} on a JSON object result, wrapper object otherwise, failed results unchanged) in src/mcp/tools/role_tools.cpp

## Phase 3: User Story 1 - a role bound to a draft reads that draft (P1)

- [x] T004 [US1] `buildRoleClientTools` takes its version from `boundSongVersion(binding.branch)`; core song tools get its
  snapshot; `song.read` / `song.history` get `branch` set to the bound branch when it is not main, in src/mcp/tools/role_tools.cpp
- [x] T005 [US1] Under a draft binding, song-bound tools (kSongBoundTools) are not offered, in src/mcp/tools/role_tools.cpp
- [x] T006 [US1] Guard watches the bound branch head; draft code `mcp.roletools.draft_changed`, main unchanged, in src/mcp/tools/role_tools.cpp

## Phase 4: User Story 2 - inspection names the revision read (P1)

- [x] T007 [US2] Under a draft binding wrap every song-reading tool's successful result with `withReadNote`; set
  `run.boundBranch` / `run.readRevision` for every binding; identity snapshotRead "draft_branch" for song-reading and
  propose tools under a draft binding, in src/mcp/tools/role_tools.cpp

## Phase 5: User Story 3 - both routes use one rule (P2)

- [x] T008 [US3] Check program tests/core_standalone/role_tools_draft_snapshot_check.cpp: planted workspace (main with one
  track, draft with two tracks and different notes); draft binding reads the draft on both routes with the same
  branch and revision; read notes; run record; identity; withheld song-bound tools; missing branch builds 0 tools;
  guard on a draft commit; default binding equals today's tools (names, schemas, identities); planted runs where the
  core route and the workspace route read main must be caught; prints "role_tools_draft_snapshot_check: OK"
- [x] T009 [US3] Register `mcp.role_tools_draft_snapshot` (mg_core_tests program linking mg_mcp) in
  tests/core/CMakeLists.txt; add the core-step dropped row in tests/governance/gate_core_step/core-step-dropped-tests.tsv if needed

## Phase 6: Polish

- [ ] T010 Build mg_core_tests; run quickstart.md's tests plus the role tool, content scope and tool-safety suites; record in RESUME.md
- [ ] T011 Remove RESUME.md

## Dependencies

T002 -> T003 -> T004 -> {T005, T006, T007} (same file, in order) -> T008 -> T009 -> T010 -> T011.

## Implementation Strategy

MVP = US1 (the named failure). US2 and US3 complete AC-2.
