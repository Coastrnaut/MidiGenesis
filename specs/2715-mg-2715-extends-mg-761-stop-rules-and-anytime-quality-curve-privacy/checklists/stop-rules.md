# Stop Rules Requirements Quality Checklist: MG-2715

**Purpose**: Unit tests for the fixed-point, cap and fresh-sample requirements
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Rule semantics

- [x] CHK001 - Is "fixed point" defined by an observable test (an already evaluated revision)? [Clarity, Spec §FR-001]
- [x] CHK002 - Is each new rule's position in the check order stated? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK003 - Is the difference between revision_cap and max_iterations stated? [Clarity, Spec §FR-002]

## Defaults unchanged

- [x] CHK004 (second look, independent reader: yes, FR-005 limits the fields to runs with a new option; C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 3, kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f, read at cd0451833d) - Are all new behaviours opt-in, and are the edge cases consistent with that? [Consistency, Spec §FR-001, §FR-007, §Edge Cases] (reader ae11, 2026-12-23: wrong, FR-005 gave every repair record a phase; FR-005 now limits it to runs with a new option; open for a second look)
- [x] CHK005 - Is the unchanged-default claim measurable? [Measurability, Spec §SC-004]

## Budget accounting

- [x] CHK006 - Is it clear what counts against the evaluation budget (iteration 0, repairs, fresh samples, duplicates)? [Clarity, Gap]
- [x] CHK007 - Are the numbers in the US2 independent test consistent with that counting? [Consistency, Spec §US2]
- [x] CHK008 - Is the fresh phase barred from provider calls? [Coverage, Spec §Edge Cases, §FR-008]

## Selection and outcomes

- [x] CHK009 - Is "best" defined (objective and tie rule) and the staging of a non-head best stated? [Clarity, Spec §FR-004]
- [x] CHK010 (second look, independent reader: yes, FR-006 names all four ends; C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 3, kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f, read at cd0451833d) - Is the outcome naming for a run with a fresh phase defined? [Completeness, Spec §FR-006] (reader ae11, 2026-12-23: wrong, budget_seconds and cancelled were not named; FR-006 now names all four ends; open for a second look)
- [x] CHK011 - Is the metric-registry exclusion stated? [Constraint, Spec §FR-010]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
