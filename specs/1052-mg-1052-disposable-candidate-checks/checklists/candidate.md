# Candidate Checks Requirements Quality: Disposable candidate checks (MG-1052)

**Purpose**: Unit tests for the requirements of the no-docs/no-Python run, the status rules, the mutation and
performance modes, honest not_run and misses, and owner rules
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; not implementation progress.

## Requirement Completeness

- [x] CHK001 - Are the contents of the trace (candidate, removed paths, hidden-Python facts, limits, selection, steps, counts) fully listed? [Completeness, Spec §FR-002]
- [x] CHK002 - Are the status rules of all three modes stated, including which outcome gives each status? [Completeness, Spec §FR-003, FR-004, FR-006]
- [x] CHK003 - Are the tracked data files and their required fields named? [Completeness, Spec §Key Entities]
- [x] CHK004 - Is the link to the MG-1051 checklist (kinds, areas, binding) specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is "Python hidden" defined concretely, including the disclosed launcher limit? [Clarity, Spec §Clarifications, FR-001]
- [x] CHK006 - Is "docs removed" defined (which paths, operator extras)? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is a "lost check" defined (baseline test absent from the candidate and not retired with a reason)? [Clarity, Spec §FR-005]
- [x] CHK008 - Is the default test selection of the disposable run stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 - Do the clarification "misses are not blockers" and FR-006 agree? [Consistency]
- [x] CHK010 - Is the treatment of skipped tests in the disposable run stated consistently between spec and plan? [Consistency, Gap]

## Acceptance Criteria Quality

- [x] CHK011 - Are R8F42-AC02, AC04 and AC06 each traced to a story and a success criterion? [Traceability]
- [x] CHK012 - Can SC-005 (source checkout unchanged) be measured objectively? [Measurability, Spec §SC-005]

## Scenario Coverage

- [x] CHK013 - Are negative scenarios given for every acceptance id (planted docs read, planted Python need, missing group, lost check)? [Coverage, Spec §US1-US3]
- [x] CHK014 - Is the binding behaviour when the copied commit is not HEAD specified? [Coverage, Gap]

## Edge Case Coverage

- [x] CHK015 - Are a bad commit, a skipped step, malformed data files, a retired entry without reason and a stale work folder addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is a work folder inside the source checkout addressed? [Edge Case, Gap]

## Honesty and Owner Rules

- [x] CHK017 - Is it stated that empty lists and unmeasured targets never pass? [Honesty, Spec §SC-004]
- [x] CHK018 - Is it stated that the real candidate run is not performed now and the areas stay not_run until it is? [Honesty, Spec §Clarifications]
- [x] CHK019 - Are the no-docs-step, no-timing and untouched-predecessor rules stated? [Owner rule, Spec §FR-010]

## Notes

- Evaluated 2026-12-09: 16 met as written; CHK010 fixed (FR-003 states skipped tests are counted and listed but do not
  change the status, as research R4), CHK014 fixed (FR-008 binds only when the copied commit is HEAD), CHK016 fixed
  (edge case: a work folder inside the checkout is refused). 19/19.
