# Research-only Requirements Quality Checklist: Operator guide for research sessions

**Purpose**: Validate that the MG-693 requirements (guide plus docs check) are complete, clear, consistent and honest
about offline, privacy and evidence rules before tasks and implementation.
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all six required topics (offline providers, recording through the client, freeze before run, plan, replay, stop rule) each tied to a functional requirement? [Completeness, Spec §FR-003..FR-008]
- [x] CHK002 - Is the no-guard statement (owner decision 2026-12-03) required in the guide text and checked by the test? [Completeness, Spec §FR-009, §FR-012]
- [x] CHK003 - Is the citation condition (chain verifies, frozen entry, identical replay, equal pipeline result) stated as a requirement? [Completeness, Spec §FR-010]
- [x] CHK004 - Are the guide's location and the test's name both fixed in the requirements? [Completeness, Spec §FR-001, §FR-012]
- [x] CHK005 - Is the 23-field preregistration form identified by its source file? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is "short" for the guide bounded with a measurable size? [Clarity, Spec §FR-001]
- [x] CHK007 - Are the row statuses (`exists`, `planned: MG-NNN`) defined with exact accepted forms? [Clarity, Spec §FR-011, data-model.md]
- [x] CHK008 - Is "a command the guide names" defined precisely enough to detect mentions without a table row? [Clarity, Spec §US2 scenario 3, contracts/guide-command-table.md]
- [x] CHK009 - Is the source used to resolve each row kind named (op-cli.md, catalog page, `.claude/skills/`, repository tree)? [Clarity, Spec §Key Entities]

## Requirement Consistency

- [x] CHK010 - Do the self-test case count in FR-012, SC-003 and the contract agree? [Consistency, Spec §FR-012, §SC-003]
- [x] CHK011 - Do the required topic count in SC-001 and the required headings in data-model.md agree? [Consistency, Spec §SC-001]
- [x] CHK012 - Are the Clarifications answers reflected in the FRs without contradiction (commit rights, scratch project, mock/replay only)? [Consistency, Spec §Clarifications, §FR-003, §FR-004]
- [x] CHK013 - Is the divergence from the plan's `python -I` test stated in both spec Assumptions and plan divergence notes? [Consistency, Spec §Assumptions, Plan §D1]

## Acceptance Criteria Quality

- [x] CHK014 - Is every success criterion objectively measurable (counts, percentages, a named ctest command)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK015 - Does each user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §US1, §US2]
- [x] CHK016 - Is the evidence log for the feature named (the ctest output of `docs.r6_operator_guide_commands`)? [Traceability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK017 - Is the case "op-cli.md does not exist yet" specified? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is the stale planned marker (a planned command that now exists) specified as a failure? [Edge Case, Spec §US2 scenario 2]
- [x] CHK019 - Are failures for missing freeze-before-run and missing replay topics specified as detectable? [Coverage, Spec §US1 scenario 3]

## Offline, Privacy and Safety Rules

- [x] CHK020 - Is it stated that the feature and the test make zero outbound connections and spend 0 USD? [Non-Functional, Spec §Clarifications Q5, §FR-013]
- [x] CHK021 - Is it stated that no consent, budget or non-loopback verb is offered and that paid/live runs are an optional extension needing an owner cap? [Non-Functional, Spec §FR-003, §Clarifications Q4]
- [x] CHK022 - Is no-resend / no-silent-switch behaviour covered by the stop rule (never retry with changed arguments)? [Non-Functional, Spec §FR-008]
- [x] CHK023 - Is it stated that no `.claude/` settings, hook or install step is introduced? [Non-Functional, Spec §FR-002, §FR-009]

## Dependencies and Assumptions

- [x] CHK024 - Are the later features that deliver the planned commands named with their MG ids? [Dependency, Spec §Context]
- [x] CHK025 - Is the assumption that the committed catalog page stays fresh backed by a named governance test? [Assumption, Spec §Assumptions, Plan §D3]

## Notes

- Items are evaluated by the feature agent against spec, plan and contracts before `/speckit-analyze` (project rule).
