# Audit Requirements Quality Checklist: End-user bug and usability audit (RP-178)

**Purpose**: Unit tests for the audit requirements (finding completeness, verification, offline/no-key safety, scope)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (the research lead) judged the requirement-quality criterion met; it does not mean
the audit work is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 Are all eight audit areas named with their scope boundaries? [Completeness, Spec §FR-001]
- [x] CHK002 Are all fields a finding must carry listed? [Completeness, Spec §FR-003, contracts/finding-format.md]
- [x] CHK003 Are the dedup sources named concretely (Round 6 plan, Round 7 backlog, the four chores)? [Completeness, Spec §FR-005, research.md]
- [x] CHK004 Is the content of the summary specified (counts, coverage totals, leads, handoff record)? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 Is each severity level defined by observable user consequence? [Clarity, Spec §FR-003]
- [x] CHK006 Is the difference between a verified finding and a lead defined? [Clarity, Spec §FR-004]
- [x] CHK007 Is "fully tested" defined measurably (automated coverage of named flows)? [Clarity, Spec §Assumptions, §FR-007]
- [x] CHK008 Are output file names and the scratch location fixed? [Clarity, Spec §Clarifications, plan.md]

## Requirement Consistency

- [x] CHK009 Do the handoff placements agree between US3 and FR-009? [Consistency, Spec §US3, §FR-009]
- [x] CHK010 Are the write boundaries consistent between FR-010, FR-011, SC-006 and the plan structure? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 Can every success criterion be counted from the files (no judgement needed)? [Measurability, Spec §SC-001..SC-007]
- [x] CHK012 Must every acceptance test proposed in a finding state a pass/fail observable? [Measurability, Spec §FR-003]

## Scenario and Edge Case Coverage

- [x] CHK013 Are hangs and slow runs given a time limit and a severity rule? [Edge Case, Spec §Clarifications, §Edge Cases]
- [x] CHK014 Is a program that opens a window covered so that it never appears on the owner's desktop? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Are environment failures separated from product defects? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is the case of a finding already fixed on newer main covered? [Edge Case, Spec §Edge Cases]

## Non-Functional: Offline, Keys and Safety

- [x] CHK017 Are zero network, zero provider calls and zero spend stated as requirements and as measured outcomes? [Security, Spec §FR-010, §SC-006]
- [x] CHK018 Is use of the real key file forbidden and a fake-key rule given for flows needing a key? [Security, Spec §FR-010, §Edge Cases]
- [x] CHK019 Is protection of the owner's real profile and of the shared build output and gates required? [Safety, Spec §FR-010, §Edge Cases]

## Dependencies and Assumptions

- [x] CHK020 Is the program build the audit uses recorded and the re-check against current source required? [Assumption, Spec §Assumptions, §Clarifications]

## Notes

- Evaluation pass 1 (2026-12-04): CHK014 and CHK018 failed (rules only in plan.md); the spec Edge Cases were extended
  with the off-screen window rule and the fake-key rule; all 20 items now pass.
