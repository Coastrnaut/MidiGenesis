# Seam Preview Checklist: MG-3021

**Purpose**: Unit tests for the requirements of the seam edit preview
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Rule Completeness and Clarity

- [x] CHK001 Is each take's allowed change set stated as fields that may change and fields that may not? [Completeness, Spec §FR-003, FR-004]
- [x] CHK002 Is the tension rule exact about which note moves, to which pitch, and how ties are broken? [Clarity, Spec §FR-003]
- [x] CHK003 Is the texture formula exact, including the cap at 127 and "never lowered"? [Clarity, Spec §FR-004]
- [x] CHK004 Is the combined take defined as a composition of the two rules in a fixed order? [Clarity, Spec §FR-005]
- [x] CHK005 Are "drum track", "bar", "beat" and "eighth note" defined for any meter? [Clarity, Spec §Clarifications]

## Audition Parity

- [x] CHK006 Is the audition window defined by ticks and identical for all four takes, including at the song start and end? [Measurability, Spec §FR-007]
- [x] CHK007 Is it stated which song properties every take keeps (track settings, sections, chords, key, tempo)? [Completeness, Spec §FR-006]
- [x] CHK008 Is "auditioned" defined without a listening claim? [Assumption, Spec §Assumptions]

## Locks and Refusals

- [x] CHK009 Are all lock kinds (track, section, region notes lock, locked note) given an outcome? [Coverage, Spec §Edge Cases]
- [x] CHK010 Are the refusal codes and exit codes listed and consistent between spec and contract? [Consistency, Spec §US2, Contract]

## Acceptance Criteria Quality

- [x] CHK011 Is each planted fault of the checker named, with the rule it must report? [Measurability, Spec §SC-002, FR-009]
- [x] CHK012 Is determinism stated as byte-identical output? [Measurability, Spec §SC-004]

## Scope and Dependencies

- [x] CHK013 Are the parts of the source ask that are not built (perceived fit, template reuse) named as out of scope with a reason? [Gap, Spec §Assumptions]
- [x] CHK014 Is the held-out seam guard stated (no seam metric read)? [Assumption, Spec §Assumptions, Plan]

## Notes

- Review 2026-12-21: 14 of 14 met. CHK009 failed first (region locks and locked notes were only in the plan); the
  spec's edge cases now give every lock kind its outcome.

- `/speckit-implement` reads checklist state but does not change markers.
