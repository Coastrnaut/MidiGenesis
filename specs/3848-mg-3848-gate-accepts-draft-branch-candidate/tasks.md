# Tasks: Quality gate accepts a candidate that targets a draft branch (MG-3848)

**Input**: Design documents from `specs/3848-mg-3848-gate-accepts-draft-branch-candidate/`
**Tests**: requested by AC-1 (draft gated like main, promotion needs the person, planted silent promotion refused).

## Phase 1: Setup

- [X] T001 Register check program `mcp_gate_draft_branch_check` and CTest `mcp.gate_draft_branch` (PASS_REGULAR_EXPRESSION "mcp_gate_draft_branch_check: OK", TIMEOUT 300) beside the other MCP core checks in tests/generators/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Input schema of `evaluate.gate`: add `branch` ("string, 1..128 chars"), drop the schema-level `required` for session_id/project_id; output schema: add optional `branch`, `promoted` (false), `promotion`, and "main" to the `lock_reference` enum, in src/mcp/tools/evaluation_tools.cpp

## Phase 3: User Story 1 - An assistant gates its own draft-branch candidate (P1)

- [X] T003 [US1] In `gate()`: with `branch`, refuse when session_id/project_id/candidate_id are also given (`mcp.evaluate.target`), refuse without a bound song (`mcp.song.unavailable`), read the branch snapshot and main's head snapshot, set `lockReference` to main's score unless the branch is main, run the same hard gate and answer with the branch's revision token, `lock_reference` "main", `branch`, `promoted` false, `promotion`; without `branch`, refuse a missing session_id or project_id (`mcp.evaluate.target`), else unchanged, in src/mcp/tools/evaluation_tools.cpp
- [X] T004 [US1] Equality step: a draft made by `song.propose` gated by branch gives the same passed/errors/warnings/diagnostics as the same score opened as a session project candidate; the answer names the branch; branch heads unchanged after the call, in tests/core_standalone/mcp_gate_draft_branch_check.cpp
- [X] T005 [US1] Lock step: the person locks a main note; a draft that changes it fails the branch gate with the lock diagnostic, in tests/core_standalone/mcp_gate_draft_branch_check.cpp
- [X] T006 [US1] Refusal step: unknown branch, both target forms, no target, no bound song, in tests/core_standalone/mcp_gate_draft_branch_check.cpp

## Phase 4: User Story 2 - Promotion to main stays with the person (P1)

- [X] T007 [US2] Promotion step: after a passing branch gate, the answer says promoted false; a planted silent promotion (the MCP agent committing the candidate's envelope on main through the workspace service) is refused with `ws.service.not_permitted` and main's head is unchanged; `song.export` of the candidate is refused `mcp.song.not_approved`, in tests/core_standalone/mcp_gate_draft_branch_check.cpp

## Phase 5: Polish

- [X] T008 Build mg_core_tests; run `mcp.gate_draft_branch` and the MCP evaluation and gate suites through the tokens
- [X] T009 Regenerate the interface index (tool schema changed) and run it in check mode (0 defects); update the tool's description text in src/mcp/tools/evaluation_tools.cpp to mention the branch target

## Dependencies

T001, T002 → T003 → T004-T007 (one file, in order) → T008 → T009.

## Implementation strategy

US1 and US2 together are the MVP (the acceptance needs both).

## Phase 6: Convergence

- [X] T010 Run the existing suites that call `evaluate.gate` (test_mcp_evaluation and the core checks mcp_chord_snap_gate, mcp_sent_names, mcp_usability, melody_guards, round5_journeys) through the test token, per SC-004 (partial)
