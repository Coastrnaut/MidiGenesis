# Build Requirements Quality Checklist: Song-to-song key, tempo and seam relations

**Purpose**: Requirement-quality review (build domain set) for MG-759 before tasks and implement
**Created**: 2026-12-06
**Audience/depth**: autonomous feature agent and the lead at merge; merge gate; scope this feature

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Completeness

- [x] CHK001 - Does every user story carry Given/When/Then scenarios, including negative cases (invalid plan, declared/realised key mismatch, empty window, fewer than two tracks)? [Completeness, Spec §US1-3]
- [x] CHK002 - Is every relation name (`same`, `relative`, `dominant`, `subdominant`, `step`, `free`) defined measurably from the estimated keys? [Completeness, Spec §FR-001, Plan §Design 2]
- [x] CHK003 - Are all plan validation failures named with their album diagnostic codes? [Completeness, Spec §FR-006, Plan §Design 1]
- [x] CHK004 - Are the fixtures (albums from R6-004 songs, planted violations, seed) and the golden fixed before implementation? [Completeness, Plan §Fixtures]
- [x] CHK005 - Is where the relation plan is stored, and which plan source applies when (file, album, default), specified? [Completeness, Spec §FR-001, Plan §Design 6]

## Clarity

- [x] CHK006 - Is "realised tempo at the seam" defined for tempo maps with changes? [Clarity, Spec §Edge Cases, Plan §Design 3]
- [x] CHK007 - Is the half/double-time tolerance quantified? [Clarity, Spec §Edge Cases, Plan §Design 3]
- [x] CHK008 - Is the 4-bar window and its short-song fallback defined, including which bar grid is used? [Clarity, Spec §FR-005, Plan §Design 4]
- [x] CHK009 - Is the key-profile distance defined (which profiles, which distance)? [Clarity, Spec §Assumptions]
- [x] CHK010 - Is the album outcome aggregation rule (pass/fail/measured/not_applicable) defined? [Clarity, Plan §Design 5]

## Consistency

- [x] CHK011 - Do the Clarifications (default free, 4-bar window, `unchecked` status, offline) agree with FR-002, FR-005, FR-008, FR-010? [Consistency]
- [x] CHK012 - Do the spec seam metric list and the plan's reuse of the MG-756 section-seam definitions agree (no redefinition)? [Consistency, Spec §US2, Plan §Design 4]
- [x] CHK013 - Do the contract, FR-007 and US3 agree on command name, options, outcome field and exit classes? [Consistency, contracts/album-relations.md]

## Error and exit-code semantics

- [x] CHK014 - Are invalid plan and unreadable plan file mapped to existing studio exit classes with no new exit code? [Spec §FR-007, contracts]
- [x] CHK015 - Is it stated that a `not_measured` value is never counted as a pass? [Spec §US2-5, Plan §Constitution Check]

## Traceability

- [x] CHK016 - Does every acceptance scenario map to one of the three named tests and to evidence under `.autonomy/evidence/MG-759/`? [Traceability, Plan §Traceability]
- [x] CHK017 - Are the named test names identical in spec, plan and the ledger acceptance regex? [Traceability]

## Constraints and dependencies

- [x] CHK018 - Are the Qt-free core boundary, determinism (byte-identical JSON) and offline default stated? [Constraints, Spec §FR-009, §FR-010]
- [x] CHK019 - Are the dependencies on MG-756 and MG-695 and their frozen contracts documented with the pipelined order? [Dependency, Spec §Assumptions, Plan §Assumptions]
- [x] CHK020 - Is the regeneration of the command catalog, audit and count markers for the new studio command stated? [Completeness, Plan §Design 6]
- [x] CHK021 - Is the R6-006 registry recording of the album seam ids specified (ids and status)? [Completeness, Spec §FR-008, Plan §Design 7]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
