# Feature Specification: RP-148 Red team C11 (systematic opposing literature review)

**Feature Branch**: `main` (research ledger feature RP-148; shared checkout, no branch, no git writes)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-148 red team C11: systematic opposing literature review against claim C11 'A provider-neutral layer enables scoped local-versus-remote comparison.' Blind phase from claim text, revised_claim and 4 reason texts plus scope.md; negation per reason; >=8 preregistered queries per reason written into the spec before running; log every call; screen >=15 hits/query; verify included works; strongest opposing argument per reason. Unblind phase: audit lit/C11.json, review files, argument node C11, counterarguments C11 section; verdict per reason (stands/narrow/concede/drop) and proposed wording. Outputs: lit/redteam-C11.json, search-log-redteam-C11.jsonl, screening-redteam-C11.csv. No git writes, no other file edits."

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C11.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text` (C11-R1..R4).
- `docs/lab/paper/scope.md`.

Claim (original): "A provider-neutral layer enables scoped local-versus-remote comparison."
The revised claim already concedes: design rationale, not an empirical finding; no study evaluates such a layer
itself; a single common prompt/format can favour some models (multi-prompt evaluation preferable); one provider's
reported thinking-token counts could not be checked; budgets are guides not caps; token counts are not comparable
across tokenizers; conclusions are scoped to pinned model versions.

Reason texts (original / revised, abbreviated):
- **C11-R1**: common task contracts reduce integration confounds / standardized scenarios, prompts and evaluation code
  remove implementation differences that change scores and rankings; a single fixed format can still bias comparisons.
- **C11-R2**: capability checks prevent unsupported requests / providers and model versions differ in supported
  structured-output features and in behaviour served under a declared model name, so capabilities must be checked per
  provider and pinned version.
- **C11-R3**: cost and latency records expose tradeoffs / per-call cost records expose cost-quality trade-offs; latency
  recorded descriptively only.
- **C11-R4**: failure categories distinguish transport and composition / separating infrastructure/API and
  output-format failures from task failures prevents them being read as model-quality differences.

## Negations (blind, written before any search)

- **N1 (against R1)**: A common task contract does not remove confounds; it substitutes one. LLM scores and rankings
  are highly sensitive to prompt wording, formatting, few-shot order and required output format, so any single fixed
  contract favours some models; evaluation harnesses that claim standardization still disagree with each other and
  are hard to reproduce; benchmark contamination, API non-determinism (even at temperature 0) and leaderboard
  instability dominate residual variance. Evidence: prompt/format sensitivity studies, multi-prompt evaluation papers,
  harness reproducibility reports, LLM non-determinism measurements, benchmark-validity surveys.
- **N2 (against R2)**: Capability checks cannot prevent unsupported requests or behaviour: declared capabilities
  (structured output, JSON schema, tool calling) are honoured only partially, models silently drift or are substituted
  behind a stable name, and constrained decoding itself changes quality. A static check passes requests that then fail
  or degrade. Evidence: JSON-schema/structured-output compliance benchmarks, function-calling benchmarks, model drift
  studies, model-substitution auditing studies, format-restriction performance studies.
- **N3 (against R3)**: Per-call cost and latency records do not expose trade-offs faithfully: token counts differ across
  tokenizers and languages, hidden reasoning tokens are unverifiable, prices change, latency depends on load,
  hardware, quantization and serving engine rather than the model; cost-quality analyses need repeated controlled
  measurement and routers, not logs. Evidence: tokenizer-disparity studies, hidden-token auditing, LLM inference
  benchmarking variability, quantization/serving comparisons, cost-quality routing papers (neutral).
- **N4 (against R4)**: Failure categories do not cleanly separate transport from composition: failures cascade and
  their attribution is unreliable (low agreement, low automated attribution accuracy); format-following is itself a
  model capability, so excluding format failures hides real model differences; retries and fallbacks mask failures.
  Evidence: multi-agent/agent failure taxonomies with agreement statistics, failure-attribution benchmarks, studies
  showing format errors vary by model, API reliability/incident studies.
- **Claim level**: Provider-neutral abstraction layers leak and lowest-common-denominator interfaces hide provider
  features; local-versus-remote comparisons are confounded by quantization, hardware and serving stack, so a common
  layer does not make them "scoped" or fair. Evidence: quantized vs full-precision evaluations, local vs cloud LLM
  comparisons, LLM serving benchmarks, multi-provider evaluation reproducibility.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex works search (covers arXiv; per-page 10, pages 1-2, so 20 hits screened per query), Crossref works
search for queries marked (X) (rows 15, logged as a separate call; screening deduplicated per reason). If OpenAlex is unavailable (HTTP 429), every
query runs on Crossref (rows 20) and DataCite arXiv (page size 10) instead (see Clarifications).

### R1 (common task contracts reduce integration confounds)
1. `large language model sensitivity to prompt formatting evaluation` (X)
2. `multi-prompt evaluation large language models benchmark robustness`
3. `language model evaluation harness reproducibility`
4. `non-determinism large language model outputs temperature zero`
5. `benchmark leaderboard ranking instability language models`
6. `benchmark data contamination evaluation large language models survey` (X)
7. `standardized evaluation holistic language models comparison`
8. `structured output format restriction reasoning performance`
9. `LLM evaluation reproducibility failure replication`

### R2 (capability checks prevent unsupported requests)
1. `JSON schema structured output compliance language models benchmark` (X)
2. `function calling tool use benchmark large language models failures`
3. `ChatGPT behavior change over time model drift`
4. `model substitution LLM API auditing verification`
5. `constrained decoding grammar quality degradation`
6. `LLM API version deprecation reproducibility` (X)
7. `large language model capability evaluation limitations survey`
8. `format following instruction compliance evaluation language models`
9. `API misuse unsupported parameters LLM application bugs`

### R3 (cost and latency records expose tradeoffs)
1. `tokenizer unfairness token count languages cost` (X)
2. `hidden reasoning tokens billing auditing language model`
3. `LLM inference latency benchmarking variability`
4. `cost quality trade-off large language model cascade routing`
5. `quantization effect on large language model performance evaluation` (X)
6. `local versus cloud LLM inference cost latency comparison`
7. `LLM serving throughput latency measurement methodology`
8. `energy consumption inference large language models measurement`
9. `LLM cost estimation inaccuracy null result`

### R4 (failure categories distinguish transport and composition)
1. `why do multi-agent LLM systems fail taxonomy` (X)
2. `failure attribution LLM multi-agent systems automated`
3. `LLM agent error taxonomy analysis`
4. `LLM output parsing errors format failures`
5. `cloud API failures outages empirical study` (X)
6. `inter-annotator agreement failure taxonomy LLM`
7. `error propagation cascading failures LLM agents`
8. `retry fallback robustness LLM applications`
9. `LLM application bugs empirical study`

### Claim level (logged under reason "claim")
1. `open-source versus proprietary large language models comparison evaluation` (X)
2. `on-device local language model deployment evaluation`
3. `LLM abstraction layer multiple providers interoperability`
4. `quantized model comparison fairness evaluation pitfalls`
5. `vendor lock-in large language model providers`
6. `fair comparison large language models confounds`
7. `local LLM music generation comparison`
8. `LLM evaluation methodology pitfalls survey`

## Clarifications

### Session 2026-12-03

Resolved autonomously with defaults from the red-team brief (no owner stop).

- Q: Which screened works get decision "include"? → A: On-topic works with stance opposes or mixed (and supports works needed to judge representativeness) whose open-access full text can be read for verification; all others are "exclude" with a reason (off-topic, no OA full text, duplicate, not about the mechanism, superseded by a stronger work).
- Q: Against which wording is stance judged, given the revised texts already concede format bias, unverifiable token counts and descriptive-only latency? → A: Against the original reason text; the audit then states whether the revised text already concedes the opposing finding (conceded) or still contradicts it (unanswered).
- Q: What decides a verdict? → A: stands = every verified opposing work is answered by equal-or-stronger direct evidence; narrow = the reason holds only in a stated sub-scope; concede = it holds but must state a named contrary finding; drop = verified opposing evidence outweighs support or support is indirect only.
- Q: What counts as "direct" for C11 (a provider/evaluation-infrastructure claim)? → A: Direct = the mechanism (common contract, capability check, cost/latency record, failure category) was tested on LLMs served through APIs or local runtimes; music_domain = true only if measured on music generation.
- Q: Where do claim-level queries go in base rates? → A: Logged and counted under a separate key "claim"; base_rate keeps R1..R4 plus "claim".
- Q (checklist review 2026-12-03): What happens if OpenAlex is unavailable? → A: Per the owner rule, the OpenAlex key is sent only as a bearer header and on HTTP 429 no keyless or anonymous OpenAlex call is made; every preregistered query then runs on Crossref (rows 20, Crossref relevance order) and DataCite arXiv (page size 10), so "top hits" are the first hits in each source's relevance order, at least 15 per query after per-reason deduplication, and identity is checked on Crossref, DataCite, the arXiv API or Europe PMC. Delivered: the authenticated quota returned HTTP 429, the queries ran on Crossref plus DataCite (`redteam-C11.json` `search_note`), but two identity calls used the anonymous OpenAlex tier (search-log lines with source "openalex-doi-filter (anonymous)" and "openalex-title (anonymous)"); they are recorded as a deviation from the rule and are not repeated.
- Q (checklist review 2026-12-03): How are lookups outside the preregistered queries logged? → A: As their own search-log lines with source `datacite-title` or `datacite-doi` (known-item lookups) or reason `verify` (identity checks), never with a preregistered query string, and the `search_note` says which works came from them. The data-model.md `source` and `reason` value lists are extended by these values (and `datacite-arxiv`).
- Q (checklist review 2026-12-03): What is reported when no verified opposing work is found for a reason? → A: SC-003's explicit statement: the reason's `evidence` list is empty and its `audit.base_rate_comment` says that none was found and which queries and sources were screened.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C11 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-128 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C11.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote < 15 words, method/result with numbers, direct, music_domain).

**Acceptance Scenarios**:

1. **Given** the preregistered queries, **When** the search runs, **Then** every call is logged with hit counts and at
   least 15 top hits of each query are screened with stance and decision.
2. **Given** an included work, **When** it is verified, **Then** its identity resolves in OpenAlex and Crossref/DataCite,
   its open-access PDF is cached in docs/pdf with sha256, and its locator was read.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead needs per-reason findings on missed contrary works, cherry-picked or overstated links,
directness disputes, base rate, and a verdict with proposed wording.

**Independent Test**: each reason object in `redteam-C11.json` has a filled `audit`, `verdict` in
{stands, narrow, concede, drop}, `proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** lit/C11.json and the review files, **When** the audit compares them to the red-team corpus, **Then** every
   included opposing work is either reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- An included work has no open-access PDF: it may be screened, but not used as verified evidence; report it as a lead.
- A hit duplicates one already screened under the same reason: record once per reason.
- Crossref/OpenAlex disagree on metadata: record OpenAlex id and Crossref DOI, prefer the version of record.
- An arXiv preprint has no Crossref DOI: resolve identity via DataCite (arXiv DOI 10.48550/arXiv.ID).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, including failure, null-result, replication,
  limitation, survey and neutral terms, written before any search call.
- **FR-003**: Every search call MUST be logged as one JSON line `{ts, rp, reason, source, query, hits, screened}`.
- **FR-004**: At least the top 15 hits of each query MUST be screened and recorded in the screening CSV with stance and
  decision; excluded rows carry an exclusion reason.
- **FR-005**: Every included work MUST be verified (identity in OpenAlex plus Crossref or DataCite, OA PDF cached with
  sha256, locator read, method/sample/result with numbers, quote under 15 words, direct, music_domain).
- **FR-006**: Each reason MUST have an opposing argument that uses only verified evidence and passes "why?/because".
- **FR-007**: Phase 2 MUST audit C11's links and contrary entries per reason and give a verdict and proposed wording.
- **FR-008**: Writes are limited to the spec dir, the three lit/*redteam-C11* files and new PDFs in docs/pdf; no git
  writes; lit/C11.json, argument nodes and the ledger are read-only.
- **FR-009**: The OpenAlex key MUST only be sent as a bearer header and never printed, logged or stored; on HTTP 429
  no keyless or anonymous OpenAlex call is made (see Clarifications).

### Key Entities

- **Search-log line**: ts, rp, reason, source, query, hits, screened.
- **Screening row**: work_key, title, year, reason, stance, decision, exclusion_reason.
- **Evidence entry**: verified work with identity, cache hash, locator, method, finding, quote, direct, music_domain,
  bearing, limitations.
- **Reason audit**: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict,
  proposed wording, must_answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: >= 8 queries per reason preregistered and run (>= 32 queries, plus claim-level queries).
- **SC-002**: >= 15 hits screened per query (or all hits when fewer), with stance counts per reason reported.
- **SC-003**: Each reason has >= 2 verified opposing or mixed evidence entries with sha256, or an explicit statement that
  none was found.
- **SC-004**: Every reason has a verdict from the fixed set and proposed wording; the claim has a verdict and a single
  strongest counterargument.
- **SC-005**: All three output files parse (JSON / JSONL / CSV) and contain no quote of 15 words or more.

## Assumptions

- Clarify questions are resolved by the brief's defaults; no stop for owner input.
- "Direct" follows the paper convention: for agent, tool, provider and budget mechanisms, direct = tested on LLMs served
  through APIs or local runtimes (agents or applications); for music claims, direct = measured on symbolic music or
  music generation.
- Stance is judged against the original reason text; concessions already in the revised text are noted in the audit.
- OpenAlex relevance ranking defines "top hits"; Crossref is a secondary source for selected queries.
- Base rates count each screened work once per reason; irrelevant hits count in `screened` only.
- Scratch work lives in the session scratchpad `redteam-c11/`.
