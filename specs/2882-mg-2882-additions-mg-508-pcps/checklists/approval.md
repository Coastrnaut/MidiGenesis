# Approval Safety and Data Integrity Checklist: MG-2882

**Purpose**: Unit tests for the requirements of proposing a candidate subset
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Is where the proposal is stored (never the target or main) specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all refusal cases listed with their codes, including a preview whose stored result no longer matches its identity? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK003 - Is the approval path (who approves, on which branch) specified? [Completeness, Spec §FR-006]
- [x] CHK004 - Is what the proposal records for the person (candidate, identity, selection, preview identity) specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is "the target moved on" defined? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the independent expectation for the approved notes defined? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK007 - Are the refusals consistent with MG-508's direct acceptance (same codes for the same causes)? [Consistency, Spec §FR-003..FR-005]
- [x] CHK008 - Is the "no wider cross-boundary claim" consistent with the held-note edge case of MG-2802? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 - Are version counts per branch stated as exact numbers? [Measurability, Spec §SC-002, §SC-003]
- [x] CHK010 - Do the planted faults target the two guarantees most likely to regress (target untouched, safety check)? [Acceptance Criteria, Spec §US3]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are read-only workspaces and locked material covered? [Coverage, Spec §Edge Cases, §FR-005]
- [x] CHK012 - Is the later use of the rest of the candidate covered? [Coverage, Spec §FR-009]

## Dependencies and Scope

- [x] CHK013 - Is it stated that no MCP tool, command or screen element is added? [Scope, Spec §FR-010]
- [x] CHK014 - Are the reused approval and storage behaviours named as dependencies? [Dependency, Spec §Assumptions]
