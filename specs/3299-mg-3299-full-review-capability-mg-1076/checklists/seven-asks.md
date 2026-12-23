# Requirements Quality Checklist: MG-3299 seven asks near MG-1076

**Purpose**: Check that each of the seven asks has a clear, testable requirement, or is shown met elsewhere with evidence.
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement-quality item met. It says nothing about implementation. `/speckit-implement` reads these markers but never changes them.

## Refutation and Traceability

- [ ] CHK001 Does every AC have a row in the "What is there" table with a file and line and a status (met, partly met, open)? [Traceability, Spec §What is there]
- [ ] CHK002 Is AC-1's "met elsewhere" backed by named tests that a reader can open, with no product change asked for? [Completeness, Spec §FR-001]
- [ ] CHK003 Is it recorded that none of the seven source units is in the repository and that each reading is ours? [Assumption, Spec §Input]

## Requirement Clarity

- [ ] CHK004 Are the four AC-2 commands named with their step, their limits and their refusal messages? [Clarity, Spec §Clarifications AC-2]
- [ ] CHK005 Is the reason for no default key for AC-2 stated (the keys already in use)? [Clarity, Research R1]
- [ ] CHK006 Is AC-4's pattern rule stated so that its result for ids 0..47 in order can be checked against today's? [Measurability, Spec §FR-004]
- [ ] CHK007 Is "intended overlap" in AC-5 defined from the raw take only, with both directions (kept, not created)? [Clarity, Spec §Clarifications AC-5]
- [ ] CHK008 Are AC-5's grid and strength for ends stated? [Completeness, Spec §Clarifications]
- [ ] CHK009 Is the AC-7 JSON shape of a failed row and the exit rule (some failed, all failed, one seed) given? [Clarity, Spec §FR-007]
- [ ] CHK010 Is the header text for an audition in AC-6 given word for word? [Clarity, Spec §US5]

## Consistency

- [ ] CHK011 Does AC-7's "failed only when not zero" agree with the claim that the MG-667 goldens stay unchanged? [Consistency, Spec §Clarifications, Plan §AC-7]
- [ ] CHK012 Is the AC-4 change consistent with MG-532's cue tests and the 12-colour palette rule? [Consistency]

## Scenario and Edge Coverage

- [ ] CHK013 Does each open AC have a planted copy named with the scenario it must fail? [Coverage, Spec §SC-002]
- [ ] CHK014 Are the AC-2 edge cases (no focused panel, floating, at a limit, tabbed) covered? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Are AC-5's edge cases (one note, equal starts, a start moved past the next) covered? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Is the gap stated that AC-7's per-seed error row is proven at the core call only, not through the real command line? [Gap, Plan §AC-7]

## Constraints

- [ ] CHK017 Is AC-3 limited to synthetic keys in the isolated test ring, with nothing sent and no key text in any output? [Completeness, Spec §Assumptions]
- [ ] CHK018 Is it stated that a missing credential store fails the AC-3 test instead of passing it? [Coverage, Plan §AC-3]
- [ ] CHK019 Is the size over the 3-hour rule named, with a proposed split for the lead? [Completeness, Plan §Technical Context]
- [ ] CHK020 Is AC-7's change of a public contract (the seedVariance promise and the analyze/metrics JSON) named? [Completeness, Spec §Assumptions]

## Added by the checklist skill re-run

- [ ] CHK021 Does the AC-7 contract give the row shapes, the `failed` field rule and the exit rule in one place, and name the round-6 contract it changes? [Completeness, contracts/analyze-seeds-rows.md]
- [ ] CHK022 Is what the header shows when an audition stops (the head again) stated for AC-6, including a stop by the transport and by closing the candidate? [Coverage, Spec §US5]
- [ ] CHK023 Is the behaviour above 48 tracks for AC-4 stated, with which non-colour cue still tells tracks apart? [Edge Case, Spec §Edge Cases]

## Notes

- Items stay open for the reviewer.
