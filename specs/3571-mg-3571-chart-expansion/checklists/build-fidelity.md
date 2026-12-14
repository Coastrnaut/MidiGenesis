# Build Fidelity Checklist: MG Chart expansion

**Purpose**: Review the requirements for exact rebuilds before tasks and implementation
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate; it does not mean the code is done.
Reviewed by the feature agent on 2026-12-14 against spec.md, plan.md, research.md and contracts/ at the lead's
request (CLAUDE.md "review checklists before implement").

## Requirement Completeness

- [x] CHK001 Is byte equality with the delivered file stated as the acceptance for both fixtures? [Completeness, Spec US1, SC-001]
- [x] CHK002 Are all occurrence options (over, loop, once, from, skip, up, vel, fade) and anvil layers named? [Completeness, Spec FR-001]
- [x] CHK003 Are derived lanes, LAYER and mutes ordered relative to occurrences? [Completeness, Spec FR-003]
- [x] CHK004 Are controllers, bends, vibrato and pump covered, with bends resolved after all notes? [Completeness, Spec FR-005]
- [x] CHK005 Are the writer's file layout (format, resolution, track order, empty lanes, no programs) specified? [Completeness, Spec FR-007]

## Requirement Clarity

- [x] CHK006 Is the swing precedence (pattern, section, header) and the straight cases defined with exact criteria (unit set, n/8 with n divisible by 3)? [Clarity, Spec FR-002]
- [x] CHK007 Is the draw order of the random generator described (timing draw per note group, loudness draw per pitch, the song's single seeded generator)? [Clarity, Spec FR-004, research R2]
- [x] CHK008 Is "late" quantified (percent of a sixteenth)? [Clarity, Spec FR-002]
- [x] CHK009 Is the same-pitch overlap rule quantified (4 ticks gap, notes under 5 ticks dropped)? [Clarity, Spec Edge Cases]
- [x] CHK010 Is the end-of-track position quantified (1920 ticks after the last section)? [Clarity, Spec FR-006]

## Requirement Consistency

- [x] CHK011 Do the score requirements (whole ticks after the trim) agree with SC-003's note count equality? [Consistency, Spec FR-013, SC-003]
- [x] CHK012 Is the funk credit date consistent between Clarifications, US1 and FR-013 (2026-12-13)? [Consistency]
- [x] CHK013 Do the identity rules (event ID plus occurrence ID) match MG-3570's ID scheme? [Consistency, Spec FR-008, MG-3570 FR-006]

## Acceptance Criteria Quality

- [x] CHK014 Are success criteria countable (2 of 2 fixtures; 400 of 400 target with each other result reported)? [Measurability, Spec SC-001, SC-002]
- [x] CHK015 Is the seed sensitivity scenario observable (lanes with looseness differ, lanes without do not)? [Measurability, Spec US1 AS3]

## Scenario and Edge Case Coverage

- [x] CHK016 Is the failure when a drum pattern holds a non-drum pitch defined with a named diagnostic? [Edge Case, Spec Edge Cases]
- [x] CHK017 Is the empty song (no notes) outcome defined? [Edge Case, Spec Edge Cases]
- [x] CHK018 Are notes pushed out of 0..127 and tempo ramps addressed? [Edge Case, Spec Edge Cases]
- [x] CHK019 Are build remarks named with their order and wording source? [Coverage, Spec FR-011]

## Non-Functional, Dependencies, Assumptions

- [x] CHK020 Is purity stated (no AI, provider, network, file or reference-MIDI access)? [Spec FR-012, SC-004]
- [x] CHK021 Is the dependence on one builder version justified by evidence (the 400-file rebuild)? [Assumption, Spec Assumptions]
- [x] CHK022 Is the versioning rule for later timing changes stated (`mgchart-timing/1`, new name for a change)? [Spec FR-010, Context]
- [x] CHK023 Is the deferral of test runs recorded (BUILD-1000)? [Assumption, plan Constitution V]

## Notes

- All 23 items met on review; no spec change was needed.
