# Retirement Safety Requirements Checklist: Retire obsolete checks and relabel (MG-1087)

**Purpose**: Unit tests for the requirements text: no lost invariant, no real retirement, stale references, TL-009
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 - Is the rule that no real check is retired or relabelled by this feature stated as a requirement? [Completeness, Spec §FR-007, §Clarifications]
- [ ] CHK002 - Are all fields of a retired row and of a relabel row, with their rules, specified? [Completeness, Spec §FR-001, data-model]
- [ ] CHK003 - Are all defect codes and the input-error cases of the policy listed? [Completeness, Spec §FR-002, §Edge Cases]
- [ ] CHK004 - Are the out-of-scope records (gated specs, frozen/registration/deviation files, pinned docs) named explicitly? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "still separately checked" defined by an objective rule (registered replacement with a named disposition)? [Clarity, Spec §FR-004]
- [ ] CHK006 - Is the set of files scanned for stale references defined, including exclusions? [Clarity, Spec §Clarifications, §FR-008]
- [ ] CHK007 - Is the TL-009 behaviour defined for recorded names versus unrecorded removals? [Clarity, Spec §FR-005]
- [ ] CHK008 - Is "whole-word" matching of a test name defined well enough to avoid matching a longer test name? [Clarity, Gap]

## Requirement Consistency

- [ ] CHK009 - Is the disposition-table rule (registered tests only) consistent with the retirement record (unregistered tests only)? [Consistency, Spec §Assumptions, data-model]
- [ ] CHK010 - Are the exit codes consistent between the spec, the contract and the success line? [Consistency, contracts/cli.md]

## Acceptance Criteria Quality

- [ ] CHK011 - Does R8F03-AC01 map to a named test with a measurable pass line and a planted negative? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is SC-004 (no forbidden file changed) objectively checkable? [Measurability, Spec §SC-004]

## Scenario Coverage

- [ ] CHK013 - Are the retired-still-registered, unguarded, stale-disposition, missing-target and stale-reference scenarios each covered? [Coverage, Spec §US1, §US2]
- [ ] CHK014 - Is the empty real table scenario covered? [Coverage, Spec §US3]

## Edge Case Coverage

- [ ] CHK015 - Are malformed-table cases (schema, order, duplicate, empty fields, self-replacement, retired replacement, both retired and relabelled) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is the behaviour for a malformed table in the TL-009 helper defined so it cannot hide removals? [Edge Case, Spec §FR-005]

## Non-Functional Requirements

- [ ] CHK017 - Are read-only, no-process, no-network and no-out/ constraints specified? [Security, Spec §FR-008]

## Dependencies & Assumptions

- [ ] CHK018 - Are the dependencies on MG-1004's disposition table and the CTest json-v1 list stated? [Dependency, plan Technical Context]
- [ ] CHK019 - Is it stated that deciding the 12 undecided rows is owner/research work at X06? [Assumption, Spec §Clarifications, §Assumptions]

## Notes

- Evaluated against spec.md, plan.md, data-model.md and contracts/cli.md before `/speckit-analyze`.
