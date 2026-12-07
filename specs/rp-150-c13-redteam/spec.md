# Feature Specification: RP-150 Red team C13 (systematic opposing literature review)

**Feature Branch**: `main` (research ledger feature RP-150; shared checkout, no branch, no git writes)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-150 red team C13: systematic opposing literature review against claim C13 'Symbolic
metrics are diagnostics rather than universal musical-quality measures.' Blind phase from claim text, revised_claim and
4 reason texts plus scope.md; negation per reason; >=8 preregistered queries per reason; log every call; screen >=15
hits/query; verify included works; strongest opposing argument per reason. Unblind phase: audit lit/C13.json, review
files, argument node C13, counterarguments C13 section; verdict per reason and proposed wording. Outputs:
lit/redteam-C13.json, search-log-redteam-C13.jsonl, screening-redteam-C13.csv. No git writes, no other file edits."

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults from the brief (no owner stop).

- Q: Which screened works are included as verified evidence? → A: On-topic works with stance opposes or mixed (plus
  supports only when needed to state the base rate honestly), with open-access full text read; all others are excluded
  with a recorded reason (off-topic, duplicate, no OA full text, weaker than an included work).
- Q: How is stance judged when a work shows metrics are invalid even for their named construct (side b) rather than
  better than diagnostics (side a)? → A: Against the reason text: a work contradicting "metrics capture selected
  constructs" is `opposes` for R1; a work that only shows metric-human disagreement supports R1/the claim; works
  showing metric-human agreement across systems are `opposes` (side a) for R1 and `mixed` when agreement is partial.
- Q: How deep is screening per query? → A: OpenAlex top 20 (two pages of 10); Crossref (X) calls top 15; a work already
  screened under the same reason is recorded once.
- Q (checklist review 2026-12-03): What does "direct" mean per reason? → A: For R1, R2 and R4, direct = measured on
  symbolic music or music generation (any modality; `music_domain` states which); for R3, direct = optimisation against
  a metric or reward in a music generator (symbolic or audio), otherwise indirect (LLM or text RLHF, robotics, images).
  This replaces the narrower R3 wording in research.md and the "LLMs or generative models" wording first in FR-005, and
  matches the delivered labels.
- Q (checklist review 2026-12-03): Which query types does each reason's list cover? → A: The types are covered across
  the 36 queries, not each type in every reason: failure (R1-4, R1-5, R3-9), null result (R4-9), replication and
  reliability (R4-4, R4-6, R4-8), limitation (R1-9, R2-5, R2-7), survey (R1-6, R1-8, R3-4), and neutral terms (the
  rest); each reason has 9 queries. The preregistered list is not changed after the first search call.
- Q (checklist review 2026-12-03): What does each verdict mean? → A: `stands` = the reason survives with its current
  support; `narrow` = it survives only with the scope the proposed wording states (named metric family, modality,
  pressure level or corpus); `concede` = the opposing evidence is accepted and the claim must say the reason does not
  hold as stated, keeping only the conceded remainder; `drop` = the reason is removed. Every verdict except `stands`
  carries proposed wording.
- Q (checklist review 2026-12-03): How is SC-003 checked? → A: Per reason, count `evidence` entries whose `bearing`
  states opposes or mixed and that carry `cache_sha256`, `pdf_path` and `locator`; if fewer than 2, the reason's
  `audit` must say that no further opposing or mixed work was found (R2 and R4 found 0 opposing works and state it).
- Q (checklist review 2026-12-03): How is the quote limit checked? → A: Every `quote` field in `redteam-C13.json` has
  fewer than 15 whitespace-separated tokens; the JSONL and CSV hold no quotes (titles and queries only).
- Q (checklist review 2026-12-03): How does the audit treat points the revised claim already concedes? → A: Stance is
  judged against the reason text; a work that only supports a point the revised claim already concedes (narrow
  directional agreement) is `mixed`, and the audit reports it as already answered unless it widens the concession
  (as the system-level ranking results did for R1).
- Q (checklist review 2026-12-03): Must the opposing argument weigh representativeness? → A: Yes. Surveys,
  meta-evaluations and multi-system studies weigh more than single cases; each opposing argument says which kind of
  evidence it rests on, and the base rate per reason is reported beside it so a single case is not presented as typical.
- Q (checklist review 2026-12-03): What if OpenAlex is unavailable? → A: As recorded in the source deviation: no keyless
  or anonymous OpenAlex call; the preregistered queries run unchanged on Crossref (rows 20) and DataCite, post-hoc
  queries are labelled in the search log, OpenAlex single-work lookups are used for identity when available, and
  "top hits" are then the relevance order of those sources.

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C13.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text`
  (C13-R1..R4).
- `docs/lab/paper/scope.md`.

Claim (original): "Symbolic metrics are diagnostics rather than universal musical-quality measures."
The revised claim already concedes that some symbolic metric sets agree directionally with listening tests in narrow
settings (it names Jazz Transformer, Sequence Tutor and partial agreement in Yang and Lerch), and defines "diagnostic"
as: each metric covers a selected construct, is interpretable only against a matched genre/corpus reference, and can be
exploited under strong optimization pressure.

Reason texts (original / revised, abbreviated):
- **C13-R1**: metrics capture selected constructs (revised: same).
- **C13-R2**: representation and genre affect distributions / metric distributions differ markedly across genres and
  corpora, so a value is only interpretable against a matched genre/corpus reference; whether encoding alone shifts
  metric values is not established.
- **C13-R3**: optimization can exploit proxies / optimizing hard against a proxy can raise it while lowering the target
  (learned reward models, music-theory rewards without a data term); concerns strong pressure; exploitation is not
  inevitable when selecting from a finite pool.
- **C13-R4**: uncertainty and missingness change interpretation (revised: same).

## Negations (blind, written before any search)

The claim can be attacked from two sides: (a) metrics are better than "diagnostics" (they are, or can be made into,
valid general quality measures), and (b) metrics are worse than "diagnostics" (they do not reliably measure even their
selected construct). Both oppose the reasons as worded; stance is judged against the reason text.

- **N1 (against R1)**: Symbolic or embedding-based metrics do not merely capture selected constructs: well-chosen sets,
  distributional distances (Frechet-style) or learned evaluators correlate strongly with human quality judgements across
  systems, so they function as general quality measures; or, from side (b), named metrics fail construct validity (they
  do not track the construct they name), so "captures a selected construct" overstates them. Evidence: metric-human
  correlation studies, learned music evaluators, Frechet Music Distance validations, meta-evaluations, construct-validity
  failures.
- **N2 (against R2)**: Metric distributions are stable enough across genres and corpora, or can be normalised, that a
  value is interpretable against a generic reference; representation choice does not materially change metric values;
  cross-dataset generalisation of evaluators works. Evidence: cross-genre/cross-dataset evaluation studies, tokenization
  comparison studies reporting metric values, domain-shift robustness of music evaluators.
- **N3 (against R3)**: Optimising against musical metrics or learned rewards improves target quality (human or held-out
  ratings) rather than exploiting proxies; reward hacking is rare or small at practical scales; best-of-n selection with
  a metric improves quality. Evidence: RL fine-tuning of music models with human-rated improvement, RLHF/DPO for music,
  reward-guided decoding, reward-model overoptimization scaling (neutral), Goodhart studies.
- **N4 (against R4)**: Uncertainty and missingness rarely change conclusions: point estimates from standard sample sizes
  are stable, rankings of systems are robust to resampling, confidence intervals seldom overturn results; missing
  values can be imputed without changing interpretation. Evidence: evaluation-reliability/significance studies in MIR
  and generation evaluation, bootstrap ranking stability, sample-size sensitivity of FID/FAD-style metrics (neutral),
  missing-data handling studies.
- **Claim level**: If metrics predict human judgements as well as small listening tests do (or as well as inter-rater
  agreement allows), calling them "diagnostics rather than quality measures" is a distinction without a difference;
  conversely, if they fail validity, calling them "diagnostics" still overstates them.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex works search (covers arXiv; per-page 10, pages 1-2, so 20 hits screened per query); Crossref works
search for queries marked (X) (rows 15, logged as a separate call; screening deduplicated per reason).

**Source deviation (recorded 2026-12-03 15:35 UTC, before any hit was screened):** the first OpenAlex search call
returned HTTP 429 "daily_budget" (key budget exhausted by other sessions; reset at midnight UTC, ~8.4 h). No paid top-up,
no keyless workaround. The same 36 queries (text unchanged) therefore run on Crossref works search (rows 20) for every
query and DataCite DOI search restricted to arXiv (`client-id=arxiv.content`, page size 20) for every query, i.e. 72
calls, >= 15 hits screened per query across the two sources. OpenAlex single-work lookups (0 credits) are still used for
identity verification. Both sources are logged with their own `source` value.

### R1 (metrics capture selected constructs)
1. `objective evaluation symbolic music generation correlation human ratings` (X)
2. `Frechet music distance symbolic evaluation`
3. `learned evaluation metric music generation human preference`
4. `music generation evaluation metrics validity failure`
5. `automatic metrics do not correlate human judgment generation`
6. `survey evaluation of music generation systems`
7. `objective metrics predict listening test results music`
8. `meta-evaluation automatic metrics human judgement natural language generation` (X)
9. `construct validity evaluation metrics machine learning`

### R2 (genre and representation affect distributions)
1. `symbolic music dataset genre statistics comparison` (X)
2. `music tokenization comparison REMI evaluation metrics`
3. `cross-dataset generalization music generation evaluation`
4. `genre differences pitch class histogram rhythm statistics corpus`
5. `domain shift music evaluation metric robustness`
6. `symbolic music representation affects generation quality`
7. `reference set choice Frechet distance bias`
8. `corpus study style differences melodic statistics` (X)
9. `normalization of evaluation metrics across datasets music`

### R3 (optimization can exploit proxies)
1. `reward model overoptimization scaling laws` (X)
2. `reinforcement learning music generation music theory rewards`
3. `RLHF music generation human preference improvement`
4. `reward hacking language models survey`
5. `Goodhart law machine learning metric optimization`
6. `best-of-n sampling reward model overoptimization`
7. `direct preference optimization symbolic music`
8. `reward guided music generation evaluation listening test` (X)
9. `metric gaming benchmark overfitting failure`

### R4 (uncertainty and missingness change interpretation)
1. `statistical significance music information retrieval evaluation` (X)
2. `bootstrap confidence intervals evaluation metrics generative models`
3. `sample size bias Frechet inception distance`
4. `evaluation reliability ranking stability resampling`
5. `missing data imputation effect on conclusions`
6. `uncertainty reporting machine learning evaluation reproducibility`
7. `variance of evaluation results random seeds deep learning`
8. `listening test reliability music generation evaluation` (X)
9. `null results evaluation metrics robustness generation`

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C13 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-130 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C13.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote < 15 words, method/result with numbers, direct, music_domain).

**Acceptance Scenarios**:

1. **Given** the preregistered queries, **When** the search runs, **Then** every call is logged with hit counts and the
   top 15+ hits of each query are screened with stance and decision.
2. **Given** an included work, **When** it is verified, **Then** its identity resolves in OpenAlex and Crossref/DataCite,
   its open-access PDF is cached in docs/pdf with sha256, and its locator was read.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead needs per-reason findings on missed contrary works, cherry-picked or overstated links,
directness disputes, base rate, and a verdict with proposed wording.

**Independent Test**: each reason object in `redteam-C13.json` has a filled `audit`, `verdict` in
{stands, narrow, concede, drop}, `proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** lit/C13.json and the review files, **When** the audit compares them to the red-team corpus, **Then** every
   included opposing work is either reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- An included work has no open-access PDF: it may be listed in screening, but not as verified evidence; report it as
  unverified.
- A hit duplicates one already screened under the same reason: record once per reason.
- Crossref/OpenAlex disagree on metadata: record OpenAlex id and DOI, prefer the version of record.
- A work attacks the claim from side (b) (metric invalid even as diagnostic): stance `mixed` for the claim, `opposes`
  only when it contradicts the reason text as written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, written before any search call; failure,
  null-result, replication, limitation, survey and neutral terms MUST be covered across the reasons (mapping in
  Clarifications).
- **FR-003**: Every search call MUST be appended to `docs/lab/paper/evidence/literature/search-log-redteam-C13.jsonl` as
  `{"ts","rp":"RP-150","reason","source","query","hits","screened"}`.
- **FR-004**: At least the top 15 hits of each query MUST be screened into `screening-redteam-C13.csv` with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`; stance in {opposes,supports,mixed,irrelevant},
  decision in {include,exclude}; every exclude carries a reason.
- **FR-005**: Every included evidence work MUST have identity in OpenAlex plus Crossref or DataCite, an open-access PDF
  in docs/pdf with sha256, a locator read by the agent, method/sample/result with numbers, a quote under 15 words,
  `direct` (R1, R2, R4: measured on symbolic music or music generation; R3: optimisation against a metric or reward in
  a music generator, otherwise indirect; see Clarifications) and `music_domain`.
- **FR-006**: Per reason, the output MUST give base-rate counts (screened, opposes, supports, mixed).
- **FR-007**: Phase 2 MUST read lit/C13.json in full, review-round2-*.json, review-round3-C13.json if present,
  argument-nodes/C13.md and the C13 section of counterarguments.md, and report missed contrary works, cherry-picking,
  overstated links, directness disputes, base-rate comment, verdict and proposed wording per reason.
- **FR-008**: Output `redteam-C13.json` MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-009**: The work MUST write only the spec dir, the three redteam lit files and new PDFs in docs/pdf; no git writes;
  OpenAlex key only as bearer header, never logged; no Semantic Scholar, no paywall bypass, no LLM/paid API calls.

### Key Entities

- **Search call**: reason, source, query, hit count, number screened, timestamp.
- **Screened work**: work_key, title, year, reason, stance, decision, exclusion reason.
- **Evidence entry**: verified work with identity, cache hash, locator, method, finding, quote, direct, music_domain,
  bearing, limitations.
- **Reason audit**: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict,
  proposed wording, must_answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: >= 8 queries per reason preregistered and run (>= 32 logged calls).
- **SC-002**: >= 15 hits screened per query (or all hits when fewer), with stance counts per reason reported.
- **SC-003**: Each reason has >= 2 verified opposing or mixed evidence entries with sha256, or an explicit statement that
  none was found.
- **SC-004**: Every reason has a verdict from the fixed set and proposed wording; the claim has a verdict and a single
  strongest counterargument.
- **SC-005**: All three output files parse (JSON / JSONL / CSV) and contain no quote of 15 words or more.

## Assumptions

- Documented defaults (brief): clarify questions are resolved by the brief; no stop for owner input.
- "Direct" follows the paper convention: music claims, direct = measured on symbolic music or music generation.
- OpenAlex relevance ranking defines "top hits"; Crossref is a secondary source for selected queries. When OpenAlex is
  unavailable (as on 2026-12-03, HTTP 429), the relevance order of Crossref and DataCite defines them (Source deviation).
- Base rates count each screened work once per reason; irrelevant hits are counted in `screened` only.
- Scratch work lives in the session scratchpad `redteam-c13/`.
