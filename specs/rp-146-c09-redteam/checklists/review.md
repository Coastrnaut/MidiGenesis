# Red-Team Review Checklist: RP-146 Red team C09

**Purpose**: Requirements-quality checks for the C09 red-team spec (blindness, preregistration, screening, verification, audit, output)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion satisfied; it does not mean the work is done. `/speckit-implement` reads checklist state but does not change markers.

## Requirement Completeness

- [x] CHK001 - Are the blind inputs enumerated field by field, so that reading any other C09 field before Phase 2 is identifiable as a violation? [Completeness, Spec §Blind inputs, FR-001] (Met: Spec Blind inputs: claim_text, revised_claim, reasons[].text and reasons[].revised_text of lit/C09.json plus scope.md; FR-001)
- [x] CHK002 - Does every reason have a negation and named evidence types that would establish it? [Completeness, Spec §Blind inputs table] (Met: Blind inputs table: negation and evidence types for R1-R4)
- [x] CHK003 - Are at least 8 queries per reason preregistered, including failure, null-result, replication/limitation, survey and neutral terms? [Completeness, FR-002] (Met: Preregistered queries: 9 per reason with the type mapping line; FR-002)
- [x] CHK004 - Are all output files and their schemas specified, including the CSV header and JSONL fields? [Completeness, FR-003, FR-004, contracts] (Met: contracts/redteam-output.md (CSV header) and data-model.md (SearchCall JSONL fields, EvidenceEntry, ReasonResult); FR-003)
- [x] CHK005 - Are the per-reason audit fields (missed contrary, cherry-picking, overstated, directness, base rate, verdict, wording, must_answer) all required? [Completeness, FR-007] (Met: FR-007 now lists must_answer with the five audit fields, verdict and wording; data-model.md ReasonResult)

## Requirement Clarity

- [x] CHK006 - Is "direct" defined for a storage/versioning claim, distinct from the music-domain flag? [Clarity, Spec §Assumptions] (Met: Assumptions: direct = mechanism measured on real storage, versioning or archive systems; music_domain separate)
- [x] CHK007 - Is stance defined relative to a named text (original vs revised reason)? [Clarity, Spec §Clarifications] (Met: Clarification 2 and Assumptions: original reason text; revised-only support is mixed)
- [x] CHK008 - Is "screened" defined (hits per call vs unique rows per reason)? [Clarity, Spec §Clarifications] (Met: Clarification 1: one CSV row per distinct work per reason; log screened counts hits per call)
- [x] CHK009 - Are the verdict values (stands/narrow/concede/drop) defined with what each requires? [Clarity, FR-007] (Met: checklist-review Clarification defines stands, narrow, concede, drop and what each requires)

## Requirement Consistency

- [x] CHK010 - Is the per-query count (9) consistent between the preregistered list and SC-001? [Consistency, SC-001] (Met: Preregistered queries (9 x 4) and SC-001 (36) agree; 36 queries logged in search-log-redteam-C09.jsonl)
- [x] CHK011 - Is the write-set in FR-008 consistent with the plan's output list and the brief? [Consistency, FR-008, plan §Outputs] (Met: FR-008 and plan Outputs list the same three lit files plus docs/pdf and this spec directory)
- [x] CHK012 - Is the downstream consumer (RP-126) named consistently in spec and contract? [Consistency] (Met: US2 (RP-126 cannot close) and contracts/redteam-output.md Consumers: RP-126)

## Acceptance Criteria Quality

- [x] CHK013 - Can "verified" be checked objectively (identity ids, sha256 recomputation, locator present, quote word count)? [Measurability, SC-003] (Met: SC-003 plus checklist-review Clarification: identity id, recomputed sha256, locator, quote under 15 tokens, CSV include row)
- [x] CHK014 - Is the base rate specified with counts per stance per reason? [Measurability, SC-002] (Met: SC-002 and data-model.md base_rate per reason (screened, opposes, supports, mixed))

## Scenario & Edge Case Coverage

- [x] CHK015 - Is handling of works without OA full text specified? [Edge Case, Spec §Edge Cases] (Met: Edge Cases and Clarification 3: excluded as no OA full text, lead only)
- [x] CHK016 - Is handling of concurrent edits to lit/C09.json during Phase 2 specified? [Edge Case, Spec §Edge Cases] (Met: Edge Cases and Clarification 4: read HEAD and working copy, never write)
- [x] CHK017 - Is handling of queries returning fewer than 15 hits specified? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: screen all and log the shortfall)
- [x] CHK018 - Is it specified how the red team treats a revised claim that already concedes contrary evidence? [Coverage, Spec §Blind inputs note] (Met: Blind inputs note: tests whether the revised wording survives and whether the original overstates; stance rule in Assumptions)

## Non-Functional (security, provenance)

- [x] CHK019 - Are API key handling rules (header only, never logged) stated? [Security, FR-009] (Met: FR-009 (bearer header only, never in a file, URL or log) plus checklist-review Clarification on the 429 rule)
- [x] CHK020 - Are forbidden sources (Semantic Scholar, paywall bypass, LLM APIs) stated? [Compliance, Spec §Assumptions] (Met: Assumptions: no provider spend, no LLM APIs, no Semantic Scholar, no paywall bypass)
- [x] CHK021 - Is the quote length limit stated and measurable? [Compliance, FR-009] (Met: FR-009: fewer than 15 whitespace-separated tokens)

## Dependencies & Assumptions

- [x] CHK022 - Is the assumption that OpenAlex indexes the relevant systems venues (USENIX, ACM) and arXiv documented? [Assumption, research.md] (Met: Assumptions (checklist review): OpenAlex indexes USENIX, ACM and arXiv; research.md D1)
- [x] CHK023 - Is the representativeness rule (surveys/replications weigh more than single cases) captured? [Gap] (Met: FR-010 and checklist-review Clarification: surveys, replications and multi-system studies over single cases (duplicate CHK023 line removed))

## Notes

- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline.
