# Startup Recovery Requirements Quality Checklist: MG-346 Startup recovery

**Purpose**: Reviewer-owned "unit tests for the requirements" of startup recovery (classification, actions, what is
reopened, no provider contact, invariants, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked; the lead reviews.

## Requirement Completeness

- [ ] CHK001 - Are the rules for clean, interrupted and dirty stated in terms of durable records only? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is everything the scan must report enumerated (head, drafts, proposals, tasks, next task, request decisions)? [Completeness, Spec §FR-005]
- [ ] CHK003 - Are all three actions and their exact effects defined, including what each never does? [Completeness, Spec §FR-003, §FR-006, §FR-007]

## Requirement Clarity

- [ ] CHK004 - Is "next task" defined unambiguously (which session, which order)? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is the default action and its non-destructive nature stated? [Clarity, Spec §Clarifications, §FR-003]
- [ ] CHK006 - Is the order of scan versus new session-start marker specified? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 - Are the markers consistent with MG-343 (stage at session start) and MG-345 (close checkpoint, task rule)? [Consistency, Spec §Design basis]
- [ ] CHK008 - Is Recover consistent with MG-339/MG-341 (uncertain attempts, explicit retry only)? [Consistency, Spec §FR-004, §US1]

## Acceptance Criteria Quality

- [ ] CHK009 - Can "same score, proposals and next task" be compared objectively (exact equality)? [Measurability, Spec §SC-001]
- [ ] CHK010 - Is "without provider contact" countable (requests before/after)? [Measurability, Spec §SC-002, Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are workspaces without checkpoints, versions after the last close and read-only second instances covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is an existing export target covered? [Edge Case, Spec §FR-007]
- [ ] CHK013 - Is a normal close followed by reopen required to show no prompt? [Coverage, Spec §US2]

## Non-Functional, Invariants and Human Control

- [ ] CHK014 - Is "no network" stated for all four operations? [Network, Spec §NFR-001]
- [ ] CHK015 - Is it stated that recovery never deletes or rewrites versions, locks, drafts or proposals? [Invariant, Spec §FR-003, §FR-004]
- [ ] CHK016 - Is it stated that nothing resumes or is resent without the person's choice? [Human control, Spec §Non-goals, §US2]
- [ ] CHK017 - Are keyboard access and accessible naming required for the recovery prompt? [Accessibility, Spec §NFR-003]
- [ ] CHK018 - Are reasons required to be free of paths and credentials? [Privacy, Spec §NFR-002]
- [ ] CHK019 - Is the evidence limited to a simulated stop with no power-cut claim? [Honesty, Spec §NFR-004]

## Evidence

- [ ] CHK020 - Is the evidence (core classification and recover tests, real-file studio tests incl. byte-equal read-only) identified? [Evidence, Plan §Testing]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Items are for the lead's review.
