# Anchor Notes Checklist: keeping, refusals, compatibility

**Purpose**: Review whether the requirements on kept anchors, refusals and compatibility are complete and clear
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It says nothing about the code.

## Keeping the anchors

- [ ] CHK001 Is "kept" defined by start, length and pitch, and is loudness explicitly outside it? [Clarity, Spec §FR-002]
- [ ] CHK002 Is it stated which bar an anchor's bar number counts from? [Clarity, Spec §FR-001]
- [ ] CHK003 Is every later statement that could move or drop an anchor (DENSITY, VARIATION, TENSION, CADENCE, closing hit) covered? [Coverage, Spec §Clarifications]
- [ ] CHK004 Is it defined what plays between the anchors, and what happens to the track's engine or theme? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK005 Is the leap limit given as a number, with its source? [Measurability, Spec §FR-003]
- [ ] CHK006 Is the relation to locked notes and to PATCH defined? [Edge Case, Spec §Edge Cases]

## Refusals

- [ ] CHK007 Is the track's range defined with and without REGISTER? [Clarity, Spec §FR-005]
- [ ] CHK008 Does every kind of bad anchor have a refusal with a code and a place? [Completeness, Contract]
- [ ] CHK009 Is it clear what a refusal names when the plan has no lines (JSON form)? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Is it stated that nothing is generated after a refusal? [Completeness, Spec §FR-006]
- [ ] CHK011 Is it said which refusals appear at validation and which only at compilation? [Clarity, Contract]

## Compatibility

- [ ] CHK012 Is "a song without anchors keeps its hash" measurable, with the set of songs named? [Measurability, Spec §SC-003]
- [ ] CHK013 Are the use of the new word as a name and the earlier revisions covered? [Coverage, Spec §FR-009]
- [ ] CHK014 Is the round trip between text and JSON form required? [Completeness, Spec §FR-008]
- [ ] CHK015 Are the failure cases that the test must detect listed, each to be shown? [Traceability, Spec §SC-004]
- [ ] CHK016 Are exclusions named (whole-track anchors, studio windows, AI texts)? [Scope, Spec §Assumptions]
