# Requirements Quality Checklist: factory parity proof (MG-3666)

**Purpose**: Requirement quality for the re-judge comparison, the fake 200-cell run, offline safety and privacy
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met (reviewed by the feature agent before implement).

## Requirement Completeness

- [x] CHK001 Are all outcome kinds of a compared row defined (agree, differ, override, import, missing)? [Completeness, Spec §FR-002]
- [x] CHK002 Are the status-table columns read named, with the refusal for a missing one? [Completeness, Clarifications]
- [x] CHK003 Is the source of overrides defined (MG-3659 record, else an operator overrides file)? [Completeness, Clarifications]
- [x] CHK004 Are the 200-cell run's planted event kinds listed (multi-turn, safeguard refusal, timeout, usage stop)? [Completeness, Spec §FR-006]
- [x] CHK005 Are the compared run counts listed? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 Is "same outcome" defined (delivered vs ready, held vs held, reasons by rule code)? [Clarity, Clarifications]
- [x] CHK007 Is a reason-only difference distinguished from a verdict difference? [Clarity, Clarifications]
- [x] CHK008 Is the expected record's origin stated (synthetic numbers, harness event kinds)? [Clarity, Clarifications]

## Consistency

- [x] CHK009 Does the report location rule agree with decision 208 (run folder, never the out repository)? [Consistency, Spec §FR-005]
- [x] CHK010 Is the rule set default (judge-400) the same in spec, contract and plan? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 Are SC-002 and SC-003 measurable on committed fixtures? [Measurability]
- [x] CHK012 Is the operator proof on the 400 separated from CTest, with its evidence named (report hash)? [Measurability, Assumptions]

## Coverage, Safety and Dependencies

- [x] CHK013 Are missing, ambiguous and imported songs covered? [Coverage, Edge Cases]
- [x] CHK014 Is the no-real-call guarantee testable (API-key refusal, fake backend recorded, real_calls 0)? [Safety, Spec §FR-008]
- [x] CHK015 Is it stated that no chart, prompt, reply or title text of the 400 is committed or copied into the report? [Privacy, Spec §FR-009, Clarifications]
- [x] CHK016 Are the predecessors (MG-3657 in P10, MG-3656 pending) and the implement wait stated? [Dependency, Assumptions]
- [x] CHK017 Is the real 4-cell pilot explicitly out of scope? [Scope, Assumptions]
