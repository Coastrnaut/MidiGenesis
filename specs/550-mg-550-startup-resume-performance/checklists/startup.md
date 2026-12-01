# Startup/Resume Requirements Quality Checklist: MG-550

**Purpose**: Unit tests for the open-progress, cancellation and measurement requirements (reviewer, before merge)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` = reviewer judged the requirement quality satisfied. Generated unchecked.

## Requirement Completeness

- [ ] CHK001 - Are all open phases listed in order, with which ones may be cancelled? [Completeness, Spec §FR-001, contracts]
- [ ] CHK002 - Is the state after a cancel fully specified (lock, attachment, files, records)? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are the measured operations and repetitions enumerated per case? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are creation of a new workspace and a schema upgrade addressed for cancellation? [Edge Case, Spec Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "progress visible" made concrete (phase text, fraction, 500 ms appearance delay)? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is "cancellation safe" defined by observable outcomes (bytes unchanged, lock released)? [Clarity, Spec §SC-001]
- [ ] CHK007 - Is it explicit that phases still run on the UI thread and that this is reported, not hidden? [Clarity, Spec Clarifications]

## Requirement Consistency

- [ ] CHK008 - Is "no promised speeds" consistent with every success criterion (no time thresholds)? [Consistency, Spec §NFR-002]
- [ ] CHK009 - Are the archive-import scope statements consistent between context, FR-004, non-goals and SC-003? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Can phase-order and fraction monotonicity be verified objectively? [Measurability, Spec §SC-002]
- [ ] CHK011 - Is the statistic (nearest-rank p95 over 5 runs) defined? [Measurability, data-model]

## Scenario / Edge Coverage

- [ ] CHK012 - Are failed opens (locked read-only, damaged) covered for progress behaviour? [Exception Flow, Spec Edge Cases]
- [ ] CHK013 - Is the recovery-needed path (unclean previous session) part of the measured and progress scenarios? [Coverage, Spec Clarifications]

## Non-Functional / Dependencies

- [ ] CHK014 - Is the Qt-free placement of the phase model stated? [Spec §NFR-001]
- [ ] CHK015 - Is the dependency on MG-352/MG-354 (safety copy, archive import) recorded? [Dependency]
- [ ] CHK016 - Is keyboard/screen-reader access to the progress dialog (Cancel) considered? [Gap, Accessibility]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
