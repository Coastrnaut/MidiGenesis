# Paid tokens and tool rounds checklist (MG-4554)

**Purpose**: unit tests for the requirements of when a role may offer tools under its output budget
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Are all three budget states (nothing left, less than a turn, enough) given their behaviour? [Completeness, Spec §US1, contracts] (reader a718, 2026-12-24: right)
- [x] CHK002 - Is the tool-round minimum defined with its source value? [Completeness, Spec §FR-007, Clarifications] (reader a718, 2026-12-24: right)
- [x] CHK003 - Is the unreported-usage case stated? [Completeness, Spec §US1-3] (reader a718, 2026-12-24: right)
- [x] CHK004 - Is the record note for withheld tools defined as a field? [Completeness, Spec §FR-004, data-model] (reader a718, 2026-12-24: right)

## Requirement Clarity

- [x] CHK005 - Is "budget left" defined from reported output tokens and the loop budget's source (session remaining or turns x allowance)? [Clarity, Spec §Words] (reader a718, 2026-12-24: right)
- [x] CHK006 - Is "cut off" tied to a measurable signal (stop reason max tokens, truncated count)? [Clarity, Spec §SC-001] (reader a718, 2026-12-24: right)

## Requirement Consistency

- [x] CHK007 - Do FR-003 and the clarification on `budget.tokens` agree with the existing test row? [Consistency, Spec §Tests and planted faults] (reader a718, 2026-12-24: right)
- [x] CHK008 - Is FR-005 (byte-identical when ample) consistent with setting the options on every role loop? [Consistency, Spec §FR-001, FR-005] (reader a718, 2026-12-24: right)

## Scenario and Edge Case Coverage

- [x] CHK009 - Are the durable loop's resume, providers without tool use and the final turn covered? [Coverage, Spec §Edge Cases] (reader a718, 2026-12-24: right)
- [x] CHK010 - Is the scope boundary to study arms and tool-safety probes stated? [Scope, Spec §Edge Cases] (reader a718, 2026-12-24: right)

## Non-functional

- [x] CHK011 - Is it stated that no resend, provider switch or cap change follows? [Money, Spec §FR-006] (reader a718, 2026-12-24: right)
- [x] CHK012 - Is it stated that no paid route starts using these options? [Money, Spec §Clarifications] (reader a718, 2026-12-24: right)

## User paths (B13.6)

- [x] CHK013 - Does the user path name a binary and a window path with a NOT control? [Traceability, Spec §User paths] (reader a718, 2026-12-24: right)
- [x] CHK014 - Is the KILL step's absence for the in-memory call justified and covered by the window path? [Coverage, Spec §User paths] (reader a718, 2026-12-24: right)
- [x] CHK015 - Does each FR and SC name its test and planted fault? [Traceability, Spec §Tests and planted faults] (reader a718, 2026-12-24: right)

## Dependencies and promise texts

- [x] CHK016 - Are the promise texts for converge listed, or their absence stated? [Traceability, Spec §Assumptions] (reader a718, 2026-12-24: right)
- [x] CHK017 - Which public page names this behaviour, and does it change with this feature? [Gap] (reader a718, 2026-12-24: right)

## Notes

- `/speckit-implement` reads these markers and does not change them.
