# Build Requirements Quality Checklist: Relation declarations for every registered metric

**Purpose**: Unit tests for the requirements of MG-712 (build domain set) before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Does every behaviour in the spec (completeness count, unknown id, other defects, MG-287 rows, hash/document) have a Given/When/Then scenario? [Completeness, Spec §US1, §US2]
- [x] CHK002 - Are negative scenarios specified for each defect class the validation must refuse (unknown id, unknown relation, unknown kind, missing map, missing direction, missing reason, duplicate, missing pair)? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the declared relation set enumerated by name, so "relation count" in the acceptance has one value? [Completeness, Spec §FR-001]
- [x] CHK004 - Is the treatment of the MG-287 velocity perturbation (not an MG-707 relation) specified? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Are the four kinds and their required companion fields (map, direction, tolerance) defined without ambiguity? [Clarity, Spec §FR-002]
- [x] CHK006 - Is "the 5 MG-287 metrics" resolved to a named, checkable set and their tested expectations (tolerances) stated? [Clarity, Spec §FR-005]
- [x] CHK007 - Is "derived from the metric's formula, units and scope" made checkable (reason present, names what the formula reads)? [Clarity, Spec §US1-5]
- [x] CHK008 - Is it stated whether declarations apply to the raw or the normalised value? [Clarity, Spec §Edge Cases]
- [x] CHK009 - Are success criteria measurable (counts, 100% of planted defects, document equality)? [Measurability, Spec §SC-001..SC-005]

## Requirement Consistency

- [x] CHK010 - Do the requirements agree with the Clarifications (one card record, `undeclared` with doubt, hash freeze by E41, offline)? [Consistency, Spec §Clarifications]
- [x] CHK011 - Do the plan Assumptions (relation source, raw values, engine-free domain of section_reorder, registry export unchanged) agree with the spec? [Consistency, Plan §Assumptions]
- [x] CHK012 - Is the "one row per metric and relation" wording of the scope consistent with the plan's compact table that expands to one declaration per pair? [Consistency, Plan §Data file]

## Error and Exit-Code Semantics

- [x] CHK013 - Is it stated that this feature adds no CLI command, exit code or diagnostic code (validation messages are library strings; the card command belongs to MG-730)? [Consistency, Spec §FR-006]

## Traceability

- [x] CHK014 - Does every acceptance item map to the named test `core.r6_metric_relation_declarations` and to an evidence file under `.autonomy/evidence/MG-712/`? [Traceability, Plan §Tests]
- [x] CHK015 - Is the committed generated document path and its regeneration command named? [Traceability, Spec §US2, Plan §Generated document]

## Constraints

- [x] CHK016 - Are the Qt-free core, offline default (zero outbound connections, 0 USD) and the no-new-Python-tooling constraints stated? [Constraints, Spec §FR-008, Plan §Summary]
- [x] CHK017 - Is it stated that no credentials, user paths or private data enter the generated document or evidence? [Constraints, Gap]

## Dependencies & Assumptions

- [x] CHK018 - Are the dependencies on MG-707 (relation catalogue) and MG-646 (card record) and the downstream users (MG-711, MG-730, E41) documented? [Dependency, Spec §Assumptions]

## Notes

- Items are evaluated in the S4.1 review; `/speckit-implement` reads checklist state but does not change markers.
