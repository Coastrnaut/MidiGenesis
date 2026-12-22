# Models Dock Entry State Requirements Quality Checklist: MG-2798

**Purpose**: Validate that the entry-state requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the forbidden "licence blocked" text defined by exact words and matching rule? [Completeness, Clarifications, Spec §FR-001]
- [x] CHK002 - Is the set of shown texts that the oracle reads listed exhaustively? [Completeness, Clarifications]
- [x] CHK003 - Is the local Qwen entry identified by a concrete product name rather than a new control? [Completeness, Spec §FR-002, Clarifications]

## Requirement Clarity

- [x] CHK004 - Are the real gate causes for the local endpoint named, so "never a licence" can be judged? [Clarity, Spec §FR-003]
- [x] CHK005 - Are the three gate-reason states to check specified? [Clarity, Spec §SC-003]

## Requirement Consistency

- [x] CHK006 - Is the "add product code only if a check fails" rule consistent between spec assumptions and plan? [Consistency, Assumptions, Plan]
- [x] CHK007 - Do spec and contract agree on both planted faults? [Consistency, Spec §FR-005, Contract]

## Acceptance Criteria Quality

- [x] CHK008 - Are success criteria countable (0 blocked texts, 1 of 1 enabled entry, 0 licence gate reasons, 2 of 2 planted faults)? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [x] CHK009 - Are approved local-network server profiles and the unchanged Claude provider covered? [Coverage, Edge Cases]

## Non-Functional Requirements

- [x] CHK010 - Are "no download" and "no network connection" stated as requirements of opening the dock? [Security, Spec §FR-004]
- [x] CHK011 - Is it stated that the test uses temporary settings and an in-memory credential store, never the person's own? [Privacy, Plan, Research R3]

## Dependencies and Assumptions

- [x] CHK012 - Is the dependency on the 2026-12-03 removal (02e3566725) and the passed MG-117 stated? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
