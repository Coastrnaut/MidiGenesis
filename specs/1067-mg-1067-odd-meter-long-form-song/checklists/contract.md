# Contract Checklist: Odd meter and long form in song from source

**Purpose**: requirements quality for meter preservation, conversion refusal, x/8 additive drums, pickup policy and run limits
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion met (autonomous run: evaluated by the
group agent against spec.md, plan.md and contracts/odd_meter.md; three gaps fixed in the spec first, see Notes).

## Requirement Completeness

- [x] CHK001 Is the rule for which meter the song uses stated, including sources with a meter change? [Completeness, Spec §FR-001]
- [x] CHK002 Is the refusal for a differing target meter named with its error code and "no output"? [Completeness, Spec §FR-002, US1/AC3]
- [x] CHK003 Is the behaviour for a target meter equal to the source meter stated? [Gap fixed, Spec §FR-008]
- [x] CHK004 Are the default additive groupings listed for each supported x/8 numerator? [Completeness, Spec §FR-003]
- [x] CHK005 Is the validity rule for request-supplied groups and its error code defined? [Gap fixed, Spec §FR-003]
- [x] CHK006 Is the fallback for an x/8 meter without groups or defaults defined and reported? [Completeness, Spec §FR-003, Edge Cases]

## Requirement Clarity

- [x] CHK007 Is "pickup" defined by a measurable tick span at the end of source bar 8? [Clarity, Spec §FR-004]
- [x] CHK008 Is the `into_next` placement rule unambiguous for non-carrying sections, the song end and bar 0? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK009 Are the cancel/deadline check points and the deadline default stated? [Gap fixed, Spec §FR-005, Clarifications]
- [x] CHK010 Is the note limit quantified with a default and a counting rule? [Clarity, Spec §FR-006, Clarifications]

## Requirement Consistency

- [x] CHK011 Are the error codes the same in spec and contract (bad_source, meter_conversion_unsupported, bad_groups, bad_pickup, cancelled, timeout, too_large)? [Consistency, contracts/odd_meter.md]
- [x] CHK012 Is the MG-1066 byte-identity rule consistent with the new optional fields all defaulting to off? [Consistency, Spec §FR-007, data-model.md]

## Acceptance Criteria Quality

- [x] CHK013 Are the 3/4 and 7/8 expectations given as independent tick values? [Measurability, US1/AC1-2, SC-001]
- [x] CHK014 Is "no partial result" measurable (no composition returned) for cancel, timeout and too-large? [Measurability, US3/AC2-4, SC-004]
- [x] CHK015 Is the wall-clock time of the long-form run kept out of pass/fail? [Clarity, Assumptions]

## Scenario and Edge Coverage

- [x] CHK016 Are invalid pickup lengths (negative, over one bar) covered? [Coverage, US2/AC3]
- [x] CHK017 Is the case of the first section not carrying the source covered for pickups? [Edge Case, Edge Cases]
- [x] CHK018 Is determinism of the output independent of the clock stated? [Non-functional, Clarifications, plan Constraints]

## Notes

- Gaps fixed before ticking: CHK003 (FR-008 added), CHK005 (bad_groups rule in FR-003 and the contract), CHK009
  (deadline 0 = none, both unset by default, in FR-005).
