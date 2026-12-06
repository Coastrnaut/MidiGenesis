# Build Requirements Quality Checklist: Property-based harness with seeded generation and shrinking

**Purpose**: Unit tests for the requirements of MG-711 (build domain set) before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Does every behaviour (search, counting, shrinking, saving, replay, determinism, size bounds) have a Given/When/Then scenario? [Completeness, Spec §US1-US3]
- [x] CHK002 - Are negative scenarios specified (inapplicable case, unknown value, not-checkable declaration, planted bug not found, shrunk case not reproducing)? [Completeness, Spec §US1-3, §US1-4, §US2-1]
- [x] CHK003 - Are the generated song elements (tracks, drums, metre, tempo map, notes, chords, key, sections) and their bounds stated? [Completeness, Spec §FR-001, Plan §Generator]
- [x] CHK004 - Is the content of the saved counterexample (MGL, SMF, JSON fields) enumerated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "found within 200 cases" defined by case index, and "at most 4 notes" by a count over all tracks? [Clarity, Spec §SC-001]
- [x] CHK006 - Is "detectable violation rate" defined (rule of three, 3 / checked (passed) cases, 95%)? [Clarity, Spec §FR-003]
- [x] CHK007 - Are the judging rules for each declaration kind, including the equivariant tempo map and its tolerance, stated? [Clarity, Spec §FR-002, Plan §Judging]
- [x] CHK008 - Is "minimal" defined operationally (fixpoint of the fixed pass order or 2,000 steps)? [Clarity, Spec §FR-004]
- [x] CHK009 - Is "byte for byte" tied to named artefacts (report JSON, MGL, SMF, record JSON)? [Measurability, Spec §SC-003]

## Requirement Consistency

- [x] CHK010 - Do requirements agree with the Clarifications (C++ core, shrink order and limit, card tolerance, 1,000 cases, offline)? [Consistency, Spec §Clarifications]
- [x] CHK011 - Is the handling of the two MGL-level relations (respelling identity, section reorder inapplicable on scores) consistent between spec edge cases and plan? [Consistency, Spec §Edge Cases, Plan §Relations]
- [x] CHK012 - Is the relation set the same as MG-712's declared keys? [Consistency, Spec §FR-002]

## Error and Exit-Code Semantics

- [x] CHK013 - Is it stated that no exit code or diagnostic code is added and that inapplicable reasons reuse the MG-707 codes plus one documented reason? [Consistency, Contract]

## Traceability

- [x] CHK014 - Does each acceptance scenario map to one of the three named tests and to evidence under `.autonomy/evidence/MG-711/`? [Traceability, Gap]
- [x] CHK015 - Is the committed planted-bug sample path named and its regeneration command given? [Traceability, Plan §Assumptions, Quickstart]

## Constraints

- [x] CHK016 - Are Qt-free core, offline (0 USD), no clock/global random state and planted-bug-in-test-only stated? [Constraints, Spec §FR-006, §FR-008]
- [x] CHK017 - Is it stated that counterexample records carry no user paths or private data? [Constraints, Gap]

## Dependencies & Assumptions

- [x] CHK018 - Are dependencies on MG-707 (transforms), MG-712 (declarations), MG-158 (decompiler) and MG-287 (velocity rule) documented? [Dependency, Plan §Summary]
