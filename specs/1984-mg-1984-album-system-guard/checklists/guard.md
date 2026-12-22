# Bible Guard Requirements Checklist: MG-1984

**Purpose**: Requirements quality of the album bible guard (reviewer-owned)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement written well; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is each of the four checks (keys, motifs, registers, names) defined with what it compares? [Completeness, Spec §FR-001..FR-004]
- [x] CHK002 Are the finding fields and their order defined? [Completeness, Spec §FR-005]
- [x] CHK003 Are all three outcomes and the reported repair-turn count defined? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 Is "one repair turn" unambiguous (one call, a recheck, no second call)? [Clarity, Spec §FR-006]
- [x] CHK005 Is key equality defined, including major/ionian and minor/aeolian? [Clarity, Spec §FR-001]
- [x] CHK006 Is "pitched part" defined for the register check? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 Do the read-only command's requirements agree with the guard's (same checks, no repair, turns 0)? [Consistency, Spec §FR-008]
- [x] CHK008 Are the no-provider and no-spend statements consistent between FR-007 and the Assumptions? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Are both named fail conditions (unlimited turns; no names check) covered by measurable criteria? [Measurability, Spec §SC-001..SC-003]
- [x] CHK010 Is the read-only command's no-change criterion measurable? [Measurability, Spec §SC-004]

## Edge Case Coverage

- [x] CHK011 Are tracks without songs, an empty palette, unknown ranges, drum parts and a repair step that returns nothing covered? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [x] CHK012 Are offline, deterministic and no registry rows stated? [Spec §FR-008]
