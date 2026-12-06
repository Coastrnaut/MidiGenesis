# Build Requirements Quality Checklist: Located checkers on theory definitions version 2 (MG-877)

**Purpose**: Unit tests for the requirements of the core checker change: version identity, version 1 byte identity,
the frozen seam code map, performed-input handling and the reference comparison.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met in spec.md, plan.md or contracts/; it does not
mean the implementation is done. Reviewed by the group agent on 2026-12-06 (autonomous run).

## Requirement Completeness

- [x] CHK001 Is the way a caller selects version 2 specified, including the default when nothing is given? [Completeness, Spec §FR-001, Clarifications Q1, Edge Cases]
- [x] CHK002 Are all version 2 rules each checker applies listed (V5, V6, V7, V8, V11 voice; V8 cadence; V13 both)? [Completeness, Spec §FR-001, §FR-002, §FR-004]
- [x] CHK003 Is the version identity recorded in every finding specified (`definitions_sha256` of the version 2 file)? [Completeness, Spec §FR-001, Plan §Design 1]
- [x] CHK004 Are the new finding evidence fields named (`persistence_ticks`, `separation`, `preprocessing`)? [Completeness, Spec §Key Entities]
- [x] CHK005 Are the `pre/1` parameters (grid points, snap window, rest bridge) defined, by reference to the frozen definitions contract V13? [Completeness, Spec §Key Entities, theory-definitions-v2.md §V13]
- [x] CHK006 Are the files the change touches named, and those in the frozen seam code map marked? [Completeness, Plan §Project Structure, Spec §Implementation hold]

## Requirement Clarity

- [x] CHK007 Is "byte-identical" for version 1 tied to a measurable set (every existing checker test's results, 100% of version 1 fixtures)? [Clarity, Spec §FR-003, §SC-002]
- [x] CHK008 Is the refusal of undeclared performed input specified with its reason (validation error naming `preprocessing`)? [Clarity, Spec §FR-004, Contract]
- [x] CHK009 Is it explicit that no heuristic detects performed input (caller declaration only)? [Clarity, Spec §FR-004, Clarifications Q3]
- [x] CHK010 Is the placement of V7 melody-pair results specified so they cannot be counted as verdicts? [Clarity, Clarifications Q2, Plan §Design 2]

## Requirement Consistency

- [x] CHK011 Do FR-005 (reference already at version 2) and the feature input ("carry the same changes into the reference") agree, with the MG-875 bump process named for any reference fix? [Consistency, Spec §FR-005]
- [x] CHK012 Do the hold section, FR-008 and the plan order (voice part first, cadence part after the owner-approved deviation) agree? [Consistency, Spec §Implementation hold, §FR-008, Plan §Design 5]
- [x] CHK013 Is the Qt-free, I/O-free core constraint stated consistently with the constitution and the plan? [Consistency, Spec §FR-007, Plan §Constitution Check]

## Acceptance Criteria Quality

- [x] CHK014 Are the 12 version 2 labels the acceptance counts on listed by name? [Measurability, Spec §SC-001]
- [x] CHK015 Is the acceptance test command given with exact test names? [Measurability, Spec §SC-005]
- [x] CHK016 Is the disposition outcome countable (7 of 7 rows naming MG-877)? [Measurability, Spec §FR-006, §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK017 Is the product/reference disagreement path specified (the test fails and names the fixture and both findings)? [Exception Flow, Clarifications Q4]
- [x] CHK018 Is the behaviour without Python for the reference comparison specified (labels still checked, `reference=skipped` and a failure, as in the MG-742 oracle rule)? [Edge Case, Spec §Edge Cases, Plan §Design 4]
- [x] CHK019 Are the V5-V11 boundary cases covered (held tone before the span, crossing ended by a stopped voice, non-polyphonic track, several notes before resolution, rest between t1 and t2)? [Edge Case, Spec §Edge Cases]

## Dependencies and Non-Functional

- [x] CHK020 Are predecessors and the frozen-contract dependency (MG-874 definitions and fixtures-v2 on main) documented? [Dependency, Spec §Input, §Assumptions]
- [x] CHK021 Is the offline, 0 USD, no-provider constraint stated? [Non-Functional, Spec §FR-009, Clarifications Q5]
- [x] CHK022 Is the effect on existing callers (seam metrics, studio theory) stated as unchanged by the default? [Dependency, Spec §Assumptions]

## Notes

- Review fix: CHK018 was unmet (no rule for a core test run without Python); the spec gained an edge case and plan
  decision 4 the matching text.
- Analyze fix (A1): the first wording let the test pass without Python, against the MG-742 precedent that the
  reference oracle is required; the spec, plan and CHK018 now say the run fails without it.
- `/speckit-implement` reads this checklist; it does not change its markers.
