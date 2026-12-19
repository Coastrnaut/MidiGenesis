# Requirements Quality Checklist: located line clash report (MG-1471)

**Purpose**: Unit tests for the requirements of the clash report (classification, location, boundary, doublings,
exclusions, text) before implementation.
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met. Reviewed by the build-slot agent
under the lead's brief ("review every item, tick only what is met, fix the spec for the rest").

## Requirement Completeness

- [x] CHK001 Are all three finding kinds (clash, unison doubling, octave doubling) defined with their pitch rule? [Spec §FR-001]
- [x] CHK002 Are all location fields of a finding listed (tick, bar, beat, section, both start sections)? [Spec §FR-002]
- [x] CHK003 Is the boundary marking defined, including the order of the two section names? [Spec §FR-003]
- [x] CHK004 Is a summary with separate clash and doubling counts required? [Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is "sound together" defined precisely enough to decide touching notes? [Spec §Edge Cases, contract]
- [x] CHK006 Is the bar/beat numbering base (1-based) and odd-metre beat rule stated? [Spec §Clarifications, §FR-002]
- [x] CHK007 Is the text line format given exactly, including pitch naming? [Spec §Clarifications]
- [x] CHK008 Is "pitched part" defined (roles and drum channel excluded)? [Spec §Assumptions, §Edge Cases]

## Requirement Consistency

- [x] CHK009 Is the clash interval definition consistent with the existing product definition (1 or 11 mod 12)? [Spec §Assumptions]
- [x] CHK010 Do the acceptance scenarios and FR-001 agree that octave doublings are not clashes? [Spec §US1 scenario 3, §FR-001]

## Acceptance Criteria Quality

- [x] CHK011 Are success criteria countable on the planted song (exactly one clash, one unison doubling)? [Spec §SC-001]
- [x] CHK012 Is the coverage of location data measurable (100% of findings)? [Spec §SC-002]

## Edge Case Coverage

- [x] CHK013 Are same-part pairs, drum parts and touching notes excluded explicitly? [Spec §Edge Cases]
- [x] CHK014 Is a pair reported once (no duplicate per overlapping tick)? [Spec §Edge Cases]
- [x] CHK015 Is a location outside every section defined? [Spec §Edge Cases]
- [x] CHK016 Is the behaviour for a song with no sections or no pitched parts defined? [Spec §Edge Cases]

## Non-Functional / Dependencies

- [x] CHK017 Are read-only, deterministic ordering and Qt-free placement required? [Spec §FR-006]
- [x] CHK018 Is the absence of a CLI/studio surface stated as out of scope? [Spec §Assumptions]

## Notes

- CHK016 failed on first review (no rule for an empty song); the spec now states that a song with no pitched parts or
  no overlapping notes gives an empty report with zero counts, and every location reads "(none)" when there are no
  sections. Re-reviewed: met.
