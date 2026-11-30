# Exact Note Directives Requirements Quality Checklist: MG-155

**Purpose**: Reviewer-owned "unit tests for requirements" for MG-155 (valid MIDI, no unintended changes beyond region, lock invariants, transactions, constraints, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. `/speckit-implement` reads but never sets these markers.

## Requirement Completeness

- [x] CHK001 - Is every operation's argument list (required, optional, forbidden) specified? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the content of the patch report defined? [Completeness, Spec §FR-007]
- [x] CHK003 - Is the behaviour for multiple patches in one document (order, atomicity) specified? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 - Is "inside the region" defined in exact tick terms for notes and for controls? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "no unintended changes" defined as an objective whole-composition comparison outside the region? [Clarity, Spec §SC-001]
- [x] CHK006 - Is "valid MIDI" defined with concrete ranges and a roundtrip criterion? [Clarity, Spec §FR-005, SC-002]

## Requirement Consistency

- [x] CHK007 - Are lock rules per lock kind consistent with the project-wide lock invariants (track/chord/note, transactional refusal)? [Consistency, Spec §FR-004]
- [x] CHK008 - Is the time mapping of patch positions consistent with MG-151 (plan timeline) and the score time map? [Consistency, Spec §Clarifications]
- [x] CHK009 - Is the treatment of boundary-crossing notes consistent across CLEAR, VELOCITY and ARTICULATION? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 - Is the oracle for region contents required to be hand-computed from an independent fixture composition? [Measurability, Spec §Clarifications]
- [x] CHK011 - Are the random-patch property criteria (sample size, pass/fail rule) measurable? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are refusal paths defined for unknown tracks, timeline/score mismatch, out-of-region events and every lock kind? [Coverage, Spec §FR-004, FR-006]
- [x] CHK013 - Are pickup bars, empty or reversed regions and regions beyond the plan end addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is replacement of same-tick controller/bend events specified? [Edge Case, Spec §US3]

## Non-Functional, Constraints and Dependencies

- [x] CHK015 - Is the offline/no-I/O requirement stated (the MIDI roundtrip is in-memory in tests)? [Non-Functional, Spec §FR-009]
- [x] CHK016 - Is the score of record (composition) named as the only patch target, with MGL storing only plan data? [Constraint, Spec §Assumptions]
- [x] CHK017 - Are dependencies limited to existing modules (score, MIDI writer/reader, validator) with no licence impact? [Dependency, Plan §Technical Context]
- [x] CHK018 - Is preservation of historical MGL fixtures, canonical JSON and diagnostics explicit? [Regression, Spec §FR-008]
- [x] CHK019 - Is the required evidence (red-phase log, Debug/Release/core gate logs with test counts) named? [Evidence, Gap]

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan, research and the MGL contract (sections 7-9); spot checks of explicit-only migration vs the MG-147 versioning rule, compile-time channel-exhaustion refusal, the justified same-pitch overlap refusal (FR-005) and transactional lock refusals; all items confirmed.
