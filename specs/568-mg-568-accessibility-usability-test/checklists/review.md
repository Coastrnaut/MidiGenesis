# Review Checklist: MG-568 Accessibility usability test

**Purpose**: Reviewer audit of the requirements quality for the keyboard-only journey, failure tracking and the
separation of owner observations from automation.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (lead) judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated unchecked.

## Requirement Completeness

- [x] CHK001 - Does the step catalogue cover every step of MG-315 W7 (W1 steps 1-4 and W3 steps 1-3) plus save, the NR2 path and the NR5 path? [Completeness, Spec §FR-002]
- [x] CHK002 - Are both shells (classic and Studio 2.0) required for every catalogue step, with any shell-specific key path stated? [Completeness, Spec §FR-001, §FR-009]
- [x] CHK003 - Are the required fields of a failure register entry fully listed? [Completeness, Spec §FR-005, Key Entities]
- [x] CHK004 - Are all owner hands-on checks (keyboard-only pass, NR1..NR5, HC1..HC3, FastPass tab stops) named with their pending status? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "pointer event" defined by an explicit list of event kinds? [Clarity, Spec §FR-001]
- [x] CHK006 - Is a "blocked" step's reporting rule unambiguous (failed with the blocking step named)? [Clarity, Spec §FR-003]
- [x] CHK007 - Is it clear which document is the single authority for known failures? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 - Are the evidence classes used consistent with the MG-315 protocol (automated vs owner-walkthrough)? [Consistency, Spec §US3]
- [x] CHK009 - Does the record form for owner runs align with the MG-315 and MG-540 record rules rather than define a competing form? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK010 - Can "failures tracked" be verified objectively in both directions (unregistered failure, stale open entry)? [Measurability, Spec §SC-002]
- [x] CHK011 - Is "0 pointer events" measurable per shell? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are modal dialogs during the journey (compose dialog, save dialog, keyboard reference) addressed? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is the missing approval inbox (reject step) handled as a tracked failure rather than an excluded step? [Coverage, Spec §Assumptions]
- [x] CHK014 - Is the absence of an audio device addressed for the play step? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 - Is "no network object, no provider contact" required and testable? [Non-Functional, Spec §FR-008]
- [x] CHK016 - Are privacy rules for owner records (no names, paths, keys) required? [Gap]
- [x] CHK017 - Is the offscreen-platform limitation stated so that automated results are not read as Windows or Narrator behaviour? [Assumption, Spec §Assumptions]

## Dependencies and Assumptions

- [x] CHK018 - Is the dependency on MG-567 and the absence of the MG-552 harness recorded with a divergence note? [Dependency]
- [x] CHK019 - Is the owner decision of no human-participant study cited? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; owner-pending human checks labelled; divergences recorded in each feature's evidence
