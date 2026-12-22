# Preview and Repair Checklist: MG-2708

**Purpose**: Requirements quality of the fix preview, the counterexamples and the unchanged output
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all parts of the preview (lines, problems, metre, locks, notes) listed? [Completeness, Spec §FR-001]
- [x] CHK002 Is every field of a counterexample defined, including what "required" says when there is no hint? [Completeness, Spec §FR-008, Data model]
- [x] CHK003 Are all four review points of AC-2 covered by a requirement of their own? [Completeness, Spec §FR-013]

## Requirement Clarity

- [x] CHK004 Is "safe" defined by a closed list of reasons with codes? [Clarity, Spec §FR-004]
- [x] CHK005 Is the source of the notes "before" unambiguous in every case? [Clarity, Spec §FR-003]
- [x] CHK006 Is "hard" and "soft" defined for errors, warnings, lint findings, advisories and notes? [Clarity, Spec §FR-009]
- [x] CHK007 Is "changed" defined for a kept statement? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 Do FR-004 and the clarification about a metre that is not known agree? [Consistency, Spec §FR-004]
- [x] CHK009 Do the exit codes in the spec and in the contract agree? [Consistency, Spec §FR-006, Contract]
- [x] CHK010 Are the preview's lock rule and the rule for saving the same? [Consistency, Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK011 Are requirements defined for no fix, a wrong problem number and a passage outside the song? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the case of a corrected plan with other errors defined? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Are the limits of the lists given as numbers, with the count left out? [Coverage, Spec §Edge Cases]
- [x] CHK014 Is a plan that does not parse covered for the keep list? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 Is unchanged output without the options required byte for byte, for command and planner? [Measurability, Spec §FR-011, §FR-012]
- [x] CHK016 Are keyboard use and a spoken name required for the button? [Accessibility, Spec §FR-007]
- [x] CHK017 Are network use, resending and silent switching excluded? [Privacy, Spec §FR-014]

## Dependencies & Assumptions

- [x] CHK018 Is it stated that sound is not rendered and that no benefit for a real model is claimed? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the marks and does not change them.
- Reviewed 2026-12-21: 18 of 18 met. CHK008 was not met at first; FR-004 now names the metre that is not known.
