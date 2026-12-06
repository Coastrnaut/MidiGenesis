# Build and test requirements checklist: MG-683 Round 6 scripted journeys

**Purpose**: Review the quality of the requirements for the journeys test before tasks (build domain)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

## Requirement Completeness

- [x] CHK001 Is every instrument named in the ledger scope (brief to plan to song, adherence, screen, reproduce, export report, promote) mapped to at least one step? [Completeness, Spec FR-001, Plan Design]
- [x] CHK002 Are the inputs of every step named (brief main-01, targets sidecar, MGL plan, labelled reference fixture)? [Completeness, Spec Assumptions, Plan Technical Context]
- [x] CHK003 Is the expected outcome of each measuring step stated (adherence pass, screen clear, reproduce reproduced)? [Completeness, Spec US1/AC1]
- [x] CHK004 Are the MCP grants needed for the journey (propose, merge into main) stated? [Completeness, Spec US2/AC1, Plan MCP journey]
- [x] CHK005 Is the evidence file named and its content defined? [Completeness, Spec FR-007, Contract journeys.md, Data model Transcript]

## Requirement Clarity

- [x] CHK006 Is "deterministic field" defined by an explicit list, and are wall-clock ids excluded? [Clarity, Spec FR-003, Edge Cases, Research R1]
- [x] CHK007 Is "zero outbound connections" defined by a checkable condition rather than an unmeasured claim? [Clarity, Spec FR-004, Clarifications, Research R5]
- [x] CHK008 Is the golden format specified precisely enough to compare line by line? [Clarity, Plan Goldens and update path]
- [x] CHK009 Is the failure message content (journey, step, field) specified? [Clarity, Spec US3/AC1, Contract]
- [x] CHK010 Are the step counts in the success criteria consistent with the plan's step tables (17 CLI, 9 MCP)? [Consistency, Spec SC-001, Plan Design]

## Requirement Consistency

- [x] CHK011 Do the clarifications (promotion on its own workspace) agree with FR-001 and the plan's workspace split? [Consistency, Spec Clarifications, Plan Design]
- [x] CHK012 Does the "no Python" constraint agree with the owner rule and the test placement (tests/journeys/r6/ is not an allowed Python location)? [Consistency, Spec FR-007, Plan Constraints]
- [x] CHK013 Is the test name the same everywhere (`cli.r6_journeys`)? [Consistency, Spec FR-007, Plan, Contract]

## Scenario and Edge Case Coverage

- [x] CHK014 Is the behaviour on an unexpected exit code of a step defined (stop and name the step)? [Coverage, Spec Edge Cases]
- [x] CHK015 Is the event-id collision case addressed (one clock per writing step)? [Coverage, Spec Edge Cases, Research R2]
- [x] CHK016 Is the planted-change self-test defined as running on every invocation? [Coverage, Spec FR-005, US3/AC1]
- [x] CHK017 Is the golden update path restricted so that the registered test never writes goldens? [Coverage, Spec FR-005, US3/AC2, Plan]
- [x] CHK018 Is the case of a provider key present on the machine covered (fresh workspaces, no provider selected)? [Coverage, Spec Edge Cases]

## Non-Functional Requirements

- [x] CHK019 Is a time bound stated for the test and an expected unloaded duration given? [NFR, Spec SC-004, Plan Performance Goals]
- [x] CHK020 Are privacy rules for the transcript stated (no home paths outside the build folder, no credentials)? [NFR, Plan Constitution VII]
- [x] CHK021 Is the no-product-change scope (tests and docs only, Qt-free core untouched) stated? [Scope, Spec FR-008]

## Dependencies and Assumptions

- [x] CHK022 Are the predecessor features (MG-668, MG-669, MG-654, MG-651, MG-652) and the MG-648 export report named? [Dependency, Spec Ledger scope, Plan Primary Dependencies]
- [x] CHK023 Is the E15 egress test (MG-779) named as the owner of the machine-level socket canary? [Assumption, Spec Assumptions]

## Notes

- Reviewed 2026-12-06 against spec, plan, research, data model and contract; CHK010 was fixed by correcting SC-001 to the plan's step counts before ticking.
