# Review Checklist: Research scripts keep every song as MIDI (RP-185)

**Purpose**: Unit tests for the requirements of RP-185 (no-overwrite/no-delete rules, layout parity with engineering,
unchanged outputs, offline verification, scope)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is every script found to lose MIDI listed with its problem, including survey findings beyond the engineering list? [Completeness, Spec §Context]
- [x] CHK002 - Are the surveyed-but-excluded scripts named with a reason for exclusion? [Completeness, Spec §Context]
- [x] CHK003 - Is the destination layout specified down to file name, extension and run-folder stamp format? [Completeness, Spec §FR-001]
- [x] CHK004 - Are the index columns, their order and the meaning of each column specified? [Completeness, Spec §FR-003]
- [x] CHK005 - Are requirements defined for the destructive steps besides song files (x8 logs, rp169 work folder, ep-pilot committed folder)? [Completeness, Spec §FR-005, §FR-006]
- [x] CHK006 - Is the per-script experiment id, arm, unit and seed mapping documented somewhere a reader can find? [Completeness, Spec §FR-008, Contract]

## Requirement Clarity

- [x] CHK007 - Is "song" defined, including songs that exist only as a project file? [Clarity, Spec §FR-001, §Edge Cases]
- [x] CHK008 - Is it unambiguous which removals stay allowed (same-run temporary copies after keeping) and which are forbidden? [Clarity, Spec §Clarifications, §FR-004]
- [x] CHK009 - Is the collision rule for run folders and file names stated precisely (suffix forms)? [Clarity, Spec §FR-004]
- [x] CHK010 - Is "working outputs unchanged" defined by path and content rather than left vague? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK011 - Do FR-004 (never delete) and the clarification allowing temporary-copy removal agree without contradiction? [Consistency, Spec §FR-004, §Clarifications]
- [x] CHK012 - Is the layout in the spec the same as engineering's runner layout and index header? [Consistency, Spec §Context, §FR-003]
- [x] CHK013 - Does the in-scope count in the success criteria match the scope table? [Consistency, Spec §SC-001, §Context]

## Acceptance Criteria Quality

- [x] CHK014 - Are success criteria countable (rows, hashes, files touched) rather than qualitative? [Measurability, Spec §SC-001..SC-004]
- [x] CHK015 - Does each user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec §User Stories]
- [x] CHK016 - Are the evidence locations for verification named (throwaway test folder, quickstart steps)? [Traceability, Spec §FR-012, Quickstart]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are failed generations (no output) addressed? [Coverage, Spec §US1 scenario 3]
- [x] CHK018 - Is concurrent keeping from thread pools addressed? [Edge Case, Spec §FR-010]
- [x] CHK019 - Is a user-chosen output folder addressed (where kept songs go regardless)? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Are determinism duplicates and audio renders addressed (kept or not)? [Coverage, Spec §Clarifications]

## Non-Functional, Privacy and Dependencies

- [x] CHK021 - Is the offline/no-paid-run constraint stated as a requirement, not only an assumption? [Non-Functional, Spec §FR-012]
- [x] CHK022 - Is the rule that no MIDI bytes or kept indexes are committed stated? [Privacy/Provenance, Spec §FR-011, §Clarifications]
- [x] CHK023 - Is the blind-listening answer key rule considered for the listening-pair script's index? [Coverage, Research R6]
- [x] CHK024 - Are the committed script hashes in the paper manifest addressed (left as historical records)? [Assumption, Spec §Assumptions]
- [x] CHK025 - Is the dependence on engineering's `--experiment` option resolved (needed or not)? [Dependency, Spec §Context, Research R5]
- [x] CHK026 - Are the edit boundaries (docs/lab only, not docs/lab/engineering, no ledger) stated? [Scope, Spec §Context, §FR-011]

## Notes

- Evaluated by the feature agent before analyze: 26/26 met after two spec fixes (FR-004 reworded from "Nothing MUST"
  to "No script may" for CHK011; blind-listening key edge case added to the spec for CHK023).
