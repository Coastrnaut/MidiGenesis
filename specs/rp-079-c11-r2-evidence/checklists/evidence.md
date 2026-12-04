# Evidence Requirements Quality Checklist: Evidence C11-R2 (RP-079)

**Purpose**: Unit tests for the requirements of the C11-R2 evidence task (verification, merge and placement rules,
budget-clause strength, argument note, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [x] CHK001 - Are identity, cached-PDF hash and locator checks required for all four candidates before any merge? [Completeness, Spec §FR-002] (Met: FR-002 applies to every candidate; screening rows 26-29 record identity, sha256 and locator)
- [x] CHK002 - Are the fields to preserve and add on merge (incl. `music_domain`, `directness_scout`, `target_reason_original`) specified? [Completeness, Spec §FR-003, §FR-004a] (Met: FR-003, FR-004, FR-004a: all fields kept, revision 3, merged_from, music_domain, directness_scout, target_reason_original)
- [x] CHK003 - Is the content required of the argument note (joint entailment, budget clause strength, strongest concession) fully listed? [Completeness, Spec §FR-007] (Met: FR-007: joint entailment, budget clause documented not measured unless measured, strongest concession)
- [x] CHK004 - Is the logging of each decision (screening row, search-log line, RP tag) specified for all four candidates? [Completeness, Spec §FR-006, §FR-008] (Met: FR-006 (screening row) and FR-008 (search-log line tagged RP-079); User Story 3)

## Requirement Clarity
- [x] CHK005 - Is the condition under which ReasonIF is kept or dropped (per-model differences shown at the locator) stated precisely? [Clarity, Spec §Clarifications] (Met: Clarification 2: kept only if the locator shows per-model differences, entailment narrowed; otherwise dropped)
- [x] CHK006 - Is "measures provider budget enforcement" defined well enough to decide whether a work may support the budget clause? [Clarity, Spec §User Story 2, §SC-003] (Met: checklist-review Clarification defines measuring provider budget enforcement (budget parameter sent, served output or usage measured))
- [x] CHK007 - Is Verma's directness rationale under the C10-C12 definition stated so a reviewer can reproduce it? [Clarity, Spec §Clarifications] (Met: Clarification 1: per-provider and per-alias parameter and schema failures in LLM API calls = C11-R2 mechanism tested in LLM applications)
- [x] CHK008 - Is the handling of CoIn's malformed DOI (corrected, or moved to `doi_unresolved`) unambiguous? [Clarity, Spec §Clarifications] (Met: Clarification 4: registry DOI recorded exactly, else version preprint, arXiv 2505.13778 and doi_unresolved)

## Requirement Consistency
- [x] CHK009 - Is CoIn's placement under C11-R3 consistent between this spec, RP-080's spec and the merge contract's cross-reason rule? [Consistency, Spec §FR-004a, contracts/merge-record.md] (Met: FR-004a, RP-080 spec Clarification 1 and FR-005a, contracts/merge-record.md cross-reason rule (never in two reasons))
- [x] CHK010 - Do the budget-clause requirements agree with the reason's revised text ("documented by providers, not measured")? [Consistency, Spec §Input] (Met: User Story 2 and FR-007 keep "documented, not measured" as in the revised text)
- [x] CHK011 - Is the PDF cache location reconciled with the ledger acceptance text? [Conflict, Spec §Clarifications] (Met: Lead-decision Clarification: docs/pdf, out/paper-cache legacy fallback)
- [x] CHK012 - Is the baseline mismatch (ledger 2/1 vs matrix 3/1) explained? [Consistency, Spec §Assumptions] (Met: Assumptions: matrix 3/1 chosen; ledger 2/1 predates Gao et al.)

## Acceptance Criteria Quality
- [x] CHK013 - Can SC-003's "0 budget statements cite a non-measuring work" be judged objectively? [Measurability, Spec §SC-003] (Met: checklist-review Clarification defines a budget statement and its pass rule)
- [x] CHK014 - Is the end state "implemented, awaiting re-review" the acceptance outcome? [Acceptance Criteria, Spec §FR-010] (Met: FR-010: ends implemented, awaiting re-review)

## Scenario & Edge Case Coverage
- [x] CHK015 - Are requirements defined for model versions in Verma that the implementer cannot independently check? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: Verma's configuration recorded as reported, preprint status in limitations)
- [x] CHK016 - Are requirements defined for a missing cache file, a hash mismatch and an inaccurate paraphrase? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: missing cache file or hash mismatch dropped or re-fetched; paraphrase Edge Case added in checklist review: corrected or dropped)
- [x] CHK017 - Is it specified how Verma's own counterevidence (validation retries absorb failures) enters the note? [Coverage, Spec §Clarifications] (Met: Clarification 1: Verma's validation-retry counterevidence conceded in the note)
- [x] CHK018 - Is the concurrent-edit risk on `lit/C11.json` addressed (re-read before write, serialised siblings)? [Coverage, plan.md] (Met: plan.md Constraints: re-read lit/C11.json before every write, siblings serialised)

## Non-Functional / Constraints
- [x] CHK019 - Are access constraints (open access only, OpenAlex key as header only, quotes < 15 words) specified? [Non-Functional, Spec §FR-011] (Met: FR-011 (quotes, OA only, OpenAlex bearer header, no keyless call on 429) and checklist-review Clarification)
- [x] CHK020 - Is the prohibition on git writes and `.specify/feature.json` edits stated? [Constraint, Spec §FR-009] (Met: FR-009: no git writes, .specify/feature.json untouched)

## Notes
- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline.
