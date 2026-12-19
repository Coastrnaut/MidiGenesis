# Importer Requirements Quality Checklist: sections, title, names, trailing bar

**Purpose**: Unit tests for the MG-3729 requirements
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the ordering of markers from several tracks defined? [Completeness, Spec §FR-001]
- [x] CHK002 Is the snapping rule for a marker off a bar line defined, including ties? [Completeness, Spec §FR-002]
- [x] CHK003 Is the rule for a marker whose bar line a note crosses defined, including when no free bar line exists? [Completeness, Spec §FR-003]
- [x] CHK004 Are names for leading bars, split segments and empty marker names defined? [Completeness, Spec §FR-004, Edge Cases]
- [x] CHK005 Is the LANE `name=` syntax given with its limits and refusals? [Completeness, Spec §FR-008, contracts/chart-lane-name.md]
- [x] CHK006 Is it defined which track names count as kept and which as dropped? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK007 Is "four quarter notes" tied to a tick count for any PPQ? [Clarity, Spec §FR-011, research R3]
- [x] CHK008 Is the title source (track 0, first non-empty name) and its cleaning stated exactly? [Clarity, Spec §FR-007]
- [x] CHK009 Is it clear when `name=` is written (differs from the dialect name) and on which lane? [Clarity, Spec §FR-009, Clarifications]

## Requirement Consistency

- [x] CHK010 Is the relaxed TAKE end rule limited to MAP charts and the last section, consistent with the byte-identity promise for other charts? [Consistency, Spec §FR-012, FR-008]
- [x] CHK011 Do the bar-count rule (FR-011) and the user-story 4 numbers agree? [Consistency, Spec §US4]
- [x] CHK012 Is the self-check unchanged and consistent with markers and names being outside it? [Consistency, Spec §FR-013]

## Acceptance Criteria Quality

- [x] CHK013 Does each ledger item AC-1..AC-4 map to a measurable criterion? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 Are research's planted items (10 markers, no-marker diagnostic, no-title diagnostic) covered? [Coverage, Spec §US1, US2]

## Edge Cases, Non-Functional, Assumptions

- [x] CHK015 Are duplicate markers on one bar line and markers at or after the song end addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Are byte-identical reruns required? [Non-Functional, Spec §FR-014]
- [x] CHK017 Is it stated that real-song checks and the fidelity re-run reporting are outside this feature? [Assumption, Spec §Assumptions]
- [x] CHK018 Is the MCP tool's behaviour stated? [Dependency, Clarifications]

## Notes

- `/speckit-implement` reads this checklist's state and never changes its markers.
