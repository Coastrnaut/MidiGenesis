# Notifications Requirements Checklist: MG-400 Progress and notifications

**Purpose**: Unit tests for the requirements of nonmodal status, actionable errors and job summaries
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 - Are all notice sources (save, job, status, export, provider) and their mapping to severities listed? [Completeness, Spec §FR-001, contracts]
- [x] CHK002 - Are the MG-313 fields (happened, safe, not saved, actions) required for error banners? [Completeness, Spec §US2]
- [x] CHK003 - Are the remaining legitimate modal dialogs enumerated? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK004 - Is "routine work" defined by an explicit operation list for measurement? [Clarity, Spec §SC-001]
- [x] CHK005 - Is the coalescing key rule unambiguous? [Clarity, Spec §FR-002, data-model.md]
- [x] CHK006 - Is the banner selection rule (most severe, newest) defined? [Clarity, data-model.md]

## Requirement Consistency

- [x] CHK007 - Do save-failure texts agree with the MG-313 messages and the MG-397 header? [Consistency]
- [x] CHK008 - Is the job summary consistent with "actual counts, no percentage or estimate"? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK009 - Are SC-001..SC-004 objectively measurable (0 modals, 1 notice per job, 4 fields)? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK010 - Is the bounded history (200) and drop order specified? [Edge Case, Spec Edge Cases]
- [x] CHK011 - Is resolution of a sticky error by its source specified (save succeeds)? [Recovery, Spec §FR-003]
- [x] CHK012 - Is dismissal semantics specified (resolved but kept)? [Coverage, contracts]

## Network, Privacy, Durability, Control

- [x] CHK013 - Is it stated that the notification model contacts nothing and stores nothing in the song? [Spec §FR-008]
- [x] CHK014 - Is the no-added-paths/keys rule for notice text specified? [Privacy, Edge Cases]
- [x] CHK015 - Is it explicit that pausing paid work on save failure is unchanged (notice only reports)? [Durability, Gap]

## Accessibility and Keyboard

- [x] CHK016 - Are keyboard reachability and spoken names required for banner actions, list and details? [Spec §FR-004, SC-004]
- [x] CHK017 - Is announcement of new errors without moving focus required? [Accessibility, research S724, Gap]

## Evidence and Regression

- [x] CHK018 - Are classic status bar and Jobs dock required unchanged with regression suites named? [Regression, Spec Edge Cases, plan]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; honest save header, explicit-apply inspector, parity-tested dock consolidation, non-modal notifications and single-run command palette cross-checked against tests.
