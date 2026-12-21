# Steering and Session Requirements Checklist: MG-2582

**Purpose**: requirements quality of the choices, their measurement, storage and the session grouping
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer (the feature agent, asked by the brief) found the requirement well written, not that it is built.

## Requirement Completeness

- [x] CHK001 Are all values of the three choices listed, with their default? [Completeness, Spec §FR-001]
- [x] CHK002 Is the reference that choices are measured against defined, also for an empty region? [Completeness, Spec §Clarifications, Edge Cases]
- [x] CHK003 Is every place that must hold the choices named (request, fingerprint, job, outbound content)? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 Are sparser, same, denser, lower and higher given numbers or directions that can be measured? [Clarity, Spec §FR-002]
- [x] CHK005 Is "not reached" defined as an answer and not as a refusal? [Clarity, Spec §Clarifications]
- [x] CHK006 Is the session that an action joins defined for every state of the current one? [Clarity, Spec §FR-008, US2]

## Requirement Consistency

- [x] CHK007 Do "one session" and the 100-task limit agree? [Consistency, Spec §FR-007, FR-008]
- [x] CHK008 Do the plan approval and the approval of each candidate stay separate in every section? [Consistency, Spec §FR-007, FR-011]

## Acceptance Criteria Quality

- [x] CHK009 Does every success criterion name its check or evidence? [Measurability, Spec §SC-001 to SC-004]

## Edge Case Coverage

- [x] CHK010 Are drums, locks, no room, Revise and continued jobs covered? [Coverage, Spec §Edge Cases, US1]

## Non-Functional Requirements

- [x] CHK011 Are byte-equality without choices, no resend, no silent route change and the unchanged song stated? [Spec §FR-005, FR-011]
- [x] CHK012 Is it stated that no listening claim is made? [Assumption, Spec §Assumptions]
