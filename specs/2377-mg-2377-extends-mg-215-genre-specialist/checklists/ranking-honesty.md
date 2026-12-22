# Ranking Honesty Checklist: MG-2377 Extends MG-215 Genre specialist

**Purpose**: Requirements-quality review of the style-ranking change check
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement written well enough; it is not implementation status.

## Requirement Completeness

- [ ] CHK001 - Is the source of the "promised score" (the proposal's stated core-target score) named? [Completeness, Spec §FR-002, §Assumptions]
- [ ] CHK002 - Are both ranking surfaces (the review list and its JSON form) required to agree? [Completeness, Spec §FR-004a]
- [ ] CHK003 - Is the path by which the song changes (staged proposal, the person's approval) required? [Completeness, Spec §FR-001]

## Requirement Clarity

- [ ] CHK004 - Is the tie rule (catalog order) stated? [Clarity, Spec §FR-003]
- [ ] CHK005 - Is "first five" bounded for a catalog with fewer profiles? [Clarity, Spec §US1 scenario 2]
- [ ] CHK006 - Is the comparison exact rather than tolerance-based? [Clarity, Clarifications]
- [ ] CHK007 - Is the choice of target profile deterministic? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK008 - Is "order changes explained by score" consistent with the tie rule (no unexplained swap of equal scores)? [Consistency, Spec §FR-003, §FR-004]
- [ ] CHK009 - Does the requested-profile rule (FR-005) agree with MG-215's statement that the ranking is the song's match ranking? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK010 - Are the success criteria countable (1 of 1 proposals, 100% of profiles, 1 of 1 planted)? [Measurability, Spec §SC-001..003]

## Scope and Assumptions

- [ ] CHK011 - Is it stated that no product behaviour, output or golden changes? [Scope, Spec §FR-006]
- [ ] CHK012 - Is the mapping of the cli-lab-rank-output label to the review ranking stated with its reason? [Assumption, Spec §Assumptions]
- [ ] CHK013 - Is the case where no profile can be targeted addressed? [Edge Case, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
