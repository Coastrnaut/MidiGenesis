# Critic Schema Requirements Quality Checklist: MG-1349

**Purpose**: Unit tests for the requirements of the critic schema list and provider-limit test (scope of the list, finding format, planted defects, step-skipped proof, no-send constraint)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all schemas in scope named (critic diff reply, each critique tool input, the validation-only report format)? [Completeness, Spec §FR-001, Plan §Summary] (reader ae11, 2026-12-23)
- [x] CHK002 Is the requirement that the list match the real send paths stated, with what happens for an unlisted schema? [Completeness, Spec §FR-004] (reader ae11, 2026-12-23)
- [x] CHK003 Are the planted defect classes listed (reply keyword, tool keyword, too many optional fields)? [Completeness, Spec §User Story 2] (reader ae11, 2026-12-23)

## Requirement Clarity

- [x] CHK004 Is the finding format defined exactly (schema name, path, reason)? [Clarity, Spec §FR-003] (reader ae11, 2026-12-23)
- [x] CHK005 Is "step skipped" defined in observable terms (what replaces the step, what result is required)? [Clarity, Spec §Clarifications, §FR-006] (reader ae11, 2026-12-23)
- [x] CHK006 Is "validation-only" defined so a reader knows why that schema is exempt? [Clarity, Spec §User Story 1 scenario 3, §Edge Cases] (reader ae11, 2026-12-23)

## Requirement Consistency

- [x] CHK007 Is the single-test decision consistent with the user stories that each describe a separate check? [Consistency, Spec §Clarifications] (reader ae11, 2026-12-23)
- [x] CHK008 Do the spec's statement that no send path changes and the plan's new list function agree (the list is read-only and uncalled by send paths)? [Consistency, Spec §FR-007, Plan §Structure Decision] (reader ae11, 2026-12-23)

## Acceptance Criteria Quality

- [x] CHK009 Can "inside the limits" be judged objectively (the existing documented subset and its two counts)? [Measurability, Spec §SC-001, §Assumptions] (reader ae11, 2026-12-23)
- [x] CHK010 Is the step-skipped outcome measurable (0 findings) and tied to the pass line? [Measurability, Spec §SC-003] (reader ae11, 2026-12-23)
- [x] CHK011 Are the regression tests that must stay unchanged named? [Measurability, Spec §SC-004, Plan §Technical Context] (reader ae11, 2026-12-23)

## Scenario Coverage

- [x] CHK012 Is the case of a future send path that starts sending the validation-only format covered? [Coverage, Spec §Edge Cases] (reader ae11, 2026-12-23)
- [x] CHK013 Is a schema built at run time from a song covered? [Coverage, Spec §Edge Cases] (reader ae11, 2026-12-23)

## Edge Case Coverage

- [x] CHK014 Are recursive and unresolvable references and too many union-typed fields addressed? [Edge Case, Spec §Edge Cases] (reader ae11, 2026-12-23)
- [x] CHK015 Is the effect on older persisted critique reports stated? [Edge Case, Spec §Edge Cases] (reader ae11, 2026-12-23)

## Non-Functional Requirements

- [x] CHK016 Is zero outbound connection, no model and no tool handler invocation stated? [Privacy, Spec §FR-008, Plan §Constraints] (reader ae11, 2026-12-23)
- [x] CHK017 Is it stated that the output carries schema names and paths only, no prompt or song content? [Privacy, Plan §Constitution Check] (reader ae11, 2026-12-23)

## Dependencies & Assumptions

- [x] CHK018 Is the dependency on the existing provider-limit check, unchanged, stated? [Assumption, Spec §Assumptions] (reader ae11, 2026-12-23)
- [x] CHK019 Is the exclusion of other role schemas (song plan, role results) stated with where they are covered? [Assumption, Spec §Assumptions, Research R1] (reader ae11, 2026-12-23)
- [x] CHK020 Is the use of the ledger's exact, truncated test name stated? [Traceability, Spec §Assumptions] (reader ae11, 2026-12-23)

## Notes

- Items are reviewed against spec.md, plan.md, research.md and contracts/critic-schemas.md before `/speckit-analyze`.
