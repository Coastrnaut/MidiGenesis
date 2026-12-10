# Conversion Requirements Checklist: MG-1083c5 clean room and run all

**Purpose**: Unit tests for the requirements of the family D conversion (requirements quality, not implementation)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text satisfies the criterion; it does not mean the work is done.

## Assertion Map Completeness

- [ ] CHK001 - Is a one-to-one map required from every old assertion of both checks and their helper functions? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the source of every expected value restricted (hand-written or the oracle's outputs)? [Clarity, Spec §FR-003]
- [ ] CHK003 - Is it stated how assertions not reachable by any mutant are recorded? [Coverage, Spec §FR-004]

## Side-by-side and Mutant Proof

- [ ] CHK004 - Is the order "proof before deletion" stated as a requirement? [Completeness, Spec §FR-004]
- [ ] CHK005 - Is a mutant defined precisely (which file, how the tests are pointed at it)? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the agreement criterion (same verdict per test, 100%) measurable? [Measurability, Spec §SC-003]
- [ ] CHK007 - Are the oracle and the subject both named as subprocesses that stay unchanged? [Consistency, Spec §FR-005]

## Shared-port Reuse

- [ ] CHK008 - Is reuse of the existing compiled planting and clean-room ports required, with no second copy? [Completeness, Spec §FR-006]
- [ ] CHK009 - Is the handling of a helper that lives inside another converted program (the bundle rewrite) specified? [Clarity, Spec §Clarifications]

## Census and Record Updates

- [ ] CHK010 - Are the census, family D map, slice plan, MG-965 reconciliation and honesty reasons all named? [Completeness, Spec §FR-007]
- [ ] CHK011 - Is a disposition given for each of the six c5 files? [Coverage, Spec §Clarifications, §FR-007]
- [ ] CHK012 - Is the measurable end state (0 rows naming MG-1083c5, completion comment) stated? [Measurability, Spec §SC-004]

## Prohibitions

- [ ] CHK013 - Are registration/deviation files, frozen records, evidence_registry/frozen.json, gated specs, pinned docs and live experiment Python excluded? [Completeness, Spec §FR-008]
- [ ] CHK014 - Are the holdout exclusion and the no-provider rule stated? [Completeness, Spec §FR-008]
- [ ] CHK015 - Is the repository-registry dry run limited to reading? [Clarity, Spec §Edge Cases]

## Kept Test Properties

- [ ] CHK016 - Are names, labels, timeouts, environment, pass and fail regexes and pass lines required unchanged? [Completeness, Spec §FR-001, §Edge Cases]
- [ ] CHK017 - Are the declared volatile fields (stamp, environment part, manifest hash) listed and limited? [Clarity, Spec §Clarifications, §Edge Cases]
- [ ] CHK018 - Is the failure behaviour when the oracle cannot be found specified? [Edge Case, Spec §Edge Cases]

## Notes

- Items are reviewed against spec.md, plan.md and contracts/ before /speckit-analyze.
