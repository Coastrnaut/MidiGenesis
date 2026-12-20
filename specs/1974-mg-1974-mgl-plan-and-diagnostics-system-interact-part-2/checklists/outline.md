# Outline Planning Requirements Checklist: MG-1974

**Purpose**: Unit tests for the requirements of outline-then-detail planning
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Completeness

- [x] CHK001 - Are the outline request, the detail requests and the assembly each specified? [Spec §FR-002..FR-004, Contract]
- [x] CHK002 - Is every failure path given a named reason? [Spec §FR-006, Data model]

## Clarity

- [x] CHK003 - Is "detail" defined (the harmony statement per name) and how a detail reply is read? [Clarifications, Research]
- [x] CHK004 - Are the token allowances and the harmony bound quantified? [Clarifications, Edge Cases]

## Consistency

- [x] CHK005 - Do spec, data model and contract use the same reason codes? [Consistency]
- [x] CHK006 - Is it consistent that the one-shot planner stays unchanged? [Spec §FR-001, Research]

## Safety and records

- [x] CHK007 - Are write-ahead recording, no automatic resend and no fallback or provider switch stated? [Spec §FR-005, FR-006]
- [x] CHK008 - Is it stated that mocks never count as real models and that consent/budget stay with the caller? [Assumptions]

## Acceptance Criteria

- [x] CHK009 - Does the test's fail case (a long brief yields a truncated plan) map to SC-001? [Traceability]
- [x] CHK010 - Is the request count measurable (1 + distinct harmonies)? [SC-002]

## Edge Cases

- [x] CHK011 - Are shared harmony names, sections without harmony and outline-defined harmonies covered? [Edge Cases]
