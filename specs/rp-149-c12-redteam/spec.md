# Feature Specification: RP-149 Red team C12 (systematic opposing literature review)

**Feature Branch**: `main` (research ledger feature RP-149; shared checkout, no branch, no git writes)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-149 red team C12: systematic opposing literature review against claim C12 'Budget
reservation and bounded calls can improve operational predictability.' Blind phase from claim text, revised_claim and 4
reason texts plus scope.md; negation per reason; >=8 preregistered queries per reason; log every call; screen >=15
hits/query; verify included works; strongest opposing argument per reason. Unblind phase: audit lit/C12.json, review
files, argument node C12, counterarguments C12 section; verdict per reason and proposed wording. Outputs:
lit/redteam-C12.json, search-log-redteam-C12.jsonl, screening-redteam-C12.csv. No git writes, no other file edits."

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults from the brief (no owner stop).

- Q: Which screened works are included as verified evidence? → A: On-topic works with stance opposes or mixed (plus
  supports only when needed to state the base rate honestly), with open-access full text read; all others are excluded
  with a recorded reason (off-topic, duplicate, no OA full text, weaker than an included work).
- Q: How is stance judged for a work about a mechanism's home field (OS scheduling, distributed systems) rather than
  LLMs? → A: Stance is judged against the reason text, not the field; such works count in the base rate and are marked
  `direct: false`, since direct for budget/provider claims means tested in LLM agents or applications.
- Q: How deep is screening per query? → A: OpenAlex top 20 (two pages of 10); Crossref (X) calls top 15; a work already
  screened under the same reason is recorded once.
- Q (checklist review 2026-12-03): When may Phase 2 begin? → A: Once every reason has a drafted `negation`, `opposing_argument` and verified evidence entries in the scratch draft (`redteam-c12/`). Only then is any Phase 2 input (listed in FR-007 and in `phase2_inputs`) opened.
- Q (checklist review 2026-12-03): How do the preregistered queries cover the required query types? → A: Failure: R1 Q8, R2 Q5, R3 Q3 and Q7, R4 Q1. Limitation: R1 Q7, R2 Q9, R3 Q6. Survey: R1 Q9, R2 Q9, R4 Q1. Neutral, able to return support: R1 Q2, R2 Q4, R3 Q4, R4 Q4 and Q7. No reason has an explicit null-result or replication term. The empirical-study and benchmark queries (R3 Q3, Q5, Q7; R4 Q9) stand in for them, and this is a limitation of the preregistration.
- Q (checklist review 2026-12-03): What happened when OpenAlex refused? → A: The shared key's budget returned HTTP 429 before the first call. No keyless call was made. All 36 preregistered queries ran on Crossref (top 15) and on DataCite restricted to arXiv DOIs (top 15, relevance order): 72 logged calls, 30 hits screened per query, deduplicated once per reason. Identity rests on Crossref/DataCite plus the PDF header, and `openalex` is null. Two supplementary R3 queries were added and logged. All of this is recorded in `deviations` (FR-010), and it replaces the OpenAlex depth rule above for this run.
- Q (checklist review 2026-12-03): How is representativeness weighed? → A: Surveys, benchmarks covering many models or tasks, and empirical studies of many systems outweigh single demonstrations or one-model cases (research.md). The opposing argument leads with the most representative entry and labels single cases as such.
- Q (checklist review 2026-12-03): What does each verdict oblige? → A: `stands`: the reason text is kept, and `must_answer` names what the paper must still show. `narrow`: `proposed_wording` gives the narrower scope. `concede`: `proposed_wording` gives the concession text the reason must carry. `drop`: the reason is removed and the claim wording changed. Every verdict carries `proposed_wording` and `must_answer`.


## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C12.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text`
  (C12-R1..R4).
- `docs/lab/paper/scope.md`.

Claim (original): "Budget reservation and bounded calls can improve operational predictability."
The revised claim already concedes: support is per mechanism in its home field and (for spend caps and stop reasons) in
LLM studies, several of them preprints; no measured predictability gain for LLM music tools.

Reason texts (original / revised, abbreviated):
- **C12-R1**: pre-dispatch accounting limits overspend / LLM call costs are large, heterogeneous and not reliably bounded
  by the model itself, so spend must be accounted and capped by the caller before dispatch.
- **C12-R2**: per-role limits mitigate starvation / per-consumer resource shares insulate consumers from one another's
  overuse.
- **C12-R3**: checkpoints prevent silent duplicate dispatch / after an uncertain failure the caller cannot know whether a
  remote call executed, so recording the request before dispatch and refusing automatic resend prevents silent
  duplicate (billable) execution.
- **C12-R4**: stop reasons expose incomplete results / interrupted or bounded computations return partial results whose
  quality must be reported, and unrecognised termination is a common failure in LLM agent systems.

## Negations (blind, written before any search)

- **N1 (against R1)**: Pre-dispatch accounting cannot reliably limit overspend, because the cost of an LLM call is
  dominated by output and hidden reasoning tokens that cannot be predicted before dispatch; reservation must either
  over-reserve (blocking useful work) or under-reserve (cap breached or output truncated). Hard token caps truncate or
  degrade answers, and models ignore in-prompt budgets, so a cap trades overspend for failure. Better alternatives
  (routing/cascades, caching, compression, adaptive/learned budgets) cut cost with less quality loss. Evidence:
  output-length prediction error studies, overthinking/reasoning-length variance studies, token-budget compliance
  studies, budget-forcing/truncation accuracy curves, cost-aware routing (FrugalGPT-style) results, hidden-token
  billing audits.
- **N2 (against R2)**: Static per-consumer shares do not mitigate starvation; they cause it: fixed partitions waste idle
  capacity (non-work-conserving), starve the consumer whose demand exceeds its share, and still leak interference
  through shared resources; work-conserving fair schedulers, dynamic reallocation and priority/fair queuing outperform
  static quotas. In multi-agent LLM systems fixed per-agent budgets can lower task success compared with adaptive
  allocation. Evidence: static vs dynamic partitioning studies, performance-isolation failures in multi-tenant
  systems, LLM-serving fairness papers, adaptive budget allocation for agents.
- **N3 (against R3)**: Recording before dispatch and refusing automatic resend does not make systems predictable: it
  converts uncertain failures into lost work and manual intervention (at-most-once loses requests); the standard
  alternative is at-least-once retry with idempotency keys/deduplication, giving effectively-once execution without
  refusing resend; retries with backoff improve reliability, and checkpoint/log overhead costs latency; transient API
  errors are common, so refusal lowers completion. Evidence: idempotency and exactly-once processing literature, retry
  studies, LLM API failure/incident studies, checkpointing overhead studies, distributed-system bug studies on
  retry/timeout handling (neutral: could show retries are dangerous too).
- **N4 (against R4)**: Stop reasons do not expose incompleteness reliably: termination signals are coarse (length vs
  stop), models and agents report success when the task is unfinished (false completion, premature termination,
  unfaithful self-report), and surfacing warnings does not ensure users notice or act on them (alert/warning
  fatigue, automation bias). Anytime-algorithm quality reporting needs a calibrated quality measure that LLM outputs
  lack. Evidence: agent failure taxonomies with incidence of premature/unrecognised termination, LLM self-report
  faithfulness and confidence calibration studies, warning/alert-fatigue studies, anytime algorithm quality
  estimation literature.
- **Claim level**: Budgets and bounds make spending predictable only by making task outcome less predictable (more
  truncation, refusals, incomplete work); no study shows a predictability gain from these mechanisms in LLM
  applications, and cost variance of LLM agents comes mainly from task and model behaviour, not from accounting.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex works search (covers arXiv; per-page 10, pages 1-2, so 20 hits screened per query); Crossref works
search for queries marked (X) (rows 15, logged as a separate call; screening deduplicated per reason).

### R1 (pre-dispatch accounting limits overspend)
1. `LLM output length prediction scheduling` (X)
2. `token budget aware LLM reasoning`
3. `overthinking reasoning models excessive tokens`
4. `cost-efficient LLM inference routing cascade`
5. `budget forcing test-time compute truncation accuracy`
6. `LLM API cost estimation hidden reasoning tokens billing`
7. `LLM agent cost budget constraint task success`
8. `cloud cost overrun budget cap failure` (X)
9. `survey efficient reasoning large language models`

### R2 (per-role limits mitigate starvation)
1. `static partitioning versus dynamic resource sharing utilization` (X)
2. `fairness LLM serving multi-tenant scheduling`
3. `performance isolation multi-tenant interference`
4. `dominant resource fairness multi-resource allocation`
5. `quota starvation scheduling fairness evaluation`
6. `rate limiting API quota multi-tenant`
7. `adaptive budget allocation multi-agent LLM`
8. `work-conserving scheduler fair queueing comparison` (X)
9. `resource isolation limitation survey cloud`

### R3 (checkpoints prevent silent duplicate dispatch)
1. `idempotency retries distributed systems` (X)
2. `exactly-once processing semantics`
3. `retry bugs distributed systems empirical study`
4. `at-most-once at-least-once delivery semantics`
5. `LLM API failures reliability empirical study`
6. `write-ahead logging overhead`
7. `timeout bugs cloud systems study`
8. `durable execution workflow LLM agents fault tolerance`
9. `duplicate requests payment idempotency key` (X)

### R4 (stop reasons expose incomplete results)
1. `why do multi-agent LLM systems fail taxonomy` (X)
2. `premature termination LLM agents task completion`
3. `LLM agent false success self-report unfaithful`
4. `anytime algorithms quality of partial results`
5. `alert fatigue warnings ignored` (X)
6. `LLM truncated output max tokens finish reason`
7. `confidence calibration large language models overconfidence`
8. `automation bias reliance incomplete AI output`
9. `agent trajectory failure analysis benchmark`

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C12 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-129 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C12.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote < 15 words, method/result with numbers, direct, music_domain).

**Acceptance Scenarios**:

1. **Given** the preregistered queries, **When** the search runs, **Then** every call is logged with hit counts and the
   top 15+ hits of each query are screened with stance and decision.
2. **Given** an included work, **When** it is verified, **Then** its identity resolves in Crossref/DataCite (and OpenAlex when available),
   its open-access PDF is cached in docs/pdf with sha256, and its locator was read.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead needs per-reason findings on missed contrary works, cherry-picked or overstated links,
directness disputes, base rate, and a verdict with proposed wording.

**Independent Test**: each reason object in `redteam-C12.json` has a filled `audit`, `verdict` in
{stands, narrow, concede, drop}, `proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** lit/C12.json and the review files, **When** the audit compares them to the red-team corpus, **Then** every
   included opposing work is either reported as missed or noted as already answered.
2. **Given** a reason whose opposition is already answered by counted evidence, **When** the verdict is set, **Then**
   the red team may return `stands`, with the remaining obligation stated in `must_answer`.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- An included work has no open-access PDF: it may be listed in screening, but not as verified evidence; report it as
  unverified.
- A hit duplicates one already screened under the same reason: record once per reason.
- Crossref/OpenAlex disagree on metadata: record OpenAlex id and DOI, prefer the version of record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, written before any search call, covering
  failure, limitation, survey and neutral terms; null-result and replication are approximated by empirical-study and
  benchmark queries (see Clarifications).
- **FR-003**: Every search call MUST be appended to `docs/lab/paper/evidence/literature/search-log-redteam-C12.jsonl` as
  `{"ts","rp":"RP-149","reason","source","query","hits","screened"}`.
- **FR-004a**: Inclusion follows the Clarifications rule (on-topic, stance opposes/mixed or needed supports, OA
  full text); every exclude carries a reason.
- **FR-004**: At least the top 15 hits of each query MUST be screened into `screening-redteam-C12.csv` with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`; stance in {opposes,supports,mixed,irrelevant},
  decision in {include,exclude}; every exclude carries a reason.
- **FR-005**: Every included evidence work MUST have identity in Crossref or DataCite (plus OpenAlex when the keyed
  API is available; otherwise `openalex: null` and the refusal recorded in `deviations`), an open-access PDF
  in docs/pdf with sha256, a locator read by the agent, method/sample/result with numbers, a quote under 15 words,
  `direct` (mechanism tested in LLM agents or applications for budget/provider claims) and `music_domain`.
- **FR-006**: Per reason, the output MUST give base-rate counts (screened, opposes, supports, mixed).
- **FR-007**: Phase 2 MUST read lit/C12.json in full, review-round2-*.json, review-round3-C12.json if present,
  argument-nodes/C12.md and the C12 section of counterarguments.md (and may read screening-C12.csv), and report missed contrary works, cherry-picking,
  overstated links, directness disputes, base-rate comment, verdict and proposed wording per reason.
- **FR-008**: Output `redteam-C12.json` MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-009**: The work MUST write only the spec dir, the three redteam lit files and new PDFs in docs/pdf; no git writes;
  OpenAlex key only as bearer header, never printed or logged; no keyless OpenAlex fallback after a 429; no Semantic
  Scholar, no paywall bypass, no LLM/paid API calls.
- **FR-010**: Every deviation from this spec (source substitution, added or dropped queries, changed screening depth)
  MUST be recorded in the `deviations` array of `redteam-C12.json`; added queries are also logged in the search log
  with a note, marked supplementary and not counted as preregistered.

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
- "Direct" follows the paper convention: for budget, provider and agent mechanisms, direct = tested in LLM agents or
  applications; music claims, direct = measured on symbolic music or music generation.
- OpenAlex relevance ranking defines "top hits"; Crossref is a secondary source for selected queries.
- Base rates count each screened work once per reason; irrelevant hits are counted in `screened` only.
- Scratch work lives in the session scratchpad `redteam-c12/`.
