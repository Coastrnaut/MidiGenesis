# Journal Maintenance Requirements Quality Checklist: MG-344 Checkpoint compaction

**Purpose**: Reviewer-owned "unit tests for the requirements" of journal maintenance (no history deletion, bounded
size, readers never block the studio or fake "saved", warnings, invariants, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked; the lead reviews.

## Requirement Completeness

- [ ] CHK001 - Are all record kinds that must survive maintenance enumerated (versions, branches, checkpoints, events, candidates, decisions)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all thresholds (passive, reset, warning, interval, size limit) given with defaults and validation rules? [Completeness, Spec §FR-002, §FR-006]
- [ ] CHK003 - Are the contents of the maintenance report fully specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK004 - Is "deferred" defined by observable conditions (readers, busy writer, busy timeout)? [Clarity, Spec §FR-004]
- [ ] CHK005 - Is the difference between the journal fold and MG-343 draft checkpoints defined to avoid confusion? [Clarity, Spec §Terminology]
- [ ] CHK006 - Is "does not block the studio" quantified (request returns under 50 ms; edits not delayed)? [Clarity, Spec §SC-002, §SC-003]

## Requirement Consistency

- [ ] CHK007 - Is FR-005 (save status untouched) consistent with MG-337/MG-342 rules for saved and failed? [Consistency, Spec §FR-005]
- [ ] CHK008 - Are the reset-mode waiting rules consistent with "edits are not delayed"? [Consistency, Spec §Clarifications, §US2]

## Acceptance Criteria Quality

- [ ] CHK009 - Can "no history deletion" be verified objectively (counts and hashes before/after from an independent read)? [Measurability, Spec §Clarifications, §SC-001]
- [ ] CHK010 - Is SC-004 (warning shown) testable with a held reader? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are fallback-journal and read-only workspaces covered (not applicable)? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Is a storage error during maintenance specified as maintenance-only? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is the queued-request rule (no pile-up) specified? [Coverage, Spec §FR-003]
- [ ] CHK014 - Is recovery after the reader closes (next run completes) specified? [Recovery, Spec §US2/AC3]

## Non-Functional, Invariants and Human Control

- [ ] CHK015 - Is the absence of network access and Qt in the core policy stated? [Network, Spec §NFR-002]
- [ ] CHK016 - Is it stated that maintenance never changes locks, revisions or branch heads? [Invariant, Spec §FR-001]
- [ ] CHK017 - Is the warning wording required to avoid claiming data loss and to name an action for the person? [Human control, Spec §US3]
- [ ] CHK018 - Is it stated whether any new control needs keyboard access (status bar message only)? [Accessibility, Spec §NFR-004]
- [ ] CHK019 - Do reports exclude file paths and personal data? [Privacy, Spec §NFR-004]
- [ ] CHK020 - Is the no-power-cut-claim limit stated? [Honesty, Spec §NFR-003]

## Evidence

- [ ] CHK021 - Is the real-file evidence (folds, held reader, concurrent edit, counts/hashes) identified in the plan? [Evidence, Plan §Testing]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Items are for the lead's review.
