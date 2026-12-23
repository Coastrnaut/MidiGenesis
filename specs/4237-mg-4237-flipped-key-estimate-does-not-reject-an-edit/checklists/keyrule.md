# Key Rule Requirements Checklist: An edit isn't rejected only because the key estimate flipped

**Purpose**: Unit tests for the requirements of the brief re-check's key rule (MG-4237), for a reader who did not write them
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reader judged the requirement text to meet the item; it does not mean the code is done. Every box is left
open by the author.

## Requirement Completeness

- [ ] CHK001 - Are both rule versions named, with one written name for records and one for the command line, and is the product default stated? [Completeness, Spec §FR-001, data-model.md]
- [ ] CHK002 - Are all conditions under which a flipped estimate does not break the key field listed, joined by "all of these hold"? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is every value the key detail must hold listed, including what is written when the estimate gives no margin or the share is not measurable? [Completeness, Spec §FR-005, data-model.md KeyCheck]
- [ ] CHK004 - Is the place where the person reads the warning named for both the critique iteration and the loop? [Completeness, Spec §FR-006, §FR-008, Clarifications]
- [ ] CHK005 - Is the refusal of a bad `--key-recheck` value specified with its exit code, its code name and "nothing written"? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 - Is "the estimate flipped" defined in observable terms (met before, not met after) rather than left to the reader? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "share of note time inside the asked scale" defined with what counts as note time, which tracks are left out and how the bass is weighted? [Clarity, Spec §Key Entities, research.md R2]
- [ ] CHK008 - Is "not lower" defined with its rounding, so that two readers compare the same numbers? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK009 - Is "changes the declared key without being asked" defined, including the case where the edit declares exactly the asked key? [Clarity, Spec §Assumptions, Edge Cases]
- [ ] CHK010 - Is the warning text fixed enough to be asserted (its parts and its ending "the edit is kept")? [Clarity, Spec §FR-003, contracts/key-recheck.md]

## Requirement Consistency

- [ ] CHK011 - Do the status table in data-model.md and FR-002/FR-004/FR-011 give the same outcome for every combination of conditions? [Consistency]
- [ ] CHK012 - Is the byte-identity promise (FR-009) consistent with the optional record keys of data-model.md (written only on a flip under the new rule)? [Consistency, Spec §FR-009, research.md R5]
- [ ] CHK013 - Is the statement that the new rule never adds a rejection consistent with AC-2's "still rejected" wording? [Consistency, Spec §Assumptions, User Story 2]

## Acceptance Criteria Quality

- [ ] CHK014 - Does each success criterion name a count and a pass condition that can be checked without reading the code? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK015 - Is the planted fault (today's rule) tied to an acceptance it must fail? [Measurability, Spec §SC-001, User Story 1 scenario 2]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are a tied or ambiguous estimate after the edit, an estimate that cannot be computed, an unknown asked mode and a song without pitched notes each given an outcome? [Coverage, Spec §Edge Cases]
- [ ] CHK017 - Is the case of a song without a declared key (before or after) given an outcome, and does it match AC-4? [Coverage, Spec §FR-011, User Story 4]
- [ ] CHK018 - Is the case "estimate did not name the asked key before the edit" stated to stay as today? [Coverage, Spec §Edge Cases]

## Frozen Items and Research Paths

- [ ] CHK019 - Are the estimate, the instrument's values, the loop's own check values and recorded results named as unchanged? [Completeness, Spec §FR-010]
- [ ] CHK020 - Is every research path that reaches the re-check listed, with how each keeps or can name the old rule? [Coverage, Spec §Assumptions, research.md R4]
- [ ] CHK021 - Is it stated that a kept edit can still lose the loop's selection, and is that reported as an open point rather than silently left? [Assumption, Spec §Assumptions]
- [ ] CHK022 - Are all paths that use the re-check named with the rule each one gets (run, album, revise, the studio window, the critique loop without a brief)? [Scope, Spec §Assumptions, Clarifications]

## Notes

- `/speckit-implement` reads this file; it does not change the markers.
