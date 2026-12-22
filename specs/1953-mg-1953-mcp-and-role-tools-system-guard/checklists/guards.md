# Guards Requirements Quality Checklist: MG-1953

**Purpose**: Unit tests for the requirements of the three guards (safety, defaults, planted testability)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the product default of calls per turn stated as a requirement, not only as context? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the allowed range of the calls-per-turn option and the handling of out-of-range values specified? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is it specified which refusal code a too-long turn gets and that no tool of that turn runs? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is it specified where the setting is recorded and when it is absent? [Completeness, Spec §FR-004]
- [ ] CHK005 - Is the plan check's validity rule defined by reference to an existing check? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK006 - Is the wording of each plan-check message fixed (line, rule, message, unknown line)? [Clarity, Spec §FR-007]
- [ ] CHK007 - Is "exits cleanly" quantified with an exit code and a time bound? [Clarity, Spec §FR-005]
- [ ] CHK008 - Is "ends as soon as" defined as "no further provider request after the valid turn"? [Clarity, Spec §FR-008]

## Requirement Consistency

- [ ] CHK009 - Are the default-unchanged statements consistent between FR-004 and SC-004? [Consistency]
- [ ] CHK010 - Is the "MCP catalogue unchanged" statement consistent with the plan check being a loop-local client tool? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 - Does every acceptance criterion name a test and, where a fault is planted, its planted variant? [Measurability, Spec §User Stories]
- [ ] CHK012 - Are the success criteria countable (requests sent, codes, seconds)? [Measurability, Spec §SC-001..004]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are the never-valid plan and the mixed valid-plus-other-call turn covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the broken-pipe signal case on POSIX covered? [Coverage, Spec §Edge Cases]

## Non-Functional (safety)

- [ ] CHK015 - Is it stated that no provider is called, nothing is spent and only scripted providers and local processes are used? [Security, Spec §FR-009]
- [ ] CHK016 - Is it stated that no shell, file, network or code tool is added and the plan check is read-only? [Security, Spec §FR-006, Plan §Constitution]

## Dependencies and Assumptions

- [ ] CHK017 - Is the Study-400 preregistration explicitly out of scope? [Assumption, Spec §Dependency]
