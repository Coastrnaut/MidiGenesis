# Metric quality checklist: Structureness indicator

**Purpose**: Requirements-quality review of the metric definition, planted acceptance and registry obligations before tasks and implementation.
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned; `[x]` means the reviewer judged the requirement criterion satisfied, not that code is done.

## Requirement Completeness

- [ ] CHK001 - Is every registry field (formula, units, direction, advisory range, scope, confidence rule, unknown conditions, overlap, fixture, source) required for each new id? [Completeness, Spec §FR registry entry]
- [ ] CHK002 - Is the literature source named with author or title, year and DOI or arXiv id in the requirements? [Completeness, Spec §Input]
- [ ] CHK003 - Are the unknown conditions listed exhaustively, each with a reason in the explanation? [Completeness, Spec §FR unknown]
- [ ] CHK004 - Is the content of the explanation for a known value specified? [Completeness, Spec §FR explanation]

## Requirement Clarity

- [ ] CHK005 - Is the computation defined precisely enough that two implementers would get the same value on the planted fixture? [Clarity, Spec §FR]
- [ ] CHK006 - Is the relation between raw and normalized value stated (formula and range)? [Clarity]
- [ ] CHK007 - Are the inputs (which tracks, which notes, which chord or beat) unambiguous? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK008 - Are the metric id, family `literature` and category consistent between spec, plan and contract? [Consistency]
- [ ] CHK009 - Do the clarifications agree with the functional requirements and edge cases (no contradictory leftovers)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 - Is the planted pass case stated with an exact or toleranced expected value? [Measurability, Spec §SC-001]
- [ ] CHK011 - Is the planted failure of the ledger acceptance (the wrong implementation) turned into a concrete, checkable contrast? [Measurability, Spec §User Story 1]
- [ ] CHK012 - Is the catalog golden acceptance (AC-1) stated with a pass and a fail condition? [Measurability, Spec §User Story 2]

## Scenario Coverage

- [ ] CHK013 - Are primary (known value), empty or degenerate (unknown) and catalog-listing scenarios all covered by acceptance scenarios? [Coverage]

## Non-Functional Requirements

- [ ] CHK014 - Is the Qt-free, offline core constraint stated? [Completeness, Spec §FR Qt-free]
- [ ] CHK015 - Is the guarantee that existing metric values, ids and order stay unchanged stated and measurable? [Measurability, Spec §SC no regression]
- [ ] CHK016 - Is the metric framed as a diagnostic, not a quality score (direction never says better)? [Clarity, Spec §FR direction]

## Dependencies & Assumptions

- [ ] CHK017 - Are the adaptations from the published definition (symbolic data instead of audio or hand annotation) documented as assumptions? [Assumption]
- [ ] CHK018 - Is the relation-declaration hash change and its hand-off to the lead documented? [Dependency, Spec §Assumptions]

## Feature-specific Clarity

- [ ] CHK019 - Are the bar feature, the similarity and the repetition threshold all fixed numerically? [Clarity, Spec §FR-002..FR-004]
- [ ] CHK020 - Is the fitness formula (score, coverage, harmonic mean) stated with its zero case? [Clarity, Spec §FR-005]
- [ ] CHK021 - Are the three scale ranges and the minimum song length per scale stated? [Clarity, Spec §FR-006, FR-007]
- [ ] CHK022 - Is the cost bound for long songs a stated requirement rather than only an edge-case note? [Completeness, Gap]
- [ ] CHK023 - Is the expected shuffled-bar value given, not only 'lower'? [Measurability, Spec §User Story 1]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
