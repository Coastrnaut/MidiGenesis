# Conversion Equivalence Checklist: MG-1083b

**Purpose**: Unit tests for the requirements of the runner slice conversion (requirements quality, not implementation)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all old tests in scope (both modes of test_deviation.py and test_unvalidated_method.py) named with their CTest names? [Completeness, Spec §FR-001]
- [x] CHK002 Is every family D row naming MG-1083b given a disposition (converted, reclassified or moved)? [Completeness, Spec §FR-006]
- [x] CHK003 Is the evidence that must exist before deletion (assertion maps, side-by-side logs, mutation log) named? [Completeness, Spec §FR-004]
- [x] CHK004 Is the MG-721 evidence record's content (keys) specified for the converted refusal test? [Completeness, Spec §FR-005, Clarifications]

## Requirement Clarity

- [x] CHK005 Is "one to one" defined as one new assertion id per old assertion, with moved subjects named? [Clarity, Spec §FR-002]
- [x] CHK006 Is the source of every expected value stated (hand-written or fixture `expect`), excluding the code under test? [Clarity, Spec §FR-003]
- [x] CHK007 Is the native successor of the planted mode named, and is the reason the subject moves stated? [Clarity, Spec §Edge Cases, Assumptions]
- [x] CHK008 Are the end-to-end replacements of the oracle-internal assertions (call log, cluster count, method ids) specified with their expected values? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 Do the registration requirements (names, labels, timeouts, pass lines unchanged) agree between FR-001 and the acceptance scenarios? [Consistency, Spec §FR-001]
- [x] CHK010 Is the stats-oracle retention (owner Q1) consistent between the input, FR-006 and the edge cases? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..SC-004 countable without reading the implementation? [Measurability, Spec §SC]
- [x] CHK012 Is "each new assertion caught by a planted mutation" measurable per assertion id? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK013 Are negative scenarios (a changed expected class, a dropped finding, a gate letting a run through) given for each story? [Coverage, Spec §US1-US2]
- [x] CHK014 Is the null analysis-commit time (no git history) case addressed? [Edge Case, Spec §Clarifications]
- [x] CHK015 Are the exit-code cases 0/2/3 of the report commands kept? [Coverage, Spec §US1 scenario 2]

## Safety Boundaries

- [x] CHK016 Does the spec forbid edits to registration and deviation files, frozen records, evidence_registry/frozen.json, gated specs and pinned docs? [Coverage, Spec §FR-007]
- [x] CHK017 Does the spec forbid reading holdout paths and touching live scripts/experiments Python? [Coverage, Spec §FR-007]
- [x] CHK018 Is the rule "no deletion while imported" (R8F35-AC02) reflected for oracle_runner.py? [Consistency, Spec §FR-006]

## Dependencies and Assumptions

- [x] CHK019 Is the dependency on MG-1085 accepting the runner fixture analyses recorded as a reversible assumption? [Assumption, Spec §Assumptions]
- [x] CHK020 Is the retained runner and oracle (lead rule T4, owner Q1) stated as an assumption? [Assumption]

## Notes

- `/speckit-implement` reads checklist state; it does not modify markers.
- Review 2026-12-10 (agent, before analyze): all 20 items evaluated against spec.md, plan.md and research.md and met;
  no spec change needed (CHK018: the Input's R8F35-AC02 and FR-006 keep oracle_runner.py while imported).
