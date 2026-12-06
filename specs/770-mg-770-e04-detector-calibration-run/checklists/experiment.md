# Experiment Requirements Checklist: E04 detector calibration run

**Purpose**: Validate that the E04 requirements are complete, clear and consistent with the preregistered entry
before tasks and implementation.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is done.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Are the positive cases (songs, transforms, levels, seeds) fully enumerated with their count? [Completeness, Spec §FR-002]
- [x] CHK002 - Are all three negative sources defined with a deterministic selection rule and a per-source count? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is every secondary of the entry (development detector, screen, FP per source, recall by type, AUC, calibrated threshold) listed? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the result's artefact (cases.json) and its location named? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "detected" defined for a positive case in terms of label occurrences and reported matches? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "flagged" defined for a negative for every detector, including the screen? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the case score used for AUC and the calibrated threshold defined for positives and negatives? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are the calibration and test folds defined reproducibly (seed and rule)? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is the MDE stated with its units and source? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK010 - Do the outcome rules (support on the raw p, falsifier, null) agree between FR-005, Clarifications and the acceptance scenarios? [Consistency, Spec §FR-005]
- [x] CHK011 - Is the "no p-value for secondaries" decision consistent between FR-004, Clarifications and the entry text, with the mismatch reported? [Consistency, Spec §Clarifications]
- [x] CHK012 - Is the related-pair rule consistent between Clarifications, US2 scenario 1, SC-003 and the edge cases? [Consistency, Spec §SC-003]

## Acceptance Criteria Quality

- [x] CHK013 - Is each success criterion measurable with a named check, including the anchored ctest line? [Measurability, Spec §SC-005]
- [x] CHK014 - Do the acceptance scenarios cover support, falsifier and not_estimable outcomes? [Coverage, Spec §US1]

## Edge Cases and Exception Flows

- [x] CHK015 - Is the behaviour defined when every per-song recall is equal (no between-song variation, t test undefined)? [Edge Case, Gap]
- [x] CHK016 - Are crashes, timeouts, empty plant labels and a missing MG-286 source each given a defined handling? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK017 - Are offline, no-provider and 0 USD constraints stated? [Non-Functional, Spec §FR-008]
- [x] CHK018 - Are the dependencies on MG-769 (frozen build) and MG-721 (validated methods) and the open run-of-record task stated? [Dependency, Spec §Divergence note]
- [x] CHK019 - Is the source commit of the related-pair list recorded, so the copy can be audited? [Traceability, Spec §Clarifications]
- [x] CHK020 - Is the fallback method's use (never automatic) specified? [Assumption, Spec §Clarifications]
