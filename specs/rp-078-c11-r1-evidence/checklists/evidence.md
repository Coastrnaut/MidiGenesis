# Evidence Requirements Quality Checklist: Evidence C11-R1 (RP-078)

**Purpose**: Unit tests for the requirements of the C11-R1 evidence task (verification, merge rules, directness,
argument note, counterevidence, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [ ] CHK001 - Are all three verification checks (identity, cached-PDF hash, locator read) required before any of the three merges? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the set of fields to preserve and to add on merge (`revision`, `merged_from`, `music_domain`, `directness_scout`) specified? [Completeness, Spec §FR-003, data-model.md]
- [ ] CHK003 - Is the logging requirement for a dropped candidate (where, which reason, RP tag) specified? [Completeness, Spec §FR-006, §FR-008]
- [ ] CHK004 - Are requirements defined for what the argument note must contain (joint entailment, strongest counterevidence, answer or concession)? [Completeness, Spec §FR-007]

## Requirement Clarity
- [ ] CHK005 - Is "direct" for this reason defined unambiguously (C10-C12 definition: mechanism tested in LLM agents or applications), so two reviewers would label HAL and Zhu et al. the same way? [Clarity, Spec §Clarifications, §FR-004]
- [ ] CHK006 - Is the "strongest counterevidence" for C11-R1 identified precisely enough (fixed format as treatment vs. unverifiable remote serving)? [Clarity, research.md D5]
- [ ] CHK007 - Is it unambiguous which list each candidate enters (HAL and Zhu `links`, Cai `contrary`) and on what condition? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is HAL's own caveat (it exposes rather than removes scaffold effects) required to appear in `limitations` or the note? [Clarity, Spec §Clarifications]

## Requirement Consistency
- [ ] CHK009 - Is the 4-sentence note limit consistent with the umbrella spec's argument-note rule? [Consistency, Spec §FR-007]
- [ ] CHK010 - Are the permitted write targets consistent across spec FR-009, plan and quickstart? [Consistency]
- [ ] CHK011 - Is the PDF cache location (`docs/pdf/`) reconciled with the ledger acceptance text's `out/paper-cache`? [Conflict, Spec §Clarifications]
- [ ] CHK012 - Is the baseline mismatch (ledger 2/2 vs matrix 3/3) explained and one value chosen? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality
- [ ] CHK013 - Can SC-003 ("100% of works named in the note are counted or merged") be judged objectively? [Measurability, Spec §SC-003]
- [ ] CHK014 - Is the end state "implemented, awaiting re-review" defined as the acceptance outcome rather than "done"? [Acceptance Criteria, Spec §FR-010]

## Scenario & Edge Case Coverage
- [ ] CHK015 - Are requirements defined for a hash mismatch, an unresolvable proceedings DOI (Zhu et al.) and an inaccurate paraphrase? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is the concurrent-edit risk on `lit/C11.json` (other agents, sibling RP-079..081) addressed with a re-read-before-write requirement? [Coverage, Spec §Edge Cases, plan.md]
- [ ] CHK017 - Is it specified what happens if a candidate's venue claim (HAL as ICLR 2026) cannot be confirmed? [Gap, research.md D3]
- [ ] CHK018 - Is the cross-reason relevance of Cai et al. (also C11-R2) handled without double placement? [Coverage, Spec §Clarifications]

## Non-Functional / Constraints
- [ ] CHK019 - Are access constraints (open access only, OpenAlex key as header only, quotes < 15 words) specified? [Non-Functional, Spec §FR-011, plan.md]
- [ ] CHK020 - Is the prohibition on git writes and on `.specify/feature.json` edits stated? [Constraint, Spec §FR-009]

## Notes
- Items are left unchecked for the reviewer.
