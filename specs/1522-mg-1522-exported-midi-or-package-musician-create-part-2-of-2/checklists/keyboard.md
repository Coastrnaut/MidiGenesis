# Keyboard-only Guided Export Requirements Quality Checklist: MG-1522

**Purpose**: Requirements-quality review of Tab reach, keyboard completion, the naming scan and the planted contrasts
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all focus stops of the dialog listed, with their count? [Completeness, Spec §US1/AS1, SC-001, data-model.md]
- [x] CHK002 - Is the key that completes the export (Alt+E) named? [Completeness, Spec §US1/AS2]
- [x] CHK003 - Is the written file and its path defined (`<folder>/<name>/<name>.mid`)? [Completeness, Spec §US1/AS2]
- [x] CHK004 - Is the scan named (the studio's naming check) rather than left generic? [Completeness, Spec §FR-003, Assumptions]
- [x] CHK005 - Are both planted contrasts defined, with how they are made and how they are reported? [Completeness, Spec §FR-004, Clarifications]

## Requirement Clarity

- [x] CHK006 - Is "reachable with Tab" defined as a cycle that returns to its start? [Clarity, Spec §FR-001, US1/AS1]
- [x] CHK007 - Is "the export finished" tied to a concrete status text? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is "the export dialog" identified as the guided export (MG-524)? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK009 - Does the count of 14 in SC-001 match the list in US1/AS1 and data-model.md? [Consistency]
- [x] CHK010 - Is the status line's exclusion from the Tab walk consistent with its role (announced, not focused)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-003 countable (14 of 14 stops, 1 song file, 0 defects, 2 contrasts reported)? [Measurability, Spec §SC]
- [x] CHK012 - Is the test named so its evidence log can be found? [Traceability, Spec §Input]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are disabled controls (section clips without sections) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the folder chooser (Browse) case addressed, given the folder can be typed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Constraints

- [x] CHK015 - Is it stated that the test runs offscreen with no audio device and no provider? [Non-Functional, Spec §Assumptions]
- [x] CHK016 - Is the "change the dialog only for a found defect" rule and unchanged export bytes stated? [Constraint, Spec §FR-005]

## Notes

- Reviewed against spec.md, plan.md, research.md, data-model.md and contracts/keyboard-only.md on 2026-12-22; all items met.
