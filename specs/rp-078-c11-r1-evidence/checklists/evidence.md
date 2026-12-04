# Evidence Requirements Quality Checklist: Evidence C11-R1 (RP-078)

**Purpose**: Unit tests for the requirements of the C11-R1 evidence task (verification, merge rules, directness,
argument note, counterevidence, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [x] CHK001 - Are all three verification checks (identity, cached-PDF hash, locator read) required before any of the three merges? [Completeness, Spec §FR-002] (Met: FR-002 requires identity, docs/pdf sha256 and a locator read before each merge; screening rows 23-25 record all three)
- [x] CHK002 - Is the set of fields to preserve and to add on merge (`revision`, `merged_from`, `music_domain`, `directness_scout`) specified? [Completeness, Spec §FR-003, data-model.md] (Met: FR-003, FR-004 and data-model.md: all candidate fields kept, revision 3, merged_from, music_domain, directness_scout)
- [x] CHK003 - Is the logging requirement for a dropped candidate (where, which reason, RP tag) specified? [Completeness, Spec §FR-006, §FR-008] (Met: FR-006 (screening-C11.csv row with the failing check) and FR-008 (search-log-C11.jsonl tagged RP-078))
- [x] CHK004 - Are requirements defined for what the argument note must contain (joint entailment, strongest counterevidence, answer or concession)? [Completeness, Spec §FR-007] (Met: FR-007: at most 4 sentences, joint entailment, strongest counterevidence conceded or answered)

## Requirement Clarity
- [x] CHK005 - Is "direct" for this reason defined unambiguously (C10-C12 definition: mechanism tested in LLM agents or applications), so two reviewers would label HAL and Zhu et al. the same way? [Clarity, Spec §Clarifications, §FR-004] (Met: Clarifications 2 and FR-004: C10-C12 definition (mechanism tested in LLM agents or applications), scout value kept in directness_scout)
- [x] CHK006 - Is the "strongest counterevidence" for C11-R1 identified precisely enough (fixed format as treatment vs. unverifiable remote serving)? [Clarity, research.md D5] (Met: research.md D5 and User Story 2: fixed format as a treatment (Sclar, Mizrahi, Tam, OLMES) and unverifiable remote serving (Cai et al.))
- [x] CHK007 - Is it unambiguous which list each candidate enters (HAL and Zhu `links`, Cai `contrary`) and on what condition? [Clarity, Spec §Clarifications] (Met: Clarifications 1 and 3: HAL and Zhu to links if the locator shows outside-model choices change scores; Cai to contrary)
- [x] CHK008 - Is HAL's own caveat (it exposes rather than removes scaffold effects) required to appear in `limitations` or the note? [Clarity, Spec §Clarifications] (Met: Clarification 1: HAL's caveat goes into limitations and the note)

## Requirement Consistency
- [x] CHK009 - Is the 4-sentence note limit consistent with the umbrella spec's argument-note rule? [Consistency, Spec §FR-007] (Met: FR-007 matches the umbrella rule (rp-001 definitions, 4 sentences); checklist-review Clarification: limit applies to the note as first written, later notes follow the review files)
- [x] CHK010 - Are the permitted write targets consistent across spec FR-009, plan and quickstart? [Consistency] (Met: FR-009, plan.md Constraints and Research artifacts (same three lit files; docs/pdf read only) and quickstart)
- [x] CHK011 - Is the PDF cache location (`docs/pdf/`) reconciled with the ledger acceptance text's `out/paper-cache`? [Conflict, Spec §Clarifications] (Met: Lead-decision Clarification: docs/pdf, out/paper-cache legacy fallback)
- [x] CHK012 - Is the baseline mismatch (ledger 2/2 vs matrix 3/3) explained and one value chosen? [Consistency, Spec §Assumptions] (Met: Assumptions: matrix 3/3 chosen; ledger 2/2 predates OLMES)

## Acceptance Criteria Quality
- [x] CHK013 - Can SC-003 ("100% of works named in the note are counted or merged") be judged objectively? [Measurability, Spec §SC-003] (Met: checklist-review Clarification defines named works and the pass rule for SC-003)
- [x] CHK014 - Is the end state "implemented, awaiting re-review" defined as the acceptance outcome rather than "done"? [Acceptance Criteria, Spec §FR-010] (Met: FR-010: ends implemented, awaiting re-review)

## Scenario & Edge Case Coverage
- [x] CHK015 - Are requirements defined for a hash mismatch, an unresolvable proceedings DOI (Zhu et al.) and an inaccurate paraphrase? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: hash mismatch, 10.52202 DOI via OpenAlex/arXiv, inaccurate paraphrase corrected or dropped)
- [x] CHK016 - Is the concurrent-edit risk on `lit/C11.json` (other agents, sibling RP-079..081) addressed with a re-read-before-write requirement? [Coverage, Spec §Edge Cases, plan.md] (Met: Edge Cases (wait for proceed, re-read) and plan.md Constraints (re-read lit/C11.json before every write))
- [x] CHK017 - Is it specified what happens if a candidate's venue claim (HAL as ICLR 2026) cannot be confirmed? [Gap, research.md D3] (Met: checklist-review Clarification and research.md D3: unconfirmed venue keeps version preprint; HAL confirmed via OpenAlex W4415257516)
- [x] CHK018 - Is the cross-reason relevance of Cai et al. (also C11-R2) handled without double placement? [Coverage, Spec §Clarifications] (Met: Clarification 3 (C11-R1 contrary, screening row notes C11-R2) and checklist-review Clarification: placed once at any time, now C11-R2 contrary)

## Non-Functional / Constraints
- [x] CHK019 - Are access constraints (open access only, OpenAlex key as header only, quotes < 15 words) specified? [Non-Functional, Spec §FR-011, plan.md] (Met: FR-011 (quotes, OA only, no paywall bypass, OpenAlex bearer header, no keyless call on 429) and checklist-review Clarification)
- [x] CHK020 - Is the prohibition on git writes and on `.specify/feature.json` edits stated? [Constraint, Spec §FR-009] (Met: FR-009: no git writes, .specify/feature.json untouched)

## Notes
- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline.
