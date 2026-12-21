# Announcement Requirements Checklist: Fallback engine announced per section (MG-1696 AC-1)

**Purpose**: Unit tests for the requirements of the per-section fallback announcement
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are the facts each announcement line must carry (section, track, engine asked for, engine that played) listed? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the silent case (no engine could write the section) specified with its own wording? [Completeness, Spec §FR-001, Contract]
- [x] CHK003 - Are all studio routes that compose named (wizard, simple page, AI plan routes, offline Write)? [Completeness, Spec §Assumptions, FR-004]
- [x] CHK004 - Is the place where the person reads the lines specified (notices, status line, result text)? [Completeness, Spec §Clarifications, FR-007]

## Requirement Clarity

- [x] CHK005 - Is the exact wording of a line fixed in a contract so a test can compare it? [Clarity, Contract]
- [x] CHK006 - Is the line order defined? [Clarity, Spec §FR-002]
- [x] CHK007 - Is "the studio" bounded to named windows and panels rather than left open? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 - Do FR-005 (music unchanged) and the clarification on saving agree that lines are never stored in the song? [Consistency, Spec §FR-005, Clarifications]
- [x] CHK009 - Are the success criteria consistent with the functional requirements (every fallback announced, none otherwise)? [Consistency, Spec §SC-001, SC-002, FR-001, FR-003]

## Scenario and Edge Case Coverage

- [x] CHK010 - Is the no-fallback compose covered by a scenario and a criterion? [Coverage, Spec §US1 scenario 3, SC-002]
- [x] CHK011 - Are failed or cancelled jobs addressed? [Edge Case, Spec §Edge Cases, Contract]
- [x] CHK012 - Are several fallbacks in one section addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional and Constraints

- [x] CHK013 - Is the offline rule (no provider, no network) stated for the acceptance test? [Non-functional, Spec §SC-003]
- [x] CHK014 - Is the Qt-free placement of the shared wording stated? [Constraint, Spec §FR-006, Plan]
- [x] CHK015 - Is the acceptance test named with its ledger name? [Traceability, Spec §SC-003]

## Notes

- `/speckit-implement` reads this file; it does not change the markers.
