# Guard Checklist: MG-3810

**Purpose**: requirements quality of the two refusals (completeness, false refusals, fail closed, no holdout access)
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement well written; it says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Is every way a prereg can name a sealed entry listed? [Completeness, Spec §Clarifications]
- [x] CHK002 Are the files that are read for a pointer listed? [Completeness, Spec §FR-004]
- [x] CHK003 Is it stated which ids count as sealed, also for a later list? [Completeness, Spec §Clarifications]
- [x] CHK004 Are the exit code, the diagnostic code and the content of the message specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 Is "names as its entry" defined so that a mention in prose is clearly outside it? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "points to its analysis script" defined with path forms and letter case? [Clarity, Spec §Clarifications]
- [x] CHK007 Is it defined when an extra runner argument names a sealed entry? [Clarity, Spec §FR-002]
- [x] CHK008 Is the position of the guard among the older refusals defined for both commands? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 Do the scope (sealed only) and the reused guard agree about paid entries? [Consistency, Spec §FR-008]
- [x] CHK010 Do contract, data model and spec give the same rules? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK011 Are controls required that still run, for each of the three refusals? [Coverage, Spec §FR-006]
- [x] CHK012 Are near misses of the id (more digits, a prefix) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is the behaviour for a missing or damaged sealed list specified? [Exception Flow, Spec §FR-007]

## Non-Functional Requirements

- [x] CHK014 Is it excluded that an option weakens the guard? [Security, Spec §FR-007]
- [x] CHK015 Is it stated that no holdout path is opened or printed and that no test runs the real entries? [Security, Spec §FR-005, §Assumptions]

## Dependencies and Assumptions

- [x] CHK016 Is the limit of reading names as written stated as a limit? [Assumption, Spec §Assumptions]
- [x] CHK017 Is it stated that the predecessor's folder and its other known limits stay as they are? [Dependency, Spec §Assumptions]

## Review

Reviewed 2026-12-21 against spec, plan, data model and contract. CHK007 failed at first (the rule stood only in the
contract); the clarification on runner arguments was added. CHK015 failed at first for "opened"; FR-005 now says it. All
others were met as written.
