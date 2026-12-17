# Run Control Requirements Quality Checklist (MG-3668)

**Purpose**: Unit tests for the requirements of concurrency, wall limits and refusal classes
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is implemented.

- [ ] CHK001 - Is the jobs range and default stated with the refusal for out-of-range values? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the relation between concurrency and the per-send reading rule stated without relaxing the guard? [Consistency, Spec §Clarifications, §FR-001]
- [ ] CHK003 - Is the wall limit's range, default and place in the label specified? [Clarity, Spec §FR-002]
- [ ] CHK004 - Is "ends the whole process tree" defined per platform? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is the state of a timed-out attempt (uncertain, never resent) specified? [Completeness, Spec §US2]
- [ ] CHK006 - Are all classes enumerated with their source, cell effect, run effect and next action? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK007 - Is "malformed" defined in observable terms? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is it stated that no class resends, switches or falls back offline? [Completeness, Spec §FR-004]
- [ ] CHK009 - Are guard pauses specified to let running calls finish and record? [Coverage, Spec §FR-001]
- [ ] CHK010 - Are the test doubles limited to the fake claude and a planted usage source? [Dependency, Spec §FR-006]
- [ ] CHK011 - Are the measurable outcomes countable (in flight, starts, processes left)? [Measurability, Spec §SC-001..005]
- [ ] CHK012 - Are items left to other ids (post-step worker limits) named? [Scope, Spec §Assumptions]
