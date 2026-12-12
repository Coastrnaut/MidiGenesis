# Git Safety Requirements Checklist: agent_slot branch protection

**Purpose**: Requirements-quality review of MG-3441 (git safety of slot preparation)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the work is done.
`/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Are all three branch cases (new, contained, unmerged) given an outcome? [Completeness, Spec §FR-001, FR-004, FR-005]
- [x] CHK002 - Is the content of the refusal message (branch name, commit count, how to override) specified? [Completeness, Spec §FR-001]
- [x] CHK003 - Is "unchanged" defined for the refusal (branch tip, slot branch, commit, files, worktree list)? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 - Is "commits not on main" defined precisely (reachability from BASE, not tip equality)? [Clarity, Spec §Key Entities, Clarifications]
- [x] CHK005 - Is the effect of RESET_BRANCH=ON stated unambiguously (reset vs keep)? [Clarity, Spec §FR-003, Clarifications]

## Requirement Consistency

- [x] CHK006 - Do the spec and the ledger acceptance agree on the flag's effect, with the reading recorded? [Consistency, Spec §Assumptions]
- [x] CHK007 - Is BASE used consistently where the brief says "main"? [Consistency, Spec §Edge Cases]

## Scenario and Edge Case Coverage

- [x] CHK008 - Is the order of the new refusal relative to the existing dirty-slot refusal and slot creation specified? [Coverage, Spec §Edge Cases]
- [x] CHK009 - Is the case of a slot that does not exist yet covered (nothing created on refusal)? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 - Does a success criterion name the test and the observable that proves the branch was not moved? [Measurability, Spec §SC-001, FR-006]
- [x] CHK011 - Is the change allowed to existing slot tests bounded (only cases that relied on a silent reset)? [Measurability, Spec §SC-002]

## Notes

- Review 2026-12-12: CHK008 was fixed in spec.md (order of the refusals) before ticking; the rest were met as written.
- Reviewer: the feature agent, before `/speckit-analyze`.
