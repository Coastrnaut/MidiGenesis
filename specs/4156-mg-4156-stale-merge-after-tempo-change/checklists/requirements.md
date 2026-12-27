# Specification Quality Checklist: A proposal can still be merged after an earlier tempo change (MG-4156)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs)
- [x] Focused on user value and business needs
- [x] Written for non-technical stakeholders
- [x] All mandatory sections completed

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain
- [X] Requirements are testable and unambiguous (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: tick no longer right: the message shows up to 6 decimals, Q3, FR-003, research.md:35 say one decimal (for the builder of fix/mg-4190-4156-reader-ii)) -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-003 and US2/1 put "the merge window has no tempo choice" into what the message says, while the contract (stale-tempo.md:9-10) and stale_edit.cpp:305-308 do not say it; now a reason behind the bracket; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US2-1 (spec.md:60) and FR-003 (:138) give the message's two ways and put the merge window behind as a reason, as the contract (rule 2) and stale_edit.cpp do; "up to 6" decimals in :18 and :135. (gate 4c review 2026-12-25: ticked on the second-look reader's verdict 'right' (reader-second-look-verdicts.tsv); spec.md:60 and :138 agree with the contract)
- [x] Success criteria are measurable
- [x] Success criteria are technology-agnostic (no implementation details)
- [x] All acceptance scenarios are defined -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:37-41, 58-69, 83-87 and 103-106: each position, both clash outcomes, the way through to the end, metre, metre with tempo, skipped and not skipped.
- [x] Edge cases are identified -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:110-122, 8 cases, among them a declared tempo only, the same value, the dry run.
- [x] Scope is clearly bounded
- [x] Dependencies and assumptions identified -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:171-179 (MG-3563, MG-2169, MG-4159, no MGL change) and the predecessor at 10.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-001 US1, FR-002 US1/1 and US2/3, FR-003 US2/1, 4 and 5 with SC-002, FR-004 US3, FR-005 US1/2 with SC-004, FR-006 US4.
- [x] User scenarios cover primary flows
- [X] Feature meets measurable outcomes defined in Success Criteria (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: reopened: ticked too early, the build-and-run task is open and no run of its tests is named) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Gate 1's log has all three tests of quickstart.md:6-13 passed: ws.mg4156_stale_tempo (its planted fault is inside it), backlog.cap_0534.ac02_stale_candidate_check and ac02_stale_proposal_merged_when_asked. (gate 4c review 2026-12-25: ticked on reader SS's verdict 'right'; ws.mg4156_stale_tempo, backlog.cap_0534.ac02_stale_candidate_check and backlog.cap_0534.ac02_stale_proposal_merged_when_asked passed again in gate 4c test-product.log)
- [x] No implementation details leak into specification

## Notes

- Product-facing names (`studio proposals accept`, `--merge-stale`, `studio proposals check`, `stale_check`, the codes
  `ws.merge.conflicts` and `ws.proposal.context_stale`) are the command's contract, not implementation details.
- Each FR has a story scenario: FR-001/002 Story 1, FR-003 Story 2, FR-004 Story 3, FR-005 Story 1 scenario 2, FR-006
  Story 4. The four ACs map to Stories 1-4 in order.
- Scope: whole-song proposals accepted from the command line; the scoped-proposal rule (MG-1238) and the merge action
  are left as they are (Assumptions).
