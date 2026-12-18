# Equivalence and Contract Checklist: MG-3698

**Purpose**: Check that the requirements for moving morph_stdio's schemas and checks are complete, clear and
verifiable.
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/review-stdio.md](../contracts/review-stdio.md)

Ticking an item (`[x]`) means the reviewer judged the requirement-quality criterion met. It does not mean the
implementation is done. In this autonomous run the agent reviewed each item against spec, plan and contract (CLAUDE.md
rule: tick before analyze).

## Requirement Completeness

- [x] CHK001 Is every tool whose schema or checks move named, with its full rule list? [Completeness, Spec §FR-003,
      Contract "Moved rules"]
- [x] CHK002 Is every check that stays in Python listed, with a reason? [Completeness, Spec §FR-005, Plan "Kept in
      Python"]
- [x] CHK003 Are the exit codes and stdout/stderr content defined for both actions, the fault case included? [Completeness,
      Spec §FR-001/FR-002, Contract]
- [x] CHK004 Is the adapter's handling of a failed check command defined (no silent pass)? [Completeness, Spec
      Clarifications Q5, §FR-002]
- [x] CHK005 Is the handoff-dependent part of the listing and of the checks specified? [Completeness, Spec US1 AS2,
      Contract chart.deliver and chart.experiment]

## Requirement Clarity

- [x] CHK006 Is "byte-identical" tied to a concrete comparison (reply lines of the old and new adapter on the same
      binaries)? [Clarity, Spec §FR-008, SC-001]
- [x] CHK007 Are the refusal texts given verbatim, the Python UnicodeEncodeError form included? [Clarity, Contract,
      Research R2]
- [x] CHK008 Is the order of rules and of fields (first invalid field in client order) stated? [Clarity, Contract
      chart.suggest step 2, Spec US2 AS3]
- [x] CHK009 Is the wire form that keeps int, float and bool, NaN and lone surrogates defined? [Clarity, Spec §FR-004,
      Research R1]

## Requirement Consistency

- [x] CHK010 Do the spec's FR-002 input shape, the clarification and the contract all name the same `alnum` list?
      [Consistency, Spec §FR-002, Clarifications Q2, Contract]
- [x] CHK011 Is the morph plan-key ordering note consistent between the clarification, research R4 and the plan?
      [Consistency]
- [x] CHK012 Do the plan's kept-in-Python table and the spec's FR-005 list agree? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 Are the success criteria countable (2 listings, at least 40 refusal cases, 0 differing lines, line count
      below 426)? [Measurability, Spec SC-001..SC-003]
- [x] CHK014 Are the unchanged tests named one by one, the hand-run scripts included? [Measurability, Spec SC-002]

## Scenario and Edge Case Coverage

- [x] CHK015 Are the non-object arguments, NaN and Infinity, big integers, booleans, astral characters and lone
      surrogates covered? [Coverage, Spec Edge Cases]
- [x] CHK016 Is the missing-native-tool case covered for the listing? [Edge Case, Spec US1 AS3]
- [x] CHK017 Is the non-string run_id case covered, kept in Python with a reason? [Edge Case, Plan table]

## Non-Functional, Dependencies and Assumptions

- [x] CHK018 Is the Qt-free, offline and no-subprocess property of the new code required? [Non-Functional, Spec §FR-007]
- [x] CHK019 Is the extra process per call accepted with a stated bound? [Non-Functional, Plan "Performance Goals"]
- [x] CHK020 Is the unrecorded predecessor MG-3696 noted, with the disjoint-files reason? [Dependency, Spec
      Assumptions]
- [x] CHK021 Is the parity map rule (tool names quoted in morph_stdio.py, no "chart" in the new command name) stated?
      [Dependency, Spec §FR-006]

## Notes

- Reviewed on 2026-12-18. CHK010 first failed: FR-002 said "facts F for every string argument". FR-002 was fixed to
  the `alnum` list before ticking.
