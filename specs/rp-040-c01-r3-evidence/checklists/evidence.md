# Evidence Requirements Quality Checklist: Evidence C01-R3 (RP-040)

**Purpose**: Unit tests for the requirements of the C01-R3 evidence task (directness, no-direct search trail, label
correction, note scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [ ] CHK001 - Are both outcomes (direct link merged; no direct link survives) given complete requirements, including what is written to `lit/C01.json` in each? [Completeness, Spec §FR-002, §FR-011]
- [ ] CHK002 - Are the limitations that a merged Music Atelier link must state (idea-level, one example, unknown sampling) enumerated? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is the content of the no-direct search record (queries, sources, conclusion, date) specified? [Completeness, contracts/no-direct-search.md]

## Requirement Clarity
- [ ] CHK004 - Is "direct" applied to Music Atelier with a stated test that two reviewers would apply identically? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Are the trail's query themes (synonyms, older vs 2023-2026 work, one chaining step) specified, not only the count? [Clarity, research.md D2]
- [ ] CHK006 - Is it clear which prior queries (scout, ev2-a) may be referenced and that they do not count toward the 6? [Clarity, research.md D2]
- [ ] CHK007 - Is "hosted APIs" as the scope of the temperature-0 finding stated unambiguously for the note? [Clarity, Spec §US3]

## Requirement Consistency
- [ ] CHK008 - Is the working baseline (matrix 3/0) consistent across spec, plan and ledger acceptance (2/0)? [Consistency, Spec §Assumptions]
- [ ] CHK009 - Is the Yuan et al. relabel to indirect consistent with the round-2 review and the matrix, and is the lead's override path stated? [Consistency, Spec §FR-005, §Clarifications]
- [ ] CHK010 - Is a fourth link consistent with the umbrella "3 is a target; a fourth needs a direct study" rule? [Consistency, plan.md Complexity Tracking]

## Acceptance Criteria Quality
- [ ] CHK011 - Can SC-001 be judged objectively in both outcomes (direct link, or 6+ queries over 2+ sources)? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is the tagging of this task's queries in the search log specified so the quickstart count is reproducible? [Measurability, Gap, quickstart.md step 3]

## Scenario & Edge Case Coverage
- [ ] CHK013 - Are requirements defined for a lead re-review downgrade of Music Atelier after merge? [Coverage, Spec §Clarifications]
- [ ] CHK014 - Is it specified what happens if the IJCAI PDF is not open access or the hash mismatches? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the separation between literature (variation exists) and system evidence (X1 repeatability) required in the note? [Coverage, Spec §FR-006, §Assumptions]

## Non-Functional / Constraints
- [ ] CHK016 - Are the OpenAlex call budget and the no-arXiv-API rule stated? [Non-Functional, plan.md Technical Context]
- [ ] CHK017 - Are write-scope and no-git rules stated? [Constraint, Spec §FR-008]

## Notes
- Items are left unchecked for the reviewer.
