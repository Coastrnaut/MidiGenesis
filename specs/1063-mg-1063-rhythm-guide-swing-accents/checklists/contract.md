# Contract and Requirements Quality Checklist: Rhythm guide, swing and kick/bass accents

**Purpose**: Unit tests for the requirements of MG-1063 (guide, guided bass, swing, relationship, default identity)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md), [contract](../contracts/rhythm_guide.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Are all refusal codes of guide construction and guided bass listed in the functional requirements, matching the contract table? [Completeness, Spec §FR-002, Contract]
- [x] CHK002 - Are the pitch, duration and velocity rules of shared and complementary bass notes specified, not only their onsets? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the "free off-beat position" used for complementary onsets defined exactly? [Clarity, Spec §FR-003]
- [x] CHK004 - Is the coordinated route's fallback behaviour (when a section has no usable guide) specified with its report text? [Completeness, Spec §FR-009, US4]
- [x] CHK005 - Are the presets, seeds and hash method of the default byte-identity evidence named? [Completeness, Spec §Clarifications, SC-004]

## Requirement Clarity

- [x] CHK006 - Is the accent rule for kick onsets stated with an exact threshold and beat definition? [Clarity, Spec §FR-001]
- [x] CHK007 - Is the swing mapping stated as an exact formula with its ratio range and rounding? [Clarity, Spec §FR-007]
- [x] CHK008 - Is "displaced accent" defined with an exact tick window? [Clarity, Spec §FR-006]
- [x] CHK009 - Is "higher energy" in FR-005 tied to measurable density and velocity changes? [Measurability, Spec §FR-005, SC-003]

## Requirement Consistency

- [x] CHK010 - Are the error code names consistent between the user stories, the requirements and the contract? [Consistency]
- [x] CHK011 - Is the humanization rule of the coordinated route consistent between FR-010, the clarifications and the research decision? [Consistency, Spec §FR-010]
- [x] CHK012 - Is the statement that the six existing bass strategies and the registry stay unchanged consistent with the plan's file list? [Consistency, Spec §FR-011, Plan]

## Acceptance Criteria Quality

- [x] CHK013 - Does every success criterion name its evidence (test name or log)? [Traceability, Spec §SC-001..005]
- [x] CHK014 - Does each acceptance id (R8F18-AC01, AC02, AC05) map to at least one Given/When/Then scenario and one success criterion? [Traceability]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are negative scenarios specified for swing (bad ratio, negative tick, wrong beat conversion)? [Coverage, US2]
- [x] CHK016 - Are local-response, empty-guide, invalid-tick, missing-role and repeated-seed controls specified (master plan F18 exit)? [Coverage, US1, US4]
- [x] CHK017 - Are non-4/4 meters and kicks at the span end addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK018 - Are the offline/no-provider, Qt-free and determinism constraints stated? [Non-Functional, Spec §Assumptions, Plan]
- [x] CHK019 - Is the relation to the later recipe feature (MG-1068) and to owner listening (POP-06) stated as out of scope with no preference claim? [Dependency, Spec §Assumptions]
- [x] CHK020 - Is the guide's lifetime (one synchronous call, value copy) stated? [Assumption, Spec §Clarifications]

## Notes

- Review 2026-12-10 (feature agent, autonomous run): 20/20 met after spec fixes: CHK001/CHK010 FR-002 now lists every
  refusal code of the contract (bad_span, span_mismatch, bad_control added); CHK002/CHK003/CHK009 FR-003/FR-005 now
  define free positions, pitch, velocity and duration rules; CHK013 every SC names its `core.rhythm_guide` evidence.
