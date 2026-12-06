# Build Requirements Quality Checklist: Boundary-aware melody engine

**Purpose**: Requirement-quality review (build domain set) for MG-760 before tasks and implement
**Created**: 2026-12-06
**Audience/depth**: autonomous feature agent and the lead at merge; merge gate; scope this feature (P2 exclusions apply)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Completeness

- [x] CHK001 - Does every user story carry Given/When/Then scenarios, including negative cases (unknown mode value, unplaceable closing tone, planted held-out call)? [Completeness, Spec §US1-3]
- [x] CHK002 - Are the parts the mode changes, and the parts it must leave byte-identical, both specified? [Completeness, Spec §FR-002, §US1-6]
- [x] CHK003 - Is the held-out function list named in full (seam metrics, cadence classifiers, the MG-753 checker) with how it stays current? [Completeness, Plan §Design 5]
- [x] CHK004 - Are the fixtures and seeds fixed before implementation (R6-004 songs, planted songs, seeds)? [Completeness, Plan §Fixtures]

## Clarity

- [x] CHK005 - Is "closing tone" defined measurably (cadence targets at the cell end, else tonic; nearest in register; tie rule)? [Clarity, Spec §FR-003, Plan §Design 2]
- [x] CHK006 - Is "longer final note" defined measurably (held to the cell end)? [Clarity, Spec §FR-002]
- [x] CHK007 - Is "lead" defined (role Lead, ENGINE cells only; THEME cells excluded)? [Clarity, Spec §Assumptions, §Edge Cases]
- [x] CHK008 - Are success criteria measurable (percentages, byte identity, refusal)? [Measurability, Spec §SC-001..SC-005]

## Consistency

- [x] CHK009 - Do Clarifications (opt-in, one family, offline) agree with FR-001, FR-010 and the Assumptions? [Consistency]
- [x] CHK010 - Do spec and plan agree on the cell end versus the section end (a cell ending early closes at its own end)? [Consistency, Spec §Edge Cases, Plan §Design 2]
- [x] CHK011 - Do the contract and FR-007 agree on flag values, JSON field name and exit codes? [Consistency, contracts/engine-mode.md]

## Error and exit-code semantics

- [x] CHK012 - Is the unknown-value refusal mapped to the existing usage exit code (2) with no new exit code? [Spec §FR-007, §SC-005]
- [x] CHK013 - Is it stated that an unplaceable closing tone adds no new diagnostic code and changes no exit code? [Spec §FR-008]

## Traceability

- [x] CHK014 - Does every acceptance scenario map to one of the three named tests and to evidence under `.autonomy/evidence/MG-760/`? [Traceability, Plan §Traceability]
- [x] CHK015 - Are the named test names identical in spec, plan and the ledger acceptance regex? [Traceability]

## Constraints

- [x] CHK016 - Are the Qt-free core boundary, determinism (no extra random draws) and offline default stated? [Constraints, Spec §FR-005, §FR-010, Plan §Constitution Check]
- [x] CHK017 - Is the dependency on MG-756 (held-out API) and its frozen contract documented with the pipelined order? [Dependency, Plan §Assumptions]
- [x] CHK018 - Is the regeneration of the command catalog, audit and count markers for the new studio option stated? [Completeness, Plan §Design 4]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
