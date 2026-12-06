# Build Readiness Checklist: Tool contract audit (MG-692)

**Purpose**: Requirements-quality review of the audit command, census, golden census and planted-defect tests before implementation
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are all sources of reachable tools (both MCP hosts, the merge-grant tools, the song tools) named? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are all fields of a tool row listed with their meaning? [Completeness, Spec §US1-3, Data model]
- [ ] CHK003 - Are all fields of a role row listed, including both binding sizes? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is every finding code listed with the names (tool, role, path) it carries? [Completeness, Spec §FR-003, §FR-005]
- [ ] CHK005 - Is the update path of the golden census (one documented command) specified? [Completeness, Spec §FR-009]
- [ ] CHK006 - Are the hosts on which the command is offered specified? [Completeness, Spec §FR-001]

## Requirement Clarity

- [ ] CHK007 - Is "closed schema" defined for every object position (root, nested properties, array items)? [Clarity, Spec §FR-003]
- [ ] CHK008 - Is "bounds present" defined per type, and is the treatment of numeric bounds stated? [Clarity, Spec §FR-003, Edge Cases]
- [ ] CHK009 - Is "strict" defined, and is the strict count of a role defined across the two bindings? [Clarity, Clarifications Q1, Assumptions]
- [ ] CHK010 - Is "mutating" defined in terms of the permission class and the forbidden capabilities? [Clarity, Spec §US1-3, §FR-005]
- [ ] CHK011 - Is the permission class of a song tool (no MCP capabilities) defined? [Clarity, Edge Cases]

## Requirement Consistency

- [ ] CHK012 - Is the failure output consistent between the user story, FR-008 and the contract (exit 5, code, message content)? [Consistency, Spec §US3-4, §FR-008]
- [ ] CHK013 - Is the 20-tool limit stated the same way in the stories, FR-005 and the clarifications? [Consistency]
- [ ] CHK014 - Do the census fields in the spec match the data model (including description_sha256)? [Consistency, Clarifications Q3]

## Acceptance Criteria Quality

- [ ] CHK015 - Does each planted defect in SC-003 map to exactly one documented finding code? [Measurability, Spec §SC-003]
- [ ] CHK016 - Is "golden census matches" defined as a byte comparison with a stated failure message? [Measurability, Spec §FR-009, §US4]
- [ ] CHK017 - Are the three named tests mapped to the stories they prove? [Traceability, Spec §SC-005, Plan]

## Scenario and Edge Case Coverage

- [ ] CHK018 - Is the behaviour for offline roles (empty subsets) specified? [Coverage, Edge Cases]
- [ ] CHK019 - Is the treatment of tools reachable only under a grant specified? [Coverage, Edge Cases]
- [ ] CHK020 - Is a role entry naming an unknown tool covered? [Coverage, Spec §FR-005]
- [ ] CHK021 - Are `--dry-run`, `--project` and the human (non-JSON) output specified? [Coverage, Edge Cases, Contract]

## Non-Functional Requirements

- [ ] CHK022 - Is determinism specified (no times, paths, build ids; same bytes per build)? [NFR, Spec §FR-006]
- [ ] CHK023 - Are the offline and no-write constraints stated (no provider, network, file write, process launch)? [NFR, Spec §FR-010]
- [ ] CHK024 - Is the privacy content of the census bounded (names, classes, counts, hashes only)? [NFR, Plan Constitution VII]

## Dependencies and Assumptions

- [ ] CHK025 - Are the predecessors (MG-644, MG-662, MG-651, MG-652) named with their status? [Dependency, Assumptions]
- [ ] CHK026 - Is the assumption that test injection never changes the product tables stated? [Assumption, Spec §FR-007]
- [ ] CHK027 - Are the evidence logs to be kept named? [Gap]

## Notes

- Items are reviewed against spec.md, plan.md and contracts/ before `/speckit-analyze`.
