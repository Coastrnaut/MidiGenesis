# Motif Language Requirements Quality Checklist: MG-153

**Purpose**: Reviewer-owned "unit tests for requirements" for MG-153 (stable identity, exact transforms, cycle refusal, constraints, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. `/speckit-implement` reads but never sets these markers.

## Requirement Completeness

- [x] CHK001 - Are both motif forms (pitches, intervals) and their rest/duration rules fully specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is every transform's required argument, valid range and effect on rests specified? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK003 - Is the content of a recurrence record (reference, source identity, content identity, offset, nesting) fully defined? [Completeness, Spec §FR-006]
- [x] CHK004 - Are the combination rules for FROM, own content, own rhythm and transforms unambiguous? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is the identity function specified exactly enough to be reimplemented independently (input string, hash parameters, output format, version tag)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "exact transform" defined in terms of integer pitches and exact fractional durations? [Clarity, Spec §US3]
- [x] CHK007 - Is the reporting format of a refused cycle (members, order, location) specified? [Clarity, Spec §US4]

## Requirement Consistency

- [x] CHK008 - Are cycle diagnostics for theme FROM chains consistent with the existing semantic cycle rule (no duplicate reports)? [Consistency, Plan §Design Notes]
- [x] CHK009 - Is the shared theme/phrase namespace consistent with existing duplicate-name rules? [Consistency, Spec §Edge Cases]
- [x] CHK010 - Does the existing DEVELOPMENT hint remain consistent with the new transform semantics (hint only)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 - Are golden identities required to be computed by an oracle independent of the implementation? [Measurability, Spec §Clarifications]
- [x] CHK012 - Are the algebraic laws and the random-motif sample size stated measurably? [Measurability, Spec §SC-002]
- [x] CHK013 - Are all cycle shapes that must be refused enumerated? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are limits on reference depth and resolved size defined with refusal behaviour? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Are rest-only motifs, empty themes and enharmonic spellings addressed? [Edge Case, Spec §Edge Cases, US2]
- [x] CHK016 - Are unknown references, contradictory forms and invalid factors covered by error paths with stable codes? [Coverage, Spec §FR-007]

## Non-Functional, Constraints and Dependencies

- [x] CHK017 - Is the offline/no-I/O requirement stated, with no network or file access introduced? [Non-Functional, Spec §FR-009]
- [x] CHK018 - Is the lock-invariant scope explicit (motif resolution never edits the score, so no lock can be bypassed)? [Gap, Constraint]
- [x] CHK019 - Are hash/algorithm sources documented as public domain with no licence impact? [Dependency, Research §R-153-2]
- [x] CHK020 - Are fixtures required to be original material, never copied melodies? [License, Spec §Assumptions]
- [x] CHK021 - Is preservation of historical MGL fixtures and canonical JSON an explicit requirement? [Regression, Spec §FR-008]
- [x] CHK022 - Is the required evidence (red-phase log, Debug/Release/core gate logs with test counts) named? [Evidence, Gap]

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan, research and the MGL contract (sections 7-9); spot checks of explicit-only migration vs the MG-147 versioning rule, compile-time channel-exhaustion refusal, the justified same-pitch overlap refusal (FR-005) and transactional lock refusals; all items confirmed.
