# Playing and Catalog Checklist: brass, guitar and winds have strategies of their own

**Purpose**: review the wording of the requirements for playing properties, catalog compatibility and refusals
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the requirement text is good enough, not that the code is done. Reviewed by the feature agent (autonomous run).

## Completeness

- [x] CHK001 Is it stated what existed before and what is new? [Completeness, Spec Background]
- [x] CHK002 Is it defined when a strategy counts as the family's own? [Completeness, Spec Clarifications, FR-002]
- [x] CHK003 Has each of the six strategies properties that can be read from its notes? [Measurability, Spec US2]
- [x] CHK004 Is the failing case (a profile of generic strategies) described with its expected finding? [Coverage, Spec US1.2]

## Clarity and consistency

- [x] CHK005 Are "short", "held", "breath" and "quick" given in beats? [Clarity, Spec US2, Contract]
- [x] CHK006 Do the spec, data model and contract name the same strategies in the same order? [Consistency, FR-001]
- [x] CHK007 Is it clear that genres keep their engines and how the family's playing is asked for? [Clarity, FR-005, Assumptions]

## Edge cases

- [x] CHK008 Are too small registers, short bars, chords without a shape and over-long parts covered? [Edge Case, Spec Edge Cases]
- [x] CHK009 Is the refusal of `own` for other roles defined with its text and exit code? [Exception Flow, FR-005, Contract]

## Compatibility and honesty

- [x] CHK010 Is it required that older strategies and songs keep their notes, with a number to check? [Compatibility, FR-004, SC-003]
- [x] CHK011 Are the known side effects on experiment options and role proposals named? [Gap, Spec Clarifications, Research]
- [x] CHK012 Is it stated that nothing is claimed about how good it sounds? [Assumption, Spec Assumptions]
