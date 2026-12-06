# Build Requirements Quality Checklist: Album sequencing with relation objectives and exact permutation baseline

**Purpose**: Merge-gate review of the MG-765 requirements (completeness, clarity, consistency, exit codes, traceability, constraints)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is done. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 Is each part of the objective (relation, seam, profile violations; seam distance; input rank) defined with its unit and direction? [Completeness, Spec §FR-001]
- [x] CHK002 Are known-best-order scenarios defined for each objective part (key, tempo, seam, profile, tie)? [Completeness, Spec §US1]
- [x] CHK003 Are negative Given/When/Then defined (no album, unknown profile, unknown token, fewer than two measured tracks)? [Completeness, Spec §US3]
- [x] CHK004 Is the report content listed (chosen and current order, objectives, percentiles, method, orders, seed, distribution, curves)? [Completeness, Spec §US3-1, §FR-003, §FR-005]
- [x] CHK005 Is the behaviour defined when the relation plan does not match the number of measured tracks? [Gap, Plan §Design]

## Requirement Clarity

- [x] CHK006 Is the percentile formula stated, including how equal objectives count? [Clarity, Spec §FR-003]
- [x] CHK007 Is "seam distance" quantified (band widths, zero inside, unknown values excluded)? [Clarity, Spec §FR-001, §Edge Cases]
- [x] CHK008 Is each curve feature defined by its source measurement (planned energy, start tempo, notes per bar, mean pitch)? [Clarity, Spec §FR-005]
- [x] CHK009 Is the sampled method defined (100,000 orders, seed, current order included in the candidates)? [Clarity, Spec §FR-002, §FR-003]

## Requirement Consistency

- [x] CHK010 Do the Clarifications (R6-056 relation, tie-break, sampled above 8, offline) agree with FR-001..FR-004 and FR-008? [Consistency, Spec §Clarifications]
- [x] CHK011 Are the Edge Cases about plans without bands consistent with the seam-distance definition (unbanded metrics do not act)? [Consistency, Spec §Edge Cases, §FR-001]
- [x] CHK012 Is the positional reading of MG-759 steps consistent between spec Assumptions and plan Design? [Consistency, Spec §Assumptions, Plan §Design]

## Error and Exit-Code Semantics (R6-061)

- [x] CHK013 Are the exits per error code (ws.album.none 7, ws.album.token 2, ws.album.order_profile 5) and the Qt-free host refusal specified, with no new code? [Completeness, Spec §FR-006, §US3-3]
- [x] CHK014 Is the read-only side effect (the album is never changed) stated? [Clarity, Spec §FR-006, §US3-1]

## Acceptance Criteria and Traceability

- [x] CHK015 Is each success criterion measurable (5 of 5, 720 orders, 100,000 orders, 0 differing bytes, < 30 s)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK016 Is each user story traced to a named test and is the ctest line given? [Traceability, Spec §US1-3, §FR-010]
- [x] CHK017 Is the evidence location named (.autonomy/evidence/MG-765/)? [Traceability, Spec §FR-010]
- [x] CHK018 Is the dependency on MG-759 (implement waits until it is on main) recorded? [Dependency, Spec §Status, Plan §Pipelining]

## Constraints (Qt-free core, offline, privacy)

- [x] CHK019 Is the Qt-free placement of the analysis stated? [Constraint, Spec §FR-008]
- [x] CHK020 Are offline, no-network, no-process, write-nothing and no-personal-data rules stated? [Constraint, Spec §FR-008]
- [x] CHK021 Is the wording rule (positions among the album's own orders, not a judgement of the music) stated? [Constraint, Spec §FR-009]

## Notes

- Items are checked by the feature agent during the checklist review (preamble S4.1) and confirmed by the lead at merge.
