# Retrograde Requirements Quality Checklist: Exact retrograde for the palindrome engine

**Purpose**: Validate the exact-retrograde requirements before implementation
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the mirror position of a note given as a formula covering start and length? [Completeness, Spec §FR-003]
- [x] CHK002 - Are pitch, length and velocity all named as kept by the mirror? [Completeness, Spec §FR-003, §Assumptions]
- [x] CHK003 - Are range, default, whole-number and opt-in properties of the parameter stated? [Completeness, Spec §FR-001]

## Requirement Clarity

- [x] CHK004 - Is "first half" defined for notes that cross the middle? [Clarity, Spec §Clarifications, §Key Entities]
- [x] CHK005 - Is the odd-step centre case defined, and is it stated where it can actually occur? [Clarity, Spec §FR-004, §US1 scenario 3]
- [x] CHK006 - Is it stated whether second-half pitches are re-fitted to the chords? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Do the scenarios' inputs (bar counts, meters) actually produce the cases they claim to exercise? [Consistency, Spec §US1, §SC-001]
- [x] CHK008 - Is the default-identity promise consistent with the first-half rule (draws unchanged)? [Consistency, Spec §FR-002, §Clarifications]

## Acceptance Criteria Quality

- [x] CHK009 - Is the failure to catch (durations not reversed with their notes) tied to a measurable check with unequal lengths? [Measurability, Spec §FR-005, §SC-002]
- [x] CHK010 - Is the CTest name exactly the ledger's? [Traceability, Spec §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are the empty first half and the two-bar minimum addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Are invalid parameter values addressed with named refusals? [Exception Flow, Spec §US1 scenario 5]

## Non-Functional, Dependencies and Assumptions

- [x] CHK013 - Are the Qt-free core and no-CHART-change constraints stated? [Non-Functional, Spec §FR-008]
- [x] CHK014 - Are the catalogue listing and unchanged version stated? [Completeness, Spec §FR-006]
- [x] CHK015 - Are the dependencies (MG-239 engines, MG-621 parameters, snapshots) documented? [Dependency, Spec §Dependencies]

## Notes

- `/speckit-implement` reads the checklist state; it does not change the markers.
