# Tasks: A locked track refuses a mute, solo, program or volume change, and tests prove it (MG-3351)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md)
**Tests**: this feature is tests only (FR-001..FR-005).

CTest regex: `^(core\.protected_track_mix|mcp\.protected_track_mix|core\.locked_bars_workspace|core\.section_lock_notes|core\.r6_section_lock_notes|mcp\.lane_id_fields|test_mcp_arrangement)$`
Planted faults (each a `MG_PLANT` mode read only by the test; each must make the check exit non-zero): "mute on
unlocked", "program on unlocked", "volume on unlocked", "nothing stored skipped".
Goldens: none change; no product code changes. A case accepted that the plan's table says is refused is a product fault:
report it to the Lead at once and fix it under this id (FR-005).

## Phase 1: Setup

- [ ] T001 Read the refusal paths named in plan.md "What the tests call" (src/workspace/service.cpp lock block, src/mcp/workspace.cpp `createCandidate`, src/mgl/transaction.cpp `adjustTrack`) and the in-memory service setup of tests/core_standalone/locked_bars_workspace_check.cpp.

## Phase 2: User Story 1 - the workspace keeps a locked track's mix settings (P1)

**Independent test**: SC-001 and the edge cases.

- [ ] T002 [US1] Create tests/core_standalone/protected_track_mix_check.cpp (mg_core only): song with Lead (locked, program 0, controller 7 value 100 at tick 0) and Bass (unlocked, the same); helper `stored()` = head revision id, version count, SHA-256 of the head version's serialized song.
- [ ] T003 [US1] Cases `mute`, `solo`, `program` (0 → 33), `volume_added` (controller 7 value 64 at tick 960), `volume_changed` (100 → 64) on Lead as the person (actor User, kind manual_edit): `ws.service.locked`, message contains "Lead", `stored()` unchanged; the same five on Bass accepted (version count +1 each) in tests/core_standalone/protected_track_mix_check.cpp.
- [ ] T004 [US1] Cases `mixed`, `unlock_mute_lockchange` (`ws.service.lock_change_content`), `unlock_mute_other` (`ws.service.locked`, "lock changes need kind lock_change"), `agent_mute` (actor Agent, kind agent_patch: `ws.service.locked`) in the same file.
- [ ] T005 [US1] Planted-fault modes "mute on unlocked", "program on unlocked", "volume on unlocked", "nothing stored skipped" in the same file; register `core.protected_track_mix` in tests/workspace/CMakeLists.txt (PASS_REGULAR_EXPRESSION "protected_track_mix_check: OK").

## Phase 3: User Story 2 - the plan tool keeps a locked part's sound (P1)

**Independent test**: SC-002.

- [ ] T006 [P] [US2] Create tests/mcp/protected_track_mix_check.cpp (mg_mcp, tests/support/mcp_workspace_fixture.h): two-track MGL plan (LEAD, BASS), LEAD locked on the open project's score and its revision recomputed; `arrangement.apply` `mute: true` and `program: 33` on LEAD: `mcp.workspace.transaction_refused`, message starts "mgl.tx.locked_track:", no candidate, revision unchanged; on BASS: success. Register `mcp.protected_track_mix` in tests/mcp/CMakeLists.txt.

## Phase 4: Polish

- [ ] T007 Build `mg_core_tests` (-j 5, build token); `ctest -N -R` with the regex (7 tests, not empty); run the regex through the test token; run each `MG_PLANT` mode and record the four non-zero exits.

## Dependencies

T001 → T002 → T003 → T004 → T005; T006 after T001, beside T002-T005; T007 last.
