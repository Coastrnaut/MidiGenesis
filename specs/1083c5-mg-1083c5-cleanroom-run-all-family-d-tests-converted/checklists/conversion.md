# Conversion Requirements Checklist: MG-1083c5 clean room and run all

**Purpose**: Unit tests for the requirements of the family D conversion (requirements quality, not implementation)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text satisfies the criterion; it does not mean the work is done.

## Assertion Map Completeness

- [x] CHK001 - Is a one-to-one map required from every old assertion of both checks and their helper functions? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the source of every expected value restricted (hand-written or the oracle's outputs)? [Clarity, Spec §FR-003]
- [x] CHK003 - Is it stated how assertions not reachable by any mutant are recorded? [Coverage, Spec §FR-004]

## Side-by-side and Mutant Proof

- [x] CHK004 - Is the order "proof before deletion" stated as a requirement? [Completeness, Spec §FR-004]
- [x] CHK005 - Is a mutant defined precisely (which file, how the tests are pointed at it)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the agreement criterion (same verdict per test, 100%) measurable? [Measurability, Spec §SC-003]
- [x] CHK007 - Are the oracle and the subject both named as subprocesses that stay unchanged? [Consistency, Spec §FR-005]

## Shared-port Reuse

- [x] CHK008 - Is reuse of the existing compiled planting and clean-room ports required, with no second copy? [Completeness, Spec §FR-006]
- [x] CHK009 - Is the handling of a helper that lives inside another converted program (the bundle rewrite) specified? [Clarity, Spec §Clarifications]

## Census and Record Updates

- [x] CHK010 - Are the census, family D map, slice plan, MG-965 reconciliation and honesty reasons all named? [Completeness, Spec §FR-007]
- [x] CHK011 - Is a disposition given for each of the six c5 files? [Coverage, Spec §Clarifications, §FR-007]
- [x] CHK012 - Is the measurable end state (0 rows naming MG-1083c5, completion comment) stated? [Measurability, Spec §SC-004]

## Prohibitions

- [x] CHK013 - Are registration/deviation files, frozen records, evidence_registry/frozen.json, gated specs, pinned docs and live experiment Python excluded? [Completeness, Spec §FR-008]
- [x] CHK014 - Are the holdout exclusion and the no-provider rule stated? [Completeness, Spec §FR-008]
- [x] CHK015 - Is the repository-registry dry run limited to reading? [Clarity, Spec §Edge Cases]

## Kept Test Properties

- [x] CHK016 - Are names, labels, timeouts, environment, pass and fail regexes and pass lines required unchanged? [Completeness, Spec §FR-001, §Edge Cases]
- [x] CHK017 - Are the declared volatile fields (stamp, environment part, manifest hash) listed and limited? [Clarity, Spec §Clarifications, §Edge Cases]
- [x] CHK018 - Is the failure behaviour when the oracle cannot be found specified? [Edge Case, Spec §Edge Cases]

## Notes

- Items are reviewed against spec.md, plan.md and contracts/ before /speckit-analyze.
- Review 2026-12-10 (agent, slot-5): each item checked against spec.md, plan.md and contracts/harness-cli.md. CHK017
  failed first (the run-all manifest_sha256 blanking and the commit-mode environment part were not in the spec's edge
  cases); spec.md Edge Cases now lists all three normalizations. All 18 met after that fix.
