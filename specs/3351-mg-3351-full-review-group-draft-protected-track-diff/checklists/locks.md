# Locked Track Mix Requirements Checklist: MG-3351

**Purpose**: Review the requirements for the locked-track mix tests before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

`[x]` means a reviewer judged the requirement text sound; it says nothing about the implementation.

## Coverage

- [ ] CHK001 Are all four asked fields (mute, solo, program, volume) named, with volume defined as both an added and a changed controller 7 event? [Completeness, Spec §FR-001, Assumptions]
- [ ] CHK002 Is each path's refusal code and message content stated (workspace commit, lock_change kind, other kind, MCP tool)? [Clarity, plan "What the tests call", Clarifications]
- [ ] CHK003 Is "nothing is stored" defined in measurable terms that fit an in-memory store? [Measurability, Spec §FR-004, research]
- [ ] CHK004 Is an unlocked control case required for every refused workspace and MCP case? [Completeness, Spec §FR-002, §FR-003]

## Edge cases

- [ ] CHK005 Are the mixed proposal, unlock-and-mute with both kinds and the agent caller each given one expected outcome, consistently in spec and plan? [Edge Case, Consistency, Spec §Edge Cases, plan Design]
- [ ] CHK006 Are the success counts (SC-001, SC-002) consistent with the cases the plan lists? [Consistency, Spec §SC-001, §SC-002]

## Planted faults

- [ ] CHK007 Is each planted fault named, with how it is applied and what makes the test fail, and does that agree with the test-only rule? [Measurability, Consistency, plan Design 3, Spec §FR-005, §SC-003]

## Scope and setup

- [ ] CHK008 Is the test-only scope stated, and is the path for a found product fault (report, fix under this id) defined? [Scope, Spec §FR-005, plan Complexity]
- [ ] CHK009 Are the excluded fields (channel, name, role) and the GUI split stated? [Scope, Assumptions]
- [ ] CHK010 Are both programs Qt-free with named libraries, files, registrations, pass texts and the CTest regex? [Traceability, plan Design, Tests]
- [ ] CHK011 Is the song fixture exact (tracks, lock, program, controller events) so each case has one answer? [Measurability, plan Design 1]

## Notes

- Boxes stay open for an independent reader; the author's review notes follow the review commit.

## Author review (2026-12-22, boxes left open for the reader)

- CHK001: FR-001, Assumptions. CHK002: plan table, Clarifications. CHK003: FR-004, research (in-memory store).
  CHK004: FR-002, FR-003.
- CHK005: Edge Cases, plan Design 1. CHK006: SC-001 5+5 and SC-002 2+2 match plan Design 1 and 2.
- CHK007: fixed: plan Design 3 had a draft fault that contradicted its own "rejected" line and SC-003 described faults
  inside the product's lock check; both now name the same four expectation faults, none in product code.
- CHK008: FR-005, plan Complexity. CHK009: Assumptions. CHK010: fixed: the fixture header path was wrong
  (tests/support/mcp_workspace_fixture.h) and the regex now includes the existing `test_mcp_arrangement`.
- CHK011: fixed: the MCP project's lock was unstated; it is set on the open project's score as in
  test_mcp_arrangement.cpp. Found while reviewing: main already asserts a mixed mute refusal there (spec "What exists").
