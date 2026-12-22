# Disclosure and Cloud Offer Requirements Quality Checklist: MG-1291

**Purpose**: Unit tests for the switch disclosure and the explicit cloud offer
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Switch disclosure

- [x] CHK001 - Is "switch" defined (recipient or model change) and the first recipient of a session excluded with a reason? [Clarity, Spec §FR-001, §Clarifications] — met: FR-001 and the third clarification
- [x] CHK002 - Are the disclosure's fields and the exact uncertainty line defined? [Completeness, Spec §FR-002, §Clarifications] — met: FR-002 and the last clarification
- [x] CHK003 - Is "stale" defined by destination and model mismatch? [Clarity, Spec §FR-003] — met: FR-003
- [x] CHK004 - Is the order of consent and disclosure stated so neither replaces the other? [Consistency, Spec §FR-004] — met: FR-004 "adds to consent and never replaces it"

## Cloud offer

- [x] CHK005 - Is "local check" defined, and the case with no cloud recipient set up covered? [Clarity, Spec §FR-005, §Edge Cases] — met: first two clarifications, FR-005, the edge case with nothing set up
- [x] CHK006 - Is "exactly one request with the shown scope" defined (which fields must match, what a second request needs)? [Measurability, Spec §FR-006, §SC-002] — met: FR-006 names the fields and the output limit
- [x] CHK007 - Are decline, no answer, repeated failure and failed accepted request covered? [Coverage, Spec §US2, §Edge Cases] — met: US2 1 and 3, edge cases on repeated failure and on a failed accepted request
- [x] CHK008 - Is the implicit or automatic switch refusal stated with its code? [Clarity, Spec §FR-007] — met: FR-007, offer.switch_refused

## Compatibility, tests, split

- [x] CHK009 - Is it stated that nothing new is stored and stored choices replay unchanged? [Constraint, Spec §FR-009, §Clarifications] — met: FR-009 and the third clarification (this session only, never stored)
- [x] CHK010 - Are both planted faults named and tied to the named test? [Traceability, Spec §FR-010] — met: FR-010
- [x] CHK011 - Is the window part defined for every way the window sends a request, with what "Do not allow" leaves unchanged? [Scope, Spec §US3, §FR-008] — met: US3, FR-008 last three sentences
- [x] CHK012 - Is it stated which send route needs no second disclosure, and why? [Assumption, Spec §Assumptions] — met: Assumptions, the Claude Code route

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
