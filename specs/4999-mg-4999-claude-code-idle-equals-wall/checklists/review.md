# Review Checklist: MG-4999 a silent Claude Code call is not stopped before its wall limit

**Purpose**: Requirements-quality review for the outside judge (limits, notice wording and timing, no second start, other routes)
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement written well. `/speckit-implement`
never changes these markers.

## Requirement Completeness

- [ ] CHK001 - Are both shipped limits (idle and wall) stated with numbers, and is their equality stated as the rule, not as two coincident values? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the record of a call stopped at the wall limit specified (code, raw output kept, counted once)? [Completeness, Spec §FR-004]
- [ ] CHK003 - Is the system prompt's treatment in the recorded command line stated (hash only)? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 - Is "300 s with no output" measured from the start of the call, and is "once" defined per send? [Clarity, Spec §FR-003, US2]
- [ ] CHK005 - Is the waiting sentence quoted exactly, including the added "It goes on; press Stop to stop it"? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is the unit of "N min" defined for short silences (under a minute) in scaled tests? [Ambiguity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK007 - Do US1 AS3, FR-004 and the edge cases agree on how the wall-limit stop is recorded? [Consistency]
- [ ] CHK008 - Does "the notice is window-only" (Clarifications) agree with "calls.jsonl unchanged" in the plan? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 - Can "one start" be measured objectively in every scenario that sends? [Measurability, Spec §SC-003]
- [ ] CHK010 - Does each acceptance scenario have a named test and a plant (US1: idle below wall)? [Traceability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Is the case "the notice and the end arrive together" specified so the end's sentence wins? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is a call that writes a little and then stays silent addressed? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK013 - Are the other routes named with their own limits (factory unchanged; experiment cell provider out of scope) and is it stated who decides on the latter? [Assumption, Spec §Assumptions]
- [ ] CHK014 - Is the shared code with MG-4848 named, with which lines this feature stays off? [Dependency, plan §Technical Context]
