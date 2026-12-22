# Guards Requirements Quality Checklist: MG-1953

**Purpose**: Unit tests for the requirements of the three guards (safety, defaults, planted testability)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the product default of calls per turn stated as a requirement, not only as context? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the allowed range of the calls-per-turn option and the handling of out-of-range values specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Is it specified which refusal code a too-long turn gets and that no tool of that turn runs? [Completeness, Spec §FR-003]
- [x] CHK004 - Is it specified where the setting is recorded and when it is absent? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the plan check's validity rule defined by reference to an existing check? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is the wording of each plan-check message fixed (line, rule, message, unknown line)? [Clarity, Spec §FR-007]
- [x] CHK007 - Is "exits cleanly" quantified with an exit code and a time bound? [Clarity, Spec §FR-005]
- [x] CHK008 - Is "ends as soon as" defined as "no further provider request after the valid turn"? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK009 - Are the default-unchanged statements consistent between FR-004 and SC-004? [Consistency]
- [x] CHK010 - Is the "MCP catalogue unchanged" statement consistent with the plan check being a loop-local client tool? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 - Does every acceptance criterion name a test and, where a fault is planted, its planted variant? [Measurability, Spec §User Stories]
- [x] CHK012 - Are the success criteria countable (requests sent, codes, seconds)? [Measurability, Spec §SC-001..004]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are the never-valid plan and the mixed valid-plus-other-call turn covered? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is the broken-pipe signal case on POSIX covered? [Coverage, Spec §Edge Cases]

## Non-Functional (safety)

- [x] CHK015 - Is it stated that no provider is called, nothing is spent and only scripted providers and local processes are used? [Security, Spec §FR-009]
- [x] CHK016 - Is it stated that no shell, file, network or code tool is added and the plan check is read-only? [Security, Spec §FR-006, Plan §Constitution]

## Dependencies and Assumptions

- [x] CHK017 - Is the Study-400 preregistration explicitly out of scope? [Assumption, Spec §Dependency]
