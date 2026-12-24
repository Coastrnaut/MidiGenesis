# Deciding Pair Checklist: Album arc, the deciding pair

**Purpose**: Unit tests for the requirements of the deciding pair (reviewer, standard)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it is not implementation progress.

## Requirement Clarity

- [x] CHK001 - Is the adjacent pair named by every rule of every frozen profile defined? [Clarity, Spec §FR-001, Clarifications] (reader ae11, 2026-12-23)
- [x] CHK002 - Are "chosen order" and "next best order" defined without ambiguity, including ties at the next score? [Clarity, Spec §FR-003, §FR-004] (reader ae11, 2026-12-23)
- [x] CHK003 - Is the deciding site's selection rule defined so that it always exists when the scores differ? [Clarity, Spec §FR-005, research] (reader ae11, 2026-12-23)
- [x] CHK004 - Is the relation "number of sites equals the profile score" stated as a requirement? [Clarity, Spec §FR-001] (reader ae11, 2026-12-23)

## Requirement Completeness

- [x] CHK005 - Are the report members (orders, scores, rule, pair, statement) listed with their null cases? [Completeness, contract, data-model] (reader ae11, 2026-12-23)
- [x] CHK006 - Is the behaviour without a profile, and without the option, specified? [Completeness, Spec §FR-002, Clarifications] (reader ae11, 2026-12-23)

## Scenario and Edge Coverage

- [x] CHK007 - Is the no-next-best case (all orders equal) covered? [Edge Case, Spec §FR-006] (reader ae11, 2026-12-23)
- [x] CHK008 - Is the case where the album order is not the best covered? [Edge Case, Spec §Edge Cases] (reader ae11, 2026-12-23)
- [x] CHK009 - Are albums above 8 tracks (sampled orders) covered by the same definitions? [Coverage, Spec §FR-004] (reader ae11, 2026-12-23)

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-001 be checked independently of the product's own site function (from the songs' readings)? [Measurability, Spec §SC-001] (reader ae11, 2026-12-23)
- [x] CHK011 - Does the ledger fail condition (only the two scores) map to a planted report? [Traceability, Spec §SC-004] (reader ae11, 2026-12-23)

## Non-Functional

- [x] CHK012 - Are read-only, never reorders, deterministic, offline and no registry row stated? [Spec §FR-007] (reader ae11, 2026-12-23)
- [x] CHK013 - Is the unchanged MG-702 output stated measurably (byte-identical)? [Spec §SC-003] (reader ae11, 2026-12-23)
- [x] CHK014 - Is part 2 (the album panel) explicitly out of scope? [Scope, Spec §Input] (reader ae11, 2026-12-23)

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
