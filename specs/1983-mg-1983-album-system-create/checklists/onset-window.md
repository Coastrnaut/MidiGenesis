# Onset Window Requirements Checklist: MG-1983

**Purpose**: Requirements quality of the onset-window seam reading (reviewer-owned)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement written well; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are the window's unit, range and default stated, with the default tied to the humaniser's maximum shift? [Completeness, Spec §FR-001]
- [x] CHK002 Is it stated which notes move and to where, and that durations are kept? [Completeness, Spec §FR-002]
- [x] CHK003 Are the report's fields listed per boundary and in total? [Completeness, Spec §FR-004]
- [x] CHK004 Are the error cases (unknown track, no music, window out of range) defined? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 Is "section boundary" defined (section start after the first tick)? [Clarity, Spec §FR-002]
- [x] CHK006 Is the choice between two near boundaries defined, including ties? [Clarity, Spec §Edge Cases]
- [x] CHK007 Is a note already on the boundary excluded from the moved count? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK008 Do FR-003 and the Assumptions agree that the frozen measures and E17 are untouched and E17 is not rerun? [Consistency, Spec §FR-003]
- [x] CHK009 Is window 0 consistently described as the plain frozen reading? [Consistency, Spec §Scenario 2]

## Acceptance Criteria Quality

- [x] CHK010 Is the planted fault (onset moved 12 ticks before the boundary) measurable against the grid song? [Measurability, Spec §SC-001]
- [x] CHK011 Are the refused windows named exactly? [Measurability, Spec §SC-003]

## Non-Functional

- [x] CHK012 Are read-only, offline, deterministic and no registry rows stated? [Spec §FR-005]
