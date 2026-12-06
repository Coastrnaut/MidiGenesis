# Build Checklist: Autonomous production loop controller

**Purpose**: Requirement-quality review (build domain set) before tasks, for the feature agent and the lead at merge
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Completeness

- [ ] CHK001 - Does every user story carry Given/When/Then acceptance scenarios, including the negative cases (refused session, plan refused, malformed plan, breaking repair, regressing repair, admission refused)? [Completeness, Spec §User Stories 1-5]
- [ ] CHK002 - Is every outcome value listed in FR-010 reached by at least one acceptance scenario or edge case? [Completeness, Spec §FR-010]
- [ ] CHK003 - Are the step kinds of the step record enumerated so that a "documented step sequence" can be written down for each script? [Completeness, Spec §FR-011, Plan §Design]
- [ ] CHK004 - Are lock and exclusion refusals specified with their recorded code and whether the iteration counts? [Completeness, Spec §Edge Cases, §FR-007]
- [ ] CHK005 - Is the behaviour when the first realisation is flagged by the recurrence guard specified? [Completeness, Spec §Edge Cases]

## Clarity

- [ ] CHK006 - Is "first failed check in lexicographic order" defined with the check-id scheme it orders? [Clarity, Spec §FR-004, Plan §Design]
- [ ] CHK007 - Is "greedy best" defined as a measurable comparison including the tie rule? [Clarity, Spec §FR-008]
- [ ] CHK008 - Is "repairable" versus "plan fault" defined per check family? [Clarity, Spec §FR-004]
- [ ] CHK009 - Is "byte-identical" defined on concrete artefacts (staged song revisions and the serialized step record) rather than workspace tokens that carry times? [Clarity, Spec §FR-011, Plan §Assumptions]
- [ ] CHK010 - Are the success criteria measurable counts or percentages (5/5 scripts, 100% main unchanged, at most 8 iterations)? [Measurability, Spec §SC-001..SC-005]

## Consistency

- [ ] CHK011 - Do the functional requirements agree with all five Clarifications answers (check source, repair source, draft-only staging, no provider, offline)? [Consistency, Spec §Clarifications]
- [ ] CHK012 - Do plan Assumptions (staging route, admission of mock requests, seeds) agree with the spec requirements and not contradict FR-002 and FR-009? [Consistency, Plan §Assumptions]
- [ ] CHK013 - Is the re-check requirement (FR-006) consistent with the full re-check of every previously satisfied hard check described in the plan? [Consistency, Spec §FR-006, Plan §Design 6]

## Error and exit-code semantics

- [ ] CHK014 - Are the typed precondition errors named and distinguished from run outcomes, with verdicts carried as a result outcome field and no new exit code? [Clarity, Spec §FR-001, §FR-010, Contract §Errors]
- [ ] CHK015 - Is it stated that a provider refusal on a repair is never resent automatically? [Coverage, Spec §Edge Cases]

## Traceability

- [ ] CHK016 - Does each acceptance item of the ledger scope map to a named test (`core.r6_auto_loop`, `core.r6_auto_loop_draft_only`, `core.r6_auto_loop_recheck`, `core.r6_auto_loop_mock_scripts`) and to an evidence file? [Traceability, Plan §Project Structure, Quickstart]
- [ ] CHK017 - Are the five authored mock scripts named with their expected outcomes so that the test's answer key is in the requirements? [Traceability, Spec §User Story 4, Contract §Mock script]

## Constraints

- [ ] CHK018 - Are Qt-free core, offline default (zero outbound connections, 0 USD), mock-only provider and the mock/offline labelling stated as requirements? [Constraints, Spec §FR-002, §FR-012]
- [ ] CHK019 - Is it required that records hold no credentials, raw transcripts or user paths? [Privacy, Spec §FR-012]
- [ ] CHK020 - Is the never-promote rule stated as a requirement with a detectable check (main head before and after, no promotion decision)? [Constraints, Spec §FR-009, §User Story 2]
