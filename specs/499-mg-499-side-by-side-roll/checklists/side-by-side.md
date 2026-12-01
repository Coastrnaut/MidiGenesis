# Side-by-side Roll Requirements Quality Checklist: MG-499

**Purpose**: Reviewer-owned unit tests for the requirements of MG-499 (synchronization, immutability, intentional
promotion, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked.

## Requirement Completeness

- [ ] CHK001 - Are all synchronized view properties enumerated, and the per-roll properties that are not synchronized named? [Completeness, Spec §FR-002, Clarifications]
- [ ] CHK002 - Is every edit path that must be refused (note edits, drawing, controller lanes, keyboard edits) covered? [Completeness, Spec §FR-004]
- [ ] CHK003 - Are the side labels' contents (version, role, profile, mock flag) specified? [Completeness, Spec §FR-001]

## Requirement Clarity

- [ ] CHK004 - Is "intentional promotion" defined as confirmation followed by a request handled by the existing approval path? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK005 - Is the synchronization unit (ticks, not seconds) stated? [Clarity, Spec Edge Cases]
- [ ] CHK006 - Is the treatment of notes without a counterpart in selection stated? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK007 - Is the immutability requirement consistent with allowing selection (view state)? [Consistency, Clarifications]
- [ ] CHK008 - Is the promotion path consistent with MG-454/MG-329 approval (stale refusal remains)? [Consistency, Spec US4]

## Acceptance Criteria Quality

- [ ] CHK009 - Is immutability measurable across songs, stored candidate, workspace events and the main head? [Measurability, Spec §SC-002]
- [ ] CHK010 - Is synchronization measurable after both pointer and keyboard navigation? [Measurability, Spec §SC-001]
- [ ] CHK011 - Are promotion outcomes countable (0 without, 1 with confirmation)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are missing candidates, unreadable bases and direct song comparisons (no promotion) covered? [Coverage, Spec Edge Cases]
- [ ] CHK013 - Is the declined-confirmation path specified? [Coverage, Spec US4]

## Non-Functional Requirements

- [ ] CHK014 - Are accessible names and keyboard reachability required for every control? [Coverage, Spec §FR-007]
- [ ] CHK015 - Is the absence of writes and provider contact stated? [Coverage, Spec §FR-005]
- [ ] CHK016 - Is the Qt-free core constraint stated for synchronization and mapping? [Completeness, Spec §NFR-001]

## Dependencies and Assumptions

- [ ] CHK017 - Are dependencies on the layered roll, MG-363 and MG-454 named with data ownership unchanged? [Dependency, Spec header]
- [ ] CHK018 - Is the host's responsibility for connecting the promotion request documented? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead (18 items).
