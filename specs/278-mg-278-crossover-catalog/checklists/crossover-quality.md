# Crossover Catalog Requirements Quality Checklist: MG-278 Crossover catalog

**Purpose**: Reviewer-owned "unit tests for the requirements" of the crossover catalog (validity, provenance, alignment, locks, constraints, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; depth Standard; audience: lead reviewer (PR).

## Requirement Completeness

- [x] CHK001 - Is each of the five kinds defined by its unit, the material exchanged and the material kept? [Completeness, Spec §FR-005]
- [x] CHK002 - Are all repair steps listed, and is it stated which ones flag an origin as repaired? [Completeness, Spec §FR-006]
- [x] CHK003 - Are origins defined for notes and for chords, including rhythm's separate pitch source? [Completeness, Spec §Key Entities, §Clarifications]
- [x] CHK004 - Is the lineage metadata written into the child specified? [Completeness, Spec §US2/AC3]

## Requirement Clarity

- [x] CHK005 - Is the bar mapping between parents (label, index, tiling, fallback) unambiguous for parents with different forms? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the key alignment (shortest signed interval, -6..+5) and its treatment of differing modes defined? [Clarity, Spec §FR-004, §Assumptions]
- [x] CHK007 - Is "phrase" defined precisely (rest of at least one beat, measured from the latest note end)? [Clarity, Spec §FR-005, Gap]
- [x] CHK008 - Is the unit and track selection rule (uniform by seed among eligible units) stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 - Is the "child keeps A's identities" rule consistent with harmonic repair changing A pitches? [Consistency, Spec §FR-003, §Clarifications]
- [x] CHK010 - Are lock rules consistent with MG-277's editable-material model (track, note, chord, section)? [Consistency, Spec §FR-007]
- [x] CHK011 - Is the separation from the unchanged round-1 crossover stated consistently in spec and plan? [Consistency, Spec §Context, §FR-010]

## Acceptance Criteria Quality

- [x] CHK012 - Is "no invalid score" measurable (zero validation errors over a stated number of children)? [Measurability, Spec §SC-001]
- [x] CHK013 - Is "provenance retained" measurable with exact formulas for unrepaired origins? [Measurability, Spec §SC-002, §US2/AC2]
- [x] CHK014 - Is the size bound quantified? [Measurability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are parents with different track counts, track orders, forms and keys covered? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Are requirements defined for B tracks without a role partner and for empty B material? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Are meter changes inside the piece addressed beyond "equal meters"? [Edge Case, Spec §FR-004]
- [x] CHK018 - Is behaviour defined when every eligible unit lies in a locked section? [Edge Case, Spec §Clarifications]

## Non-Functional, Dependencies and Constraints

- [x] CHK019 - Is the offline, Qt-free, deterministic requirement stated? [Non-Functional, Spec §FR-009, §FR-010]
- [x] CHK020 - Are sources recorded with claims, limitations and provenance? [Traceability, research.md]
- [x] CHK021 - Is the evidence for the native gates (red log, Debug/Release, core) specified? [Traceability, Plan §Constitution Check]
- [x] CHK022 - Are non-goals (no quality claim, no evolve() change) explicit? [Scope, Spec §Non-Goals]

## Notes

- Reviewer-owned; `/speckit-implement` reads but never toggles these markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked exact per-operator change/preserve postconditions with lock audits on a copy, crossover origins recorded per note and chord, the exact toy oracle for diversity search, and region-restricted refinement through catalog operators only. The MG-279/280 primary sources are recorded honestly as pending register verification (follow-up for the lead).
