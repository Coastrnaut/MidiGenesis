# Fault-injection Requirements Checklist: MG-562 Crash during manual edit

**Purpose**: Reviewer-owned check of the quality of the MG-562 requirements (transient-loss bound, distinguishability,
acknowledged-edit recovery, statement-level atomicity, locks, no window, labelling).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation
is complete. Generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Is "acknowledged" defined for a manual edit (the store returned, badge "Saved")? [Completeness, Spec §Clarifications]
- [ ] CHK002 - Are both kinds of allowed transient loss (preview, pending edit) enumerated, and nothing else? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are the kill points inside the commit enumerated exhaustively (every statement, both phases)? [Completeness, Spec §FR-001, §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is the loss bound quantified (maximum delay 2000 ms) and shown by a check beyond it? [Clarity, Spec §Clarifications, §FR-004]
- [ ] CHK005 - Is "clearly distinguished" tied to an observable signal at the time of loss (badge text, pending flag)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK006 - Are the autosave settings consistent with the studio window's (500/2000 ms) rather than test-only values? [Consistency, Spec §Design basis]
- [ ] CHK007 - Is the statement-level expectation (edit exactly after COMMIT) consistent with MG-561's all-or-nothing rule? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001..SC-004 countable per kill point? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Is the deterministic debounce kill (no event loop) and its timing limitation documented? [Coverage, Spec §Edge Cases, §Assumptions]
- [ ] CHK010 - Are locked track and locked note required unchanged at every kill? [Coverage, Spec §Edge Cases, §FR-002]

## Non-Functional Requirements

- [ ] CHK011 - Is "no window on screen" required for the helper and test? [Constraint, Spec §FR-007]
- [ ] CHK012 - Is the process-kill versus power-cut limitation stated? [Honesty, Spec §Assumptions]

## Dependencies and Assumptions

- [ ] CHK013 - Is the constraint "studio document used through its public API only" (parallel undo-grouping work) recorded? [Dependency, Spec §Design basis]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
