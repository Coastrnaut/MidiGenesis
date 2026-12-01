# Fault Requirements Checklist: MG-563 Disk full and access failure

**Purpose**: Reviewer-owned "unit tests for English" over spec.md and plan.md (save truthfulness, fault coverage, recovery and export)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer).

## Requirement Completeness

- [x] CHK001 - Are all five failure kinds (disk full, quota, locked, permission, I/O) named with how each is produced? [Completeness, Spec §FR-006]
- [x] CHK002 - Is the state after an uncertain-outcome failure (change stored, error reported) fully specified? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 - Are both recovery paths (recovery copy of shown music, archive of last saved version) specified with location rules? [Completeness, Spec §FR-005]
- [x] CHK004 - Are checkpoint (draft/session) failures covered in addition to version saves? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "saved indicator never false" defined by a measurable comparison against an independent reader? [Clarity, Spec §FR-001, data-model I1]
- [x] CHK006 - Is "every write step" bounded (how the steps are enumerated)? [Clarity, Plan §Testing]
- [x] CHK007 - Is it explicit which faults are real and which are simulated? [Clarity, Spec §FR-006, SC-004]

## Requirement Consistency

- [x] CHK008 - Is the confirmation rule consistent with the MG-342 stale-refusal rule (no silent discard of different music)? [Consistency, contracts/autosave-confirmation.md]
- [x] CHK009 - Do the path-free message requirements match MG-350's classification contract? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..SC-004 objectively countable from test output? [Measurability, Spec §SC]
- [x] CHK011 - Is "exactly once" (no duplicate version) defined by version counts? [Measurability, Spec §FR-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are open-time refusals (file cannot be opened writable) distinguished from write-time failures? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is export while another process holds the write lock addressed? [Coverage, Spec §FR-005]
- [x] CHK014 - Is quota reached part-way through a series of edits addressed (earlier edits stay saved)? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 - Is the no-network property stated (no provider contacted by any recovery path)? [Gap, Constitution III]
- [x] CHK016 - Are safety limits for real faults stated (no real disk filled, ACL changes confined to a temp folder and undone)? [Assumption, Spec §Assumptions]
- [x] CHK017 - Is keyboard/accessibility impact stated (no new UI; badge text is the studio's existing accessible text)? [Coverage, Spec §Non-goals]
- [x] CHK018 - Is paid-work pausing on failure required for every kind? [Completeness, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK019 - Are the reused contracts (MG-337, MG-342, MG-343, MG-350, MG-353) referenced? [Traceability, Spec header]
- [x] CHK020 - Is the exclusion of the studio window justified and its coverage gap recorded? [Assumption, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; simulated faults on real files; hardware faults, real NTFS quotas and a second machine stay owner checks
