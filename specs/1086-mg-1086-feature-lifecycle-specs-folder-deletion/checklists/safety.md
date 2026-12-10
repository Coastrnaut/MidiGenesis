# Safety and Record-Preservation Requirements Checklist: Feature lifecycle and specs/ folder deletion (MG-1086)

**Purpose**: Unit tests for the requirements text: owner rule, refusal, exact deletion, negative cases
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 - Is the owner rule (no real specs/ deletion before X06 and an owner amendment) stated as a requirement, not only as background? [Completeness, Spec §Clarifications, §FR-008]
- [ ] CHK002 - Are all fields of the authorization record and the rule for each field specified? [Completeness, Spec §FR-005, data-model]
- [ ] CHK003 - Are all block conditions of plan listed with their diagnostic codes? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the order of checks in apply (authorization first, then re-check, then delete, then verify) specified? [Completeness, Spec §FR-005, §FR-006]
- [ ] CHK005 - Is the content of the deletion plan (head, features, files with digest) specified? [Completeness, Spec §Key Entities]
- [ ] CHK006 - Are the requirements for proving the real tree is unchanged by the refusal case defined (which state is compared)? [Completeness, Spec §US3, §SC-003]

## Requirement Clarity

- [ ] CHK007 - Is "eligible" defined by objective conditions (reachable citation, equal digests, no reader, clean)? [Clarity, Spec §Clarifications, §FR-002]
- [ ] CHK008 - Is "reader" defined precisely, including its exemptions? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Are the four lifecycle states defined so each feature falls in exactly one? [Clarity, Spec §FR-001, §Clarifications]
- [ ] CHK010 - Is "no recursive or wildcard delete" stated as a testable requirement? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK011 - Are exit codes consistent across spec stories, FRs and the CLI contract (0, 1, 2, 3)? [Consistency, Spec §US3, contracts/cli.md]
- [ ] CHK012 - Is the definition of `blocked` consistent between Clarifications, FR-001 and the data model? [Consistency]
- [ ] CHK013 - Do the Edge Cases (stale plan, dirty tree, path outside specs/) match codes named in FRs or the contract? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK014 - Does each acceptance criterion (AC04, AC06) map to a named test with a measurable pass condition? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK015 - Is the "count proof" of AC04 defined with concrete counts? [Measurability, Spec §US1]
- [ ] CHK016 - Is the evidence for "only eligible spec files removed, no production/config/tool files touched" objectively checkable? [Measurability, Spec §US2]

## Scenario Coverage

- [ ] CHK017 - Are negative scenarios defined for each refusal reason (missing, untracked, modified, wrong digest, wrong features)? [Coverage, Spec §US3]
- [ ] CHK018 - Is the squash/lost-ancestry scenario covered for the lifecycle (not only MG-1003's verify)? [Coverage, Spec §US1 scenario 3]
- [ ] CHK019 - Is the recovery path after a staged mismatch (nothing committed, index left for inspection) specified? [Coverage, Recovery, contracts/cli.md]

## Edge Case Coverage

- [ ] CHK020 - Are a shallow clone, a null spec_path and a hand-edited plan addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK021 - Is an authorization record located outside the repository addressed? [Edge Case, data-model]

## Non-Functional Requirements

- [ ] CHK022 - Is the no-network requirement (no fetch or transport) specified for every Git call? [Security, Spec §FR-007]
- [ ] CHK023 - Is it specified that the tool never commits, never moves refs and never pushes? [Security, Spec §FR-006, plan constraints]

## Dependencies & Assumptions

- [ ] CHK024 - Is the dependency on MG-1003's citation file format stated? [Dependency, Spec §Assumptions]
- [ ] CHK025 - Is the AC06 "clean build with docs absent" evidence explicitly deferred to the owner wave with a reason? [Assumption, Spec §Assumptions]
- [ ] CHK026 - Is the boundary that this feature adds no authorization record to this repository stated? [Scope, Spec §FR-008]

## Notes

- Items are evaluated against spec.md, plan.md, data-model.md and contracts/cli.md before `/speckit-analyze`.
