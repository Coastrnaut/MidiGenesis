# Announcement Requirements Checklist: The revision panel announces a role's model change before it sends

**Purpose**: Unit tests for the requirements of MG-3945 (change line wording, area, send gate, privacy, accessibility)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Is the exact wording of the change line, and its source, specified (role, made-by side, goes-to side)? [Completeness, Spec §FR-002]
- [x] CHK002 Are the conditions that empty the change area all listed (same sides, offline route, no candidate, unreadable detail)? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK003 Is the place and name of the change area specified relative to the payload preview? [Completeness, Spec §FR-001]
- [x] CHK004 Is the status wording of a gate refusal specified exactly? [Completeness, Spec §FR-003]
- [x] CHK005 Are both send paths (a new request and a resend) covered by the gate? [Coverage, Spec §FR-003, US2]

## Requirement Clarity

- [x] CHK006 Is "shown" defined so it cannot be met by a refresh the send itself makes just before sending? [Clarity, Spec §FR-003]
- [x] CHK007 Is it clear which side is compared at a send for a new request and for a resend? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK008 Is "refused once" defined, so the next send of the same request is not refused again? [Clarity, Spec §US2, §FR-004]
- [x] CHK009 Is "nothing is sent" spelled out (no consent question, no dispatch record, no sender call, and whether the request is saved)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK010 Do the clarification on the compared side, FR-003, the data model and the contract say the same thing? [Consistency]
- [x] CHK011 Is the gate's order against the other refusals (no candidate, no sender, busy, uncertain-resend acknowledgement) defined without conflict? [Consistency, Spec §Edge Cases, §FR-005]

## Acceptance Criteria Quality

- [x] CHK012 Can each success criterion be measured with a counting scripted sender and the area text alone? [Measurability, Spec §SC-001..SC-003]
- [x] CHK013 Is the existing revision panel behaviour protected by a criterion? [Acceptance Criteria, Spec §SC-004]

## Non-Functional Requirements

- [x] CHK014 Is the content of the line limited to profile and model labels (no request text, key or reply)? [Privacy, Spec §Edge Cases]
- [x] CHK015 Are accessibility requirements stated for the change area (accessible name, text not colour)? [Accessibility, Spec §FR-001, Edge Cases]
- [x] CHK016 Is it stated that the feature makes no send, switch or resend of its own (no silent switch)? [Security, Spec §FR-005]

## Dependencies & Assumptions

- [x] CHK017 Are the core dependencies (proposal detail, role model change wording, revision request records) named and marked unchanged? [Dependency, Spec §Assumptions]
- [x] CHK018 Is the scope boundary to the other studio send paths stated? [Scope, Spec §Assumptions]

## Notes

- Reviewed 2026-12-22 against spec, plan, research, data model and contract. First pass: CHK006, CHK007, CHK009, CHK010
  and CHK011 failed (a send refreshed the preview itself, the compared side differed between files, a refused new
  request was saved, the order of refusals was not stated). Fixed by clarifications 2-4, FR-003, FR-003a, FR-004 and the
  plan, research, data model and contract; second pass 18/18.
