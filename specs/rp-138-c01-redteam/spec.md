# Feature Specification: RP-138 Red team C01 (structured planning vs direct note generation)

**Feature Branch**: none (shared checkout on `main`; no branch, `.specify/feature.json` not persisted)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-138 (specs/rp-138-c01-redteam): Red team C01 - systematic opposing literature review against claim C01 'A structured planning and deterministic compilation pipeline can improve constraint adherence over direct note generation' (R1 explicit attributes, R2 typed constraints expose invalid events, R3 seeded execution isolates compiler variance, R4 localized edits preserve unaffected material). Blind phase, preregistered queries, logged search, screening, verified evidence; unblind audit of C01's selection; verdict per reason; output docs/lab/paper/evidence/literature/redteam-C01.json."

## Clarifications

### Session 2026-12-03

Answers are documented defaults taken from the red-team brief (no owner stop).

- Q: Is stance judged against the original reason text or the revised_text? → A: Against both; a work opposes if it contradicts the original reason or the narrower revised_text, and the bearing field says which.
- Q: How many verified works must be included per reason? → A: At least 2 verified opposing or mixed works per reason when the screened corpus has them; a reason with fewer is reported as such, never padded with unverified works.
- Q: Is a work that appears under two reasons screened twice? → A: Yes, once per reason (stance differs by reason); within one reason only the first occurrence is a row, later repeats are logged in the query's screened count but not duplicated.
- Q: Which hits count toward "top 15" when a source returns non-scholarly records (paratext, errata)? → A: The first 15 records as returned; non-scholarly records are rows marked irrelevant/exclude with reason "not a study".
- Q: (Checklist review) In what order are the "top 15" taken? → A: The source's default relevance ranking for the
  query (OpenAlex `search=` relevance score; Crossref `query.bibliographic` score), first page, no re-sorting.
- Q: (Checklist review) Does the verdict use the same stance basis as screening? → A: Yes for stance; the verdict and
  `proposed_wording` are stated against the reason's current `revised_text` (the text the paper would print), and the
  audit says when an opposing work only defeats the original wording.
- Q: (Checklist review) Which preregistered queries carry the failure, null-result, replication, limitation, survey
  and neutral facets? → A: Failure: R1-3, R1-5, R4-3; null result: R1-9, R2-1; replication/reproducibility: R3-2,
  R3-5, R3-8 (no separate "replication" term was preregistered; reproducibility queries stand in for it, a
  documented limitation of the search); limitation: R1-6, R4-7; survey: R1-6; neutral: the remaining queries.

## Blind inputs (the only C01 material read before Phase 2)

- `docs/lab/paper/evidence/literature/C01.json`: fields `claim_text`, `revised_claim`, and for each reason `text` and `revised_text` only.
- `docs/lab/paper/scope.md`.

Forbidden until Phase 2 (after the blind opposing case is drafted, FR-005): every other field of `C01.json`
(`links`, `contrary`, `argument_note`, `status`, review fields), the `review-*-C01*.json` files,
`claim-evidence-matrix.csv`, `counterarguments.md` and `argument-nodes/C01.md`.

Claim (original): "A structured planning and deterministic compilation pipeline can improve constraint adherence over
direct note generation."

## Negation per reason (blind)

- **C01-R1 (explicit attributes reduce ambiguity / give checkable targets).** Negation: explicit intermediate musical
  attributes do not reliably raise adherence; end-to-end or directly prompted models reach equal or better
  attribute/constraint adherence, attribute-control accuracy of two-stage systems is low or uneven across
  attributes, and two-stage pipelines add error propagation (the plan stage misreads the text). Establishing
  evidence: head-to-head comparisons where text-to-music or direct LLM generation matches or beats an attribute or
  plan layer; reports of low per-attribute control accuracy; plan-then-execute failures in LLM agents; surveys
  noting no consistent benefit.
- **C01-R2 (typed constraints expose invalid events).** Negation: typed/grammar-constrained output does not
  improve the task-relevant outcome: LLMs already emit syntactically valid symbolic music at high rates, so the
  check catches little; parse validity does not imply musical or semantic validity; strict format constraints
  degrade LLM reasoning or content quality. Establishing evidence: format-restriction studies with null or
  negative effects, grammar-constrained decoding distortion results, high baseline validity rates for direct
  ABC/MIDI-like LLM output, studies where valid-but-wrong output dominates.
- **C01-R3 (seeded execution isolates compiler variance).** Negation: determinism of the downstream compiler does
  not make the pipeline reproducible or isolate variance, because LLM-side nondeterminism dominates (even at
  temperature 0), and determinism trades off diversity; reproducibility of LLM pipelines fails in practice.
  Establishing evidence: measured run-to-run LLM output variance at temperature 0, reproducibility failure
  studies, evidence that variance attribution in multi-stage pipelines is not separable.
- **C01-R4 (localized edits preserve unaffected material).** Negation: region-scoped regeneration or editing
  damages coherence at boundaries or with the rest of the piece, and LLM editors change material outside the
  requested span (over-editing); infilling quality is below full generation. Establishing evidence: music
  infilling evaluations showing boundary discontinuity or low coherence, LLM code/text editing studies measuring
  unintended changes, surveys listing these limitations.

## Preregistered queries (written before any query is run)

Sources: OpenAlex works search (covers arXiv via OpenAlex) for every query; Crossref works search for the first two
queries of each reason as a cross-check. Top 15 hits per query are screened.

### R1
1. `two-stage text-to-music generation attribute control accuracy`
2. `end-to-end text-to-symbolic music generation outperforms`
3. `large language model symbolic music generation evaluation failure`
4. `MuseCoco attribute-conditioned symbolic music generation`
5. `plan-and-execute LLM agent planning failure error propagation`
6. `controllable music generation survey limitations`
7. `LLM ABC notation music generation constraint following`
8. `text-controlled symbolic music generation benchmark`
9. `intermediate representation does not improve large language model performance`

### R2
1. `format restrictions degrade large language model performance`
2. `grammar-constrained decoding large language models`
3. `structured output JSON large language model reasoning quality`
4. `constrained decoding distorts distribution language model`
5. `large language model ABC notation syntactic validity`
6. `LLM generated code syntax errors versus semantic errors`
7. `symbolic music generation language model invalid tokens`
8. `domain-specific language LLM code generation validity`
9. `type-constrained code generation language models`

### R3
1. `nondeterminism large language models temperature zero`
2. `reproducibility of large language model outputs`
3. `LLM output variance repeated runs evaluation`
4. `non-determinism ChatGPT code generation`
5. `reproducibility crisis machine learning music generation`
6. `deterministic seed random generation diversity trade-off`
7. `random seed variance deep learning results`
8. `reproducible music generation evaluation`

### R4
1. `music infilling model evaluation`
2. `symbolic music inpainting`
3. `LLM over-editing code editing unintended changes`
4. `music infilling coherence boundary`
5. `local editing language model preserves context`
6. `interactive music generation editing user control`
7. `text infilling language models limitations`
8. `controllable music variation generation preserving structure`

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper owner gets, for each of R1..R4, the strongest opposing argument built only from verified literature
found by a search the red team preregistered before seeing C01's sources.

**Why this priority**: the owner requires every claim to be tested against the opposite argument rather than
cherry-picked support.

**Independent Test**: `redteam-C01.json` holds a negation, an opposing argument and verified evidence entries
(identity, sha256, locator, quote under 15 words, direct flag, music_domain) for each reason.

**Acceptance Scenarios**:

1. **Given** the blind inputs only, **When** the queries are run, **Then** each query is logged with hit count and
   each screened work appears in the screening CSV with stance and decision.
2. **Given** an included work, **When** it is checked, **Then** its identity is resolved in OpenAlex and
   Crossref/DataCite, its open-access PDF is cached in `docs/pdf/` with sha256, and the locator was read.

### User Story 2 - Audit of C01's selection (Priority: P1)

After the blind phase, the red team reads C01 in full and reports missed contrary works, cherry-picked or
overstated links, directness disputes and base-rate plausibility per reason, with a verdict and proposed wording.

**Independent Test**: each reason entry in `redteam-C01.json` has a populated `audit`, a verdict from
stands/narrow/concede/drop, `proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** the red-team corpus, **When** compared with C01 links and contrary entries, **Then** every red-team
   included work is classified as already cited, missed, or screened out by C01.

### User Story 3 - Base rate (Priority: P2)

The owner sees per reason how many screened works support, oppose, are mixed or irrelevant.

**Independent Test**: `base_rate` totals equal the screening CSV counts per reason.

### Edge Cases

- A query returns fewer than 15 hits: screen all, log actual count.
- No open-access full text: the work may be screened but not included as verified evidence (it can be listed as
  unverified in the audit).
- Duplicate works across queries: screened once per reason; the first occurrence is the screening row (see Clarifications).
- Fewer than 2 verified opposing works for a reason: report the shortfall in the audit and base-rate comment.
- Crossref/DataCite lacks the work (arXiv-only): DataCite arXiv DOI (10.48550/arXiv.ID) is used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The negation and the preregistered queries (>=8 per reason) MUST be recorded in this spec before any
  query runs. Evidence of preregistration: every `query` string in the search log equals a query listed here
  verbatim (no unlisted query), and the query section of this spec is unchanged since it was first written.
- **FR-002**: Every search call MUST be logged as one JSON line `{ts, rp, reason, source, query, hits, screened}` in
  `docs/lab/paper/evidence/literature/search-log-redteam-C01.jsonl`.
- **FR-003**: The top 15 hits of every query MUST be screened and recorded in
  `docs/lab/paper/evidence/literature/screening-redteam-C01.csv` with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`. Works whose stance is `supports` keep their row
  (they are counted in `base_rate`, never discarded), so the base rate is two-sided.
- **FR-004**: Every included work MUST carry identity (OpenAlex plus Crossref or DataCite), a cached open-access PDF
  sha256, a locator read by the red team, method/sample/result with numbers, quote under 15 words, direct flag per
  the paper's convention and `music_domain`.
- **FR-005**: Phase 2 MUST NOT start before the blind opposing case per reason is drafted.
- **FR-006**: The audit MUST report per reason missed contrary works, cherry-picking, overstated links,
  directness disputes, base-rate comment, verdict, proposed wording and must-answer text, plus a claim verdict,
  strongest counterargument and proposed claim wording. Rebuttal strength (how well C01's current note answers the
  opposing case) is expressed through the verdict and `must_answer`, not a separate field. Verdicts: `stands` = the
  reason survives as worded; `narrow` = it holds only in the narrower scope given in `proposed_wording`; `concede` =
  the opposing case holds and the reason is reframed around an explicit concession in `proposed_wording`; `drop` =
  the reason should be removed (`proposed_wording` says what, if anything, replaces it). Every verdict carries
  `proposed_wording` and `must_answer`.
- **FR-007**: The red team MUST write only its spec directory, the three red-team lit files and new PDFs in
  `docs/pdf/`; no git writes; the OpenAlex key only in the Authorization header, never printed, logged or written
  to any file.
- **FR-008**: Opposing arguments MUST weigh representativeness: surveys, meta-analyses and replications weigh more than a single dramatic case, and a single case is never presented as a trend.
- **FR-009**: Every finding MUST be phrased so that RP-118 (C01 argument feature) can answer it (rebut with evidence, narrow, concede or drop); each reason carries a `must_answer` text.

### Key Entities

- **Query log entry**: one search call with reason, source, query, hits, screened count.
- **Screening row**: one work judged for one reason with stance and decision.
- **Evidence entry**: a verified included work with bearing on a reason.
- **Reason audit**: verdict and findings for one reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: >=8 logged queries per reason (>=32 total), each with recorded hit count.
- **SC-002**: >=15 screened works per query (or all hits if fewer), all present in the screening CSV.
- **SC-003**: 100% of included evidence entries have sha256, locator and quote under 15 words.
- **SC-004**: All four reasons have a verdict and proposed wording; `redteam-C01.json` parses.

## Assumptions

- Stance of a screened work is judged relative to the reason (supports = evidence for the reason, opposes =
  evidence for the negation, mixed = reports results for both within the reason's scope, for example gains on some
  attributes and losses on others, irrelevant = does not test the reason's mechanism), from title/abstract at
  screening and from full text for included works.
- Directness convention: R1, R2 (music output validity) and R4 count as direct only when measured on symbolic music
  or music generation; R2 format-restriction and R3 LLM-variance mechanisms count as direct when tested in LLM
  applications, per the paper's agent/tool convention.
- Searches are free scholarly APIs only (OpenAlex with bearer key, Crossref, DataCite, arXiv PDF); no Semantic
  Scholar, no paywall bypass, no LLM APIs.
- Clarify questions are resolved by documented defaults from the brief; no owner stop.
