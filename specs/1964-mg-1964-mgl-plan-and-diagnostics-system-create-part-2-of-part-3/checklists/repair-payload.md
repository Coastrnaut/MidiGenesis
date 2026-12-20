# Repair Turn Payload Requirements Checklist: MG-1964

**Purpose**: Unit tests for the requirements of the plan repair turn payload
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all four payload parts (failed checks, conflict set, rejected plan, lint report) required explicitly? [Completeness, Spec §FR-001..FR-003, Contract]
- [x] CHK002 - Is the content of each failed-check line (code, location, message, hint) specified, including the default when a hint is missing? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the source of the quoted rejected plan (the text as the model wrote it, not the raw reply) specified? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 - Is "minimal conflict set" defined in measurable terms (distinct code and location pairs, which list each label comes from)? [Clarity, Spec §FR-003, Assumptions]
- [x] CHK005 - Are the labels limited to exactly `hard` and `soft` with a stated meaning for each? [Clarity, Spec §User Story 1]
- [x] CHK006 - Is "full diagnostic message" reconciled with the existing 300-byte message bound? [Clarity, Spec §FR-001, Assumptions]

## Requirement Consistency

- [x] CHK007 - Is the rule for an advisory equal to a hard reason consistent between the edge cases and FR-003? [Consistency, Spec §Edge Cases, §FR-003]
- [x] CHK008 - Is the part order the same in the clarifications and the contract? [Consistency, Clarifications, Contract]

## Acceptance Criteria Quality

- [x] CHK009 - Can SC-001..SC-003 be checked from the recorded request alone, without a real model? [Measurability, Spec §SC-001..SC-003]
- [x] CHK010 - Does the acceptance test's fail condition ("only the code") map to a requirement? [Traceability, Spec §FR-001]

## Edge Case Coverage

- [x] CHK011 - Are the no-plan-text, over-bound plan, no-soft-advisory and over-20-lines cases specified with their exact wording? [Edge Case, Spec §Edge Cases, Contract]

## Non-Functional Requirements

- [x] CHK012 - Is it stated that the payload holds only model-sent text and product checker output (no raw reply, credentials or paths)? [Privacy, Spec §FR-007]
- [x] CHK013 - Are the write-ahead record, the one-repair-turn bound, no automatic resend and no silent switch stated as unchanged? [Spec §FR-006]
- [x] CHK014 - Is the quotation bound quantified (bytes, cut boundary)? [Clarity, Spec §FR-002]

## Dependencies & Assumptions

- [x] CHK015 - Are the version and pin rules (v1 byte-identical, v2 kept, v3 new, earlier pins unchanged) stated? [Spec §FR-004, §FR-005, §SC-003]
- [x] CHK016 - Is the intended change of the default v2 repair digest stated as an assumption? [Assumption]
