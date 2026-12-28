# Write order Checklist: Commands write the project and its MIDI together, the project first

**Purpose**: Requirements-quality review: order per command, checks before writes and requests, states after a stop, AC-3, plants, coordination
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/write-order.md)

**Ownership**: reviewer-owned. `[x]` means an outside reader judged the item met; the author ticks none (lead's instruction).

## Requirement Completeness

- [ ] CHK001 - Are all six commands listed with today's order, their place in the code, and the new order? [Completeness, Spec Background, §FR-002]
- [ ] CHK002 - Is the backup rule stated for each file of each command, including the plan's new backup? [Completeness, Spec §FR-002, data-model]
- [ ] CHK003 - Are the checks of FR-003 listed in full (folder, writable, not the input, not existing without --overwrite, inside the project, the backup name)? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Is the state after a stop at each rename stated per command, so a reader knows which file is new? [Clarity, US1, data-model]
- [ ] CHK005 - Is "makes the pair whole" stated as what the next run of the same command does, for each command? [Clarity, US1 AS2-AS3]
- [ ] CHK006 - Is it stated that no text promises a change in one step, and that existing messages are kept? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK007 - Do the ledger's AC-1 ("both old or both new") and the research order rule that replaces it agree, with the replacement named? [Consistency, Spec Input, Clarifications]
- [ ] CHK008 - Is the change to tests/cli/mgl_pair_together.cmake:118 (MG-4759) stated with its reason? [Consistency, Clarifications, Plan Design §4]
- [ ] CHK009 - Do the order in song create (.mgl plan first) and MG-4302 and MG-4327's later fields agree? [Consistency, Spec Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Is "no request before the check" in song create measurable without a paid call? [Measurability, US2 AS2, Plan Testing]
- [ ] CHK011 - Is AC-3's "printed lines as before" tied to a recorded run of the base? [Measurability, US3, Plan Testing]
- [ ] CHK012 - Does each of the six plants name the case it turns red? [Measurability, Spec §FR-008, Plan Testing]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are a full disk while preparing, an unwritable second path and an existing second file all covered? [Edge Case, US2]
- [ ] CHK014 - Is song create --resume after a stopped run covered? [Edge Case, Clarifications]
- [ ] CHK015 - Is the same path for two outputs covered by MG-4870's rule? [Edge Case, Spec Edge Cases]

## Dependencies and Assumptions

- [ ] CHK016 - Is the dependency on MG-4870's shared function and its join order stated? [Dependency, Spec Assumptions]
- [ ] CHK017 - Are the points agreed with the MG-4818 agent (the cmdCompile note before the first write; whoever joins second resolves) and with MG-4792's later change recorded? [Dependency, Plan Design §5, Spec Edge Cases]
- [ ] CHK018 - Is the test-only stop setting stated as doing nothing when unset, and recorded as a reversible decision? [Assumption, Clarifications, Spec §FR-007]

## Notes

- `/speckit-implement` reads this file's state; it does not change the markers.
