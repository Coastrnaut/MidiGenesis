# Evidence Requirements Quality Checklist: Evidence C11-R2 (RP-079)

**Purpose**: Unit tests for the requirements of the C11-R2 evidence task (verification, merge and placement rules,
budget-clause strength, argument note, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [ ] CHK001 - Are identity, cached-PDF hash and locator checks required for all four candidates before any merge? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are the fields to preserve and add on merge (incl. `music_domain`, `directness_scout`, `target_reason_original`) specified? [Completeness, Spec §FR-003, §FR-004a]
- [ ] CHK003 - Is the content required of the argument note (joint entailment, budget clause strength, strongest concession) fully listed? [Completeness, Spec §FR-007]
- [ ] CHK004 - Is the logging of each decision (screening row, search-log line, RP tag) specified for all four candidates? [Completeness, Spec §FR-006, §FR-008]

## Requirement Clarity
- [ ] CHK005 - Is the condition under which ReasonIF is kept or dropped (per-model differences shown at the locator) stated precisely? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "measures provider budget enforcement" defined well enough to decide whether a work may support the budget clause? [Clarity, Spec §User Story 2, §SC-003]
- [ ] CHK007 - Is Verma's directness rationale under the C10-C12 definition stated so a reviewer can reproduce it? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is the handling of CoIn's malformed DOI (corrected, or moved to `doi_unresolved`) unambiguous? [Clarity, Spec §Clarifications]

## Requirement Consistency
- [ ] CHK009 - Is CoIn's placement under C11-R3 consistent between this spec, RP-080's spec and the merge contract's cross-reason rule? [Consistency, Spec §FR-004a, contracts/merge-record.md]
- [ ] CHK010 - Do the budget-clause requirements agree with the reason's revised text ("documented by providers, not measured")? [Consistency, Spec §Input]
- [ ] CHK011 - Is the PDF cache location reconciled with the ledger acceptance text? [Conflict, Spec §Clarifications]
- [ ] CHK012 - Is the baseline mismatch (ledger 2/1 vs matrix 3/1) explained? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality
- [ ] CHK013 - Can SC-003's "0 budget statements cite a non-measuring work" be judged objectively? [Measurability, Spec §SC-003]
- [ ] CHK014 - Is the end state "implemented, awaiting re-review" the acceptance outcome? [Acceptance Criteria, Spec §FR-010]

## Scenario & Edge Case Coverage
- [ ] CHK015 - Are requirements defined for model versions in Verma that the implementer cannot independently check? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Are requirements defined for a missing cache file, a hash mismatch and an inaccurate paraphrase? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is it specified how Verma's own counterevidence (validation retries absorb failures) enters the note? [Coverage, Spec §Clarifications]
- [ ] CHK018 - Is the concurrent-edit risk on `lit/C11.json` addressed (re-read before write, serialised siblings)? [Coverage, plan.md]

## Non-Functional / Constraints
- [ ] CHK019 - Are access constraints (open access only, OpenAlex key as header only, quotes < 15 words) specified? [Non-Functional, Spec §FR-011]
- [ ] CHK020 - Is the prohibition on git writes and `.specify/feature.json` edits stated? [Constraint, Spec §FR-009]

## Notes
- Items are left unchecked for the reviewer.
