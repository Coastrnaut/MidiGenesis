# Disk Fault Requirements Checklist: MG-350 Disk failure handling

**Purpose**: Reviewer-owned "unit tests for English" over spec.md and plan.md (save truthfulness, fault coverage, recovery copy)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer).

## Requirement Completeness

- [x] CHK001 - Are all four named faults (disk full, permission denied, locked, I/O) and the corrupt/other fallbacks covered by the classification? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 - Is the state after a failed commit fully specified (status, head, versions, events, paid work)? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the recovery copy's name, format, location rules and no-overwrite rule specified? [Completeness, Spec §FR-004, FR-005]

## Requirement Clarity

- [x] CHK004 - Is "preserve last valid revision" defined with measurable comparisons? [Clarity, Clarifications]
- [x] CHK005 - Is it explicit which faults are injected for real and which are simulated? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK006 - Is the no-automatic-retry rule consistent with MG-342's explicit retry? [Consistency, Spec Edge Cases]
- [x] CHK007 - Is the separation between backup failures (MG-348 status) and save failures stated consistently? [Consistency, Spec Edge Cases]

## Acceptance Criteria Quality

- [x] CHK008 - Can SC-001 (never "saved" for the failed change) be checked per fault kind? [Measurability, Spec §SC-001]
- [x] CHK009 - Can SC-002 (recovery copy equals the music shown) be checked by loading the file independently? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK010 - Is the case of an unwritable recovery folder covered? [Edge Case, Spec Edge Cases]
- [x] CHK011 - Is the transition back to saved after the fault is removed defined? [Recovery, Spec US1 §2]

## Non-Functional Requirements

- [x] CHK012 - Are the badge texts required to avoid paths and to name the actions? [Privacy/Usability, Spec §FR-006]
- [x] CHK013 - Is keyboard access to Save Recovery Copy specified (menu command)? [Accessibility, Spec §FR-004]
- [x] CHK014 - Is "no network" implied for fault handling and recovery copies? [Gap]

## Dependencies and Evidence

- [x] CHK015 - Are dependencies on MG-335/337/342 recorded and is the simulated I/O case labelled in evidence? [Dependency, Spec Design basis]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; snapshot-not-copy backups with verified manifests, safe rotation, restore-as-new, honest disk-fault handling and process-kill power-loss evidence cross-checked against tests.
