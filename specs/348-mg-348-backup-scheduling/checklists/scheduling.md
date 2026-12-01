# Backup Scheduling Requirements Checklist: MG-348 Backup scheduling

**Purpose**: Reviewer-owned "unit tests for English" over spec.md and plan.md (retention safety, visibility, control)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer; focus: retention safety and
status visibility).

## Requirement Completeness

- [x] CHK001 - Is the exact condition under which a scheduled backup may be removed stated (count, quota, unique history)? [Completeness, Spec §FR-003]
- [x] CHK002 - Are the backup kinds that are never removed automatically enumerated (manual, named, unreadable)? [Completeness, Spec §FR-002, FR-004]
- [x] CHK003 - Are all status fields listed, including the sticky failure and over-quota? [Completeness, Spec §FR-005]
- [x] CHK004 - Are the studio commands and their keyboard reachability specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "due" defined relative to the newest scheduled backup and the interval? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK006 - Is "unique history" defined as version ids absent from the live song and every kept backup? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the moment a failure stops being shown defined? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the quota rule consistent with "no silent deletion of unique history" (over-quota shown instead of deleting)? [Consistency, Spec US1 §3, US3 §2]
- [x] CHK009 - Do the defaults in the spec, clarifications and data model agree (24 h, 7, 1 GiB, location)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-001 (0 versions unavailable) be checked by an oracle independent of the rotation code? [Measurability, Spec §SC-001]
- [x] CHK011 - Is it explicit that multi-day behavior is shown with a simulated clock, not wall-clock observation? [Measurability, Assumption]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are clock-backwards, missed-day catch-up, unreachable location and quota smaller than one backup covered? [Edge Case, Spec Edge Cases]
- [x] CHK013 - Is the behavior when removing a backup folder fails specified? [Exception Flow, Gap]

## Non-Functional Requirements

- [x] CHK014 - Is it stated that scheduling never writes the live song and never uses the network? [Completeness, Spec §FR-009]
- [x] CHK015 - Are status texts required to omit personal paths? [Privacy, Gap]
- [x] CHK016 - Are accessible names required for the status-bar indicator? [Accessibility, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK017 - Is the dependency on MG-347 manifests (version id lists) recorded? [Dependency, Spec Design basis]
- [x] CHK018 - Is the per-user settings storage assumption documented with its consequence (settings not in the song)? [Assumption]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; snapshot-not-copy backups with verified manifests, safe rotation, restore-as-new, honest disk-fault handling and process-kill power-loss evidence cross-checked against tests.
