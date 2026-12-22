# Refusals Requirements Checklist: chart-replace entry fields (MG-4142)

**Purpose**: Unit tests for the requirements of the entry refusals (field/lane distinction, order, line naming, exit
codes, unchanged refusals, byte rule, planted faults)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean anything is built.

## Requirement Completeness

- [x] CHK001 Are the allowed fields of both entry kinds listed, with which are required and which optional? [Completeness, Spec §FR-001] — met: FR-001 and data-model list required and optional fields of both kinds
- [x] CHK002 Is each of the five ledger mistakes given its own scenario with code, exit and what the message names? [Completeness, Spec §US1] — met: US1 scenarios 1-5, one per ledger mistake, each with exit 5 and what is named
- [x] CHK003 Is the refusal for a `lane` that is missing or not a string specified? [Completeness, Spec §Clarifications, Edge Cases] — met: Clarifications Q2 and Edge Cases (missing or non-string lane is a field mistake, exit 5)

## Requirement Clarity

- [x] CHK004 Is "the line" defined for a missing field, which has no line of its own? [Clarity, Spec §Clarifications] — met: Clarifications Q1 (the line where the entry starts; a stray field its own line)
- [x] CHK005 Is the order of checks fixed so one request gets exactly one refusal? [Clarity, Spec §FR-003, Edge Cases] — met: Edge Cases order plus FR-003; research R4 gives the same order
- [x] CHK006 Is the boundary between a field mistake (5) and an unknown lane (2) stated without overlap? [Clarity, Spec §FR-002, §FR-004] — met: FR-002 (shape mistakes, chart.replace.field, 5) vs FR-004 (a well-formed entry with an unknown string code, 2)

## Requirement Consistency

- [x] CHK007 Are the exit codes consistent with the ledger AC (5 for fields, 2 for NOPE) and with MG-3749's split? [Consistency, Spec §Assumptions] — met: Assumptions and research R2 (ledger AC-1 exit 5, AC-2 exit 2; MG-3749 split names 2, rules 5)
- [x] CHK008 Do US2 and FR-004 say the same about the unknown-lane message (unchanged)? [Consistency, Spec §US2, §FR-004] — met after fix (plan step): US2 and FR-004 both say the message is unchanged; the lane-code list claim was removed
- [x] CHK009 Does the plan's test registration match the spec's test claims without a contradictory sentence? [Consistency, Plan §Technical Context] — met after fix: plan Testing now names one script and row (cli.replace_errors) plus cli.cli_faults_bytes

## Scenario and Edge Case Coverage

- [x] CHK010 Are the existing refusals that must stay unchanged named one by one? [Coverage, Spec §FR-005, §US3] — met: FR-005 and US3 name note shape, note range, section range, section twice, lane twice, lane in both lists
- [x] CHK011 Is the case of several mistakes in one entry covered? [Edge Case, Spec §Edge Cases] — met: Edge Cases (first mistake in the fixed order is named)
- [x] CHK012 Is `generated` kept as an allowed optional field in both kinds? [Edge Case, Spec §Edge Cases] — met: Edge Cases and FR-001 (generated optional in both)
- [x] CHK013 Is "no --out on a refusal" stated for the new refusals? [Edge Case, Spec §Edge Cases] — met: Edge Cases (a refused request never writes --out); contract repeats it

## Acceptance Criteria Quality

- [x] CHK014 Is the planted fault (the old message) defined so each field case fails against it? [Measurability, Spec §US1 scenario 6, §SC-001] — met: US1 scenario 6 and SC-001 (each field case asserts the old 'Unknown lane' text is absent and the exit is not 2)
- [x] CHK015 Is the byte rule measurable (which written files are compared, against what)? [Measurability, Spec §SC-004, Plan §Byte rule] — met after fix: SC-004 and plan Byte rule name the corpus, the expected file and the base binary (batch-P gate build of fb5dd0b012, copied out)
- [x] CHK016 Does each ledger AC map to a story, an FR and an SC? [Traceability, Spec §Traceability] — met: Traceability maps AC-1..AC-3 and the byte rule to stories, FRs and SCs

## Dependencies and Scope

- [x] CHK017 Is it stated whether the MCP or the studio has the same request path? [Scope, Spec §Assumptions] — met: Assumptions (MCP has no chart-replace tool, cli_parity.cpp:25 cli-only; no studio path)
- [x] CHK018 Are files shared with the other ids of this branch, and files owned by other slots, named? [Dependency, Plan §Shared with] — met: plan Shared with names MG-4143's chart_writer.cpp lines and no slot-owned file

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
