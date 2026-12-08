# Feature Specification: RP-141 Red team C04 (systematic opposing literature review)

**Feature Branch**: `main` (research ledger feature RP-141; no branch)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-141 Red team C04: systematic opposing literature review against 'Specialized agents may improve multitrack coordination under matched inference budgets.' Blind phase from claim and four reason texts only; negation per reason; preregister >=8 queries per reason; log every query; screen top 15 hits per query; verify included works; build strongest opposing case per reason. Unblinded phase: audit C04 selection, verdict per reason stands/narrow/concede/drop with proposed wording. Outputs docs/lab/paper/evidence/literature/redteam-C04.json, search-log-redteam-C04.jsonl, screening-redteam-C04.csv."

## Clarifications

### Session 2026-12-03

Resolved autonomously with defaults from the red-team brief (no owner stop).

- Q: Which screened works get decision "include"? → A: Works with stance opposes or mixed (and supports works needed to judge representativeness) that are on-topic and have open-access full text for verification; all others are "exclude" with a reason (off-topic, no OA full text, duplicate, not about the mechanism).
- Q: Do Crossref runs of the same query count separately toward screening? → A: Yes; each (source, query) call is logged and its top 15 hits screened; a work already screened under the same reason is recorded once and noted as duplicate in the log's screened count.
- Q: What decides a verdict? → A: stands = every verified opposing work is answered by equal-or-stronger direct evidence; narrow = the reason holds only in a stated sub-scope; concede = it holds but must state a named contrary finding; drop = verified opposing evidence outweighs support or support is indirect only.
- Q: How is "strongest" opposing evidence ranked? → A: Surveys, meta-analyses, multi-benchmark and replication studies above single benchmarks; direct above indirect; budget-matched comparisons above unmatched.
- Q (checklist review 2026-12-03): Is "include" separate from stance? → A: Yes. Stance (opposes, supports, mixed, irrelevant) is coded from title and abstract against the reason; `include` means "selected for full-text verification as evidence" and requires all of: on-topic for the reason's mechanism, stance opposes or mixed (or supports when needed to judge representativeness), open-access full text, and not weaker than or duplicative of an already included work for the same point. Relevant works failing the last two tests are excluded with that reason (as recorded in `screening-redteam-C04.csv`).
- Q (checklist review 2026-12-03): How is "top 15" ranked per source? → A: OpenAlex by its default relevance score for the search; Crossref by its default `score` order for the query; the first 15 hits (or all, if fewer) are screened.
- Q (checklist review 2026-12-03): How is SC-003 checked from the output alone? → A: Count, per reason in `redteam-C04.json`, the `evidence` entries whose `bearing` is opposes or mixed and that carry `pdf_path` and `cache_sha256`; at least 2, or the reason states that none was found (delivered: R1 9, R2 6, R3 8, R4 3 of 4 entries).
- Q (checklist review 2026-12-03): Are non-preregistered queries allowed? → A: Only as labelled follow-up or citation-chase queries after the preregistered ones are run and screened; they are logged in `search-log-redteam-C04.jsonl`, listed in `followup_queries` and do not count toward the 8 preregistered queries per reason.
- Q (checklist review 2026-12-03): What if OpenAlex returns HTTP 429? → A: Per the owner rule no keyless or anonymous OpenAlex call is made; the preregistered queries run on Crossref and DataCite (with the arXiv API or Europe PMC for identity), and the deviation is logged in the search log and recorded in `redteam-C04.json`. (Not needed in this run: OpenAlex answered with the bearer key.)

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C04.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text` (C04-R1..R4).
- `docs/lab/paper/scope.md`.

Claim (original): "Specialized agents may improve multitrack coordination under matched inference budgets."

Reason texts (original / revised, abbreviated):
- **C04-R1**: roles partition musical subproblems / role prompts partition a task into subproblems a single prompt handles less completely.
- **C04-R2**: shared plans coordinate track decisions / an explicit upstream plan passed to downstream roles improves completion.
- **C04-R3**: independent critics expose inconsistencies / a critic with information the generator lacks can expose errors.
- **C04-R4**: explicit scheduling reveals conflicts / scheduling concurrent work exposes conflicts before integration.

## Negations (blind, written before any search)

- **N1 (against R1)**: Role/persona specialization does not improve task decomposition or coverage once a single agent
  gets the same budget and an equally explicit instruction; persona prompts have null or inconsistent effects; multi-agent
  gains reduce to extra sampling/compute. Evidence that would establish it: budget- or token-matched single-agent
  baselines that tie or win; persona-prompt null results across many models; failure taxonomies showing role
  disobedience/role drift; scaling studies attributing gains to the number of samples rather than roles.
- **N2 (against R2)**: A shared upstream plan does not reliably coordinate downstream workers: LLM-written plans are often
  invalid or ignored; plan/spec mismatches and inter-agent misalignment are a top failure category; errors in the plan
  propagate (cascade) to every downstream role. Evidence: planning-benchmark failures, failure taxonomies, plan-following
  measurements, error-propagation studies, and music systems where a global plan did not yield inter-track coherence.
- **N3 (against R3)**: Separate critics do not reliably expose inconsistencies: LLMs fail to find errors without
  external signals; multi-agent debate does not beat self-consistency at matched compute; LLM judges are biased
  (self-preference, position, verbosity) and agree poorly with ground truth; critics can introduce false positives that
  degrade correct answers. Evidence: null/negative self-correction and debate results, judge-bias measurements,
  verifier failure rates.
- **N4 (against R4)**: Explicit scheduling/declared scopes do not reveal the conflicts that matter (semantic/indirect
  conflicts escape declared scopes), add coordination overhead that cancels parallel speed-up, and LLM agents do not
  follow declared schedules or locks reliably. Evidence: merge-conflict studies showing semantic conflicts undetected by
  textual/declared scope, coordination-overhead measurements, multi-agent coding failures, null results for proactive
  conflict awareness tools.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex works search (covers arXiv), Crossref works search. Each query is run on OpenAlex; queries marked (X)
are also run on Crossref. Top 15 hits per query/source are screened.

### R1 (roles partition subproblems)
1. `multi-agent LLM failure analysis` (X)
2. `why do multi-agent LLM systems fail`
3. `single agent versus multi-agent large language model same compute budget`
4. `persona prompting no effect large language model performance` (X)
5. `role-play prompting large language models evaluation`
6. `more agents sampling voting large language models scaling`
7. `multi-agent music generation large language model composition` (X)
8. `rethinking multi-agent discussion reasoning single agent`
9. `survey large language model based multi-agent systems limitations`

### R2 (shared plans coordinate)
1. `large language models cannot plan` (X)
2. `LLM plan execution failure benchmark`
3. `multi-agent misalignment specification inter-agent communication failure`
4. `error propagation cascading multi-agent LLM`
5. `plan-and-solve prompting evaluation`
6. `hierarchical planning symbolic music generation structure` (X)
7. `multi-track music generation coherence between tracks`
8. `shared plan coordination LLM agents collaboration`
9. `replication LLM planning agents results`

### R3 (critics expose inconsistencies)
1. `large language models cannot self-correct reasoning yet` (X)
2. `multi-agent debate does not improve accuracy self-consistency`
3. `LLM-as-a-judge bias evaluation` (X)
4. `self-preference bias LLM evaluators`
5. `LLM critic error detection benchmark`
6. `verifier false positives LLM reasoning`
7. `self-refine iterative feedback evaluation limitations`
8. `LLM evaluation of music generation reliability`
9. `survey self-correction large language models`

### R4 (explicit scheduling reveals conflicts)
1. `merge conflicts prediction proactive detection` (X)
2. `semantic merge conflicts detection study`
3. `proactive conflict awareness collaborative software development evaluation`
4. `parallel LLM coding agents conflicts`
5. `multi-agent software engineering LLM coordination overhead`
6. `task scheduling multi-agent LLM parallel execution`
7. `coordination cost parallel development empirical study` (X)
8. `workspace awareness conflicts null result`
9. `concurrent collaborative music editing conflicts`

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C04 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-121 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C04.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote < 15 words, method/result with numbers, direct, music_domain).

**Acceptance Scenarios**:

1. **Given** the preregistered queries, **When** the search runs, **Then** every call is logged with hit counts and the
   top 15 hits of each query are screened with stance and decision.
2. **Given** an included work, **When** it is verified, **Then** its identity resolves in OpenAlex and Crossref/DataCite,
   its open-access PDF is cached in docs/pdf with sha256, and its locator was read.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead needs per-reason findings on missed contrary works, cherry-picked or overstated links,
directness disputes, base rate, and a verdict with proposed wording.

**Independent Test**: each reason object in `redteam-C04.json` has a filled `audit`, `verdict` in
{stands, narrow, concede, drop}, `proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** lit/C04.json and the review files, **When** the audit compares them to the red-team corpus, **Then** every
   included opposing work is either reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- An included work has no open-access PDF: it may be listed in screening, but not as verified evidence (pdf_path and
  sha256 required for evidence); report it as unverified.
- A hit is a duplicate of one already screened under the same reason: record once per reason, note duplicate.
- Crossref/OpenAlex disagree on metadata: record OpenAlex id and Crossref DOI, prefer publisher version of record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, including failure, null-result, replication,
  limitation, survey and neutral terms, written before any search call.
- **FR-003**: Every search call MUST be appended to `docs/lab/paper/evidence/literature/search-log-redteam-C04.jsonl` as
  `{"ts","rp":"RP-141","reason","source","query","hits","screened"}`.
- **FR-004a**: Inclusion follows the Clarifications rule (on-topic, stance opposes/mixed or needed supports, OA full text); every exclude carries a reason.
- **FR-004**: At least the top 15 hits of each query MUST be screened into `screening-redteam-C04.csv` with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`; stance in {opposes,supports,mixed,irrelevant},
  decision in {include,exclude}.
- **FR-005**: Every included evidence work MUST have identity in OpenAlex plus Crossref or DataCite, an open-access PDF
  in docs/pdf with sha256, a locator read by the agent, method/sample/result with numbers, a quote under 15 words,
  `direct` (agent mechanism tested in LLM agents; music claims measured on symbolic music) and `music_domain`; the
  quote MUST be fewer than 15 whitespace-separated tokens.
- **FR-006**: Per reason, the output MUST give base rate counts (screened, opposes, supports, mixed).
- **FR-007**: Phase 2 MUST read lit/C04.json in full, review-round2-*.json, review-round3-C04.json if present,
  argument-nodes/C04.md and the C04 section of counterarguments.md, and report missed contrary works, cherry-picking,
  overstated links, directness disputes, base-rate comment, verdict and proposed wording per reason.
- **FR-008**: Output `redteam-C04.json` MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-009**: The work MUST write only the spec dir, the three redteam lit files and new PDFs in docs/pdf; no git writes;
  OpenAlex key only as bearer header, never logged, printed, written to a file or put in a URL; no Semantic Scholar,
  no paywall bypass, no LLM/paid API calls.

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
- **SC-005**: All three output files parse (JSON / JSONL / CSV) and contain no quote of 15 or more
  whitespace-separated tokens.

## Assumptions

- Documented defaults (brief): clarify questions are resolved by the brief; no stop for owner input.
- "Direct" follows the paper convention: for agent/coordination mechanisms, direct = tested in LLM agents; for music
  claims, direct = measured on symbolic music or music generation.
- OpenAlex relevance ranking defines "top 15"; Crossref is a secondary source for selected queries.
- Base rates count each screened work once per reason; irrelevant hits are counted in `screened` only.
- Scratch work lives in the session scratchpad `redteam-c04/`.
