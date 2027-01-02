# Review Checklist: A second unblinding never replaces a listening result (MG-5012)

**Purpose**: Requirements-quality review for the outside judge
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement written well; it says nothing about the code. Left unticked.

## Requirement Completeness

- [ ] CHK001 - Is the refusal rule stated for each state of the two files (absent, equal, different) and every mix of them? [Completeness, Spec §FR-001..003, contracts]
- [ ] CHK002 - Is it specified which file is named when both differ? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are the refusal code, its exit status and the exact sentence specified? [Completeness, Spec §FR-001, Assumptions, contracts]
- [ ] CHK004 - Is the output of a repeated identical run specified (success, the two hashes, `written: false`, no rewrite)? [Completeness, Spec §US2, FR-002]

## Requirement Clarity

- [ ] CHK005 - Is "differs" defined unambiguously (exact bytes, line endings included)? [Clarity, Spec §Edge Cases]
- [ ] CHK006 - Are the allowed NAME characters, length and forbidden names stated precisely, and the file names they give? [Clarity, Spec §FR-004]
- [ ] CHK007 - Is "both or neither" defined for a failed second write, including a failed removal? [Clarity, Spec §FR-003, Clarifications]

## Requirement Consistency

- [ ] CHK008 - Do the acceptance scenarios agree with FR-001..004 and the contract table (for example the half-pair cases)? [Consistency]
- [ ] CHK009 - Is `save_as` in the parameter schema consistent with `--save-as` (same rule, code and sentence)? [Consistency, Spec §FR-004a]

## Scenario and Edge Coverage

- [ ] CHK010 - Is it stated that every existing refusal keeps its code, exit and order and comes before the new check? [Coverage, Spec §FR-006]
- [ ] CHK011 - Is it stated that a first run into an empty key folder writes the same bytes as before (no golden or frozen hash change)? [Coverage, Spec §FR-006, Assumptions]
- [ ] CHK012 - Is it stated that a run with `--save-as` never touches the plain files? [Coverage, Spec §US3, FR-004]

## Non-Functional, Data and Dependencies

- [ ] CHK013 - Is it required that tests use made-up packets and sheets in a temporary folder only, with no real listening folder opened? [Spec §FR-007]
- [ ] CHK014 - Is the untested failure path (second write fails) named as a limitation rather than claimed as tested? [Gap, research R3]
- [ ] CHK015 - Are the order relative to MG-3980 and the new visible wording (listed for the owner) recorded? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers and does not change them.
