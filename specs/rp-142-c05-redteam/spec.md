# Feature Specification: RP-142 Red team C05 (systematic opposing literature review)

**Feature Branch**: `main` (research ledger feature RP-142; no branch)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-142 Red team C05: systematic opposing literature review against 'Executable musical tools can reduce unsupported revision diagnoses.' Blind phase from claim and four reason texts only; negation per reason; preregister >=8 queries per reason; log every query; screen top 15 hits per query; verify included works; build strongest opposing case per reason. Unblinded phase: audit C05 selection, verdict per reason stands/narrow/concede/drop with proposed wording. Outputs docs/lab/paper/evidence/literature/redteam-C05.json, search-log-redteam-C05.jsonl, screening-redteam-C05.csv."

## Clarifications

### Session 2026-12-03

Resolved autonomously with defaults from the red-team brief (no owner stop).

- Q: Which screened works get decision "include"? → A: On-topic works with stance opposes or mixed (and supports works needed to judge representativeness) with open-access full text for verification; all others are "exclude" with a reason (off-topic, no OA full text, duplicate, not about the mechanism).
- Q: Do Crossref runs of the same query count separately toward screening? → A: Yes; each (source, query) call is logged and its top 15 hits screened; a work already screened under the same reason is recorded once.
- Q: What decides a verdict? → A: stands = every verified opposing work is answered by equal-or-stronger direct evidence; narrow = the reason holds only in a stated sub-scope; concede = it holds but must state a named contrary finding; drop = verified opposing evidence outweighs support or support is indirect only.
- Q: How is "strongest" opposing evidence ranked? → A: Surveys, meta-analyses, multi-benchmark and replication studies above single benchmarks; direct above indirect; music-domain above non-music for the music-facing parts of the claim.
- Q (checklist review 2026-12-03): What if OpenAlex is unavailable? → A: The key is sent only as a bearer header and
  never logged; on HTTP 429 no keyless or anonymous OpenAlex call is made, the affected preregistered queries run on
  Crossref (and DataCite) instead, identity is checked on Crossref, DataCite, arXiv or Europe PMC, and the deviation is
  logged in `search-log-redteam-C05.jsonl` and `redteam-C05.json`. Delivered: no 429 occurred (36 OpenAlex and 8
  Crossref calls).
- Q (checklist review 2026-12-03): Where are the red-team findings answered? → A: In `lit/C05.json` `redteam_response`
  (claim-level RTC items and one response per audit item, verdict and must_answer per reason) and in the RP-122 node;
  review rounds 4-5 check the answers (`redteam_response_review`). This feature only produces the findings.

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C05.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text`
  (C05-R1..R4), read from the committed state (HEAD) because another agent is editing the working copy.
- `docs/lab/paper/scope.md`.

Claim (original): "Executable musical tools can reduce unsupported revision diagnoses."

Revised claim (abbreviated): executable tools returning observable facts and validating edits are associated with fewer
hallucinated diagnoses and invalid edits in text and code agents; range/diff-bounded edits beat whole-file rewrites in
two code-repair studies; untested for musical tools; trace-based attribution still unreliable.

Reason texts (original / revised, abbreviated):
- **C05-R1**: inspection provides observable note facts / tool observations ground reasoning in retrieved or computed
  facts, reducing hallucinated claims (shown for search, calculators, interpreters; not for note inspection).
- **C05-R2**: structured patches make edits executable / range- or diff-bounded edit actions can be applied and checked
  mechanically and resolved more tasks than whole-file rewrites in two code-repair studies.
- **C05-R3**: validation rejects invalid proposals (unchanged).
- **C05-R4**: tool traces permit error attribution / action-observation traces allow failures to be classified and
  attributed by inspection; automated step attribution still unreliable.

## Negations (blind, written before any search)

- **N1 (against R1)**: Tool observations do not reliably ground LLM reasoning: models hallucinate tool calls and tool
  results, ignore or override retrieved context when it conflicts with parametric knowledge, are misled by noisy or
  irrelevant observations, and LLMs read symbolic music (note lists, ABC, MIDI-like text) poorly, so a correct note fact
  can still be misread into a wrong diagnosis. Evidence that would establish it: tool-hallucination benchmarks,
  retrieval-augmented hallucination and faithfulness failures, knowledge-conflict studies, noisy-context robustness
  results, symbolic-music comprehension benchmarks with low LLM accuracy, null replications of ReAct-style gains.
- **N2 (against R2)**: Structured, range- or diff-bounded edits are not reliably better: LLMs emit malformed or
  unappliable diffs, edit-format choice has model-dependent and sometimes reversed effects, forcing structured/JSON
  output degrades reasoning, function-calling has high argument error rates, and "applies mechanically" says nothing
  about correctness (plausible-but-wrong patches). Evidence: edit-format comparisons, malformed-patch rates,
  structured-output degradation studies, function-calling benchmarks, symbolic-music editing/infilling results.
- **N3 (against R3)**: Validation catches only the invalidity it encodes: valid-but-wrong proposals pass (test-suite
  overfitting, plausible patches), validator/test oracles are weak, self-repair with execution feedback yields small
  gains at high cost, and constrained decoding can lower quality. Evidence: program-repair overfitting studies,
  self-repair cost-benefit results, weak-oracle analyses, constrained-decoding quality studies, music rule-checking
  limitations.
- **N4 (against R4)**: Traces do not permit reliable attribution: automated failure attribution has low agent- and
  step-level accuracy, reasoning traces are unfaithful to the computation, failure taxonomies have limited annotator
  agreement, and step-level error detectors (process reward models, critics) miss many errors. Evidence: failure
  attribution benchmarks, chain-of-thought faithfulness studies, taxonomy agreement statistics, step-level error
  detection benchmarks, fault-localization accuracy studies.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex works search (covers arXiv), Crossref works search. Each query runs on OpenAlex; queries marked (X)
also run on Crossref. The top 15 hits per query and source are screened.

### R1 (tool observations ground reasoning)
1. `tool hallucination large language model agents benchmark` (X)
2. `retrieval augmented generation hallucination faithfulness to context`
3. `knowledge conflict LLM ignores retrieved context`
4. `ReAct reasoning acting language models hallucination`
5. `large language models symbolic music understanding benchmark` (X)
6. `LLM music theory reasoning ABC notation evaluation`
7. `tool-augmented language models limitations survey`
8. `irrelevant context distracts large language models`
9. `replication tool use LLM evaluation null result`

### R2 (structured, bounded patches)
1. `code editing format diff versus whole file large language model` (X)
2. `LLM generated patches malformed apply failure`
3. `agent-computer interface software engineering language model agents`
4. `search replace edit format large language model code repair`
5. `automated program repair plausible patches overfitting` (X)
6. `structured output format restrictions degrade LLM performance`
7. `function calling errors large language models benchmark`
8. `symbolic music editing infilling language model`
9. `code editing benchmark LLM instruction-following edits`

### R3 (validation rejects invalid proposals)
1. `is self-repair a silver bullet code generation` (X)
2. `test suite overfitting patch correctness assessment`
3. `compiler feedback LLM code repair improvement`
4. `constrained decoding grammar quality degradation language model` (X)
5. `JSON schema validation LLM structured output reliability`
6. `verification feedback loop LLM agents failure`
7. `music rule-based constraint checking generation evaluation`
8. `weak test oracle false positives code generation evaluation`
9. `survey self-correction large language models external feedback`

### R4 (traces permit error attribution)
1. `failure attribution multi-agent LLM which agent when` (X)
2. `chain-of-thought unfaithful explanations language models`
3. `agent trajectory failure taxonomy inter-annotator agreement`
4. `LLM agent observability debugging traces`
5. `root cause analysis LLM agent errors benchmark`
6. `process reward model step-level error detection` (X)
7. `faithfulness of reasoning traces measuring`
8. `fault localization large language model empirical study`
9. `error analysis music generation system diagnosis`

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C05 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-122 must answer real opposition.

**Why this priority**: Without it the claim may rest on cherry-picked sources.

**Independent Test**: `redteam-C05.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote under 15 words, method/result with numbers, direct, music_domain).

**Acceptance Scenarios**:

1. **Given** the preregistered queries, **When** the search runs, **Then** every call is logged with hit counts and the
   top 15 hits of each query are screened with stance and decision.
2. **Given** an included work, **When** it is verified, **Then** its identity resolves in OpenAlex and Crossref or
   DataCite, its open-access PDF is cached in docs/pdf with sha256, and its locator was read.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead needs per-reason findings on missed contrary works, cherry-picked or overstated links,
directness disputes, base rate, and a verdict with proposed wording.

**Independent Test**: each reason object in `redteam-C05.json` has a filled `audit`, a `verdict` in
{stands, narrow, concede, drop}, `proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** lit/C05.json (HEAD and working copy) and the review files, **When** the audit compares them with the
   red-team corpus, **Then** every included opposing work is reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument` and `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- An included work has no open-access PDF: it may stay in screening but not in verified evidence; report it as
  unverified.
- A hit already screened under the same reason: recorded once per reason.
- Crossref and OpenAlex disagree on metadata: record both ids; prefer the version of record.
- lit/C05.json changes during the run: audit both HEAD and the working copy and say which one each finding refers to.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs above until the opposing case is drafted.
- **FR-002**: The spec MUST hold at least 8 preregistered queries per reason, including failure, null-result,
  replication, limitation, survey and neutral terms, written before any search call.
- **FR-003**: Every search call MUST be appended to `docs/lab/paper/evidence/literature/search-log-redteam-C05.jsonl` as
  `{"ts","rp":"RP-142","reason","source","query","hits","screened"}`.
- **FR-004**: At least the top 15 hits of each query MUST be screened into `screening-redteam-C05.csv` with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`; stance in {opposes,supports,mixed,irrelevant},
  decision in {include,exclude}; every exclude carries a reason; inclusion follows the Clarifications rule.
- **FR-005**: Every included evidence work MUST have identity in OpenAlex plus Crossref or DataCite, an open-access PDF
  in docs/pdf with sha256, a locator read by the agent, method/sample/result with numbers, a quote under 15 words,
  `direct` and `music_domain`.
- **FR-006**: Per reason the output MUST give base-rate counts (screened, opposes, supports, mixed).
- **FR-007**: Phase 2 MUST read lit/C05.json in full, review-round2-*.json, review-round3-C05.json if present,
  argument-nodes/C05.md and the C05 section of counterarguments.md, and report missed contrary works, cherry-picking,
  overstated links, directness disputes, base-rate comment, verdict and proposed wording per reason.
- **FR-008**: `redteam-C05.json` MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-009**: The work MUST write only the spec dir, the three red-team lit files and new PDFs in docs/pdf; no git
  writes; never write lit/C05.json; the OpenAlex key only as a bearer header, never logged; no Semantic Scholar, no
  paywall bypass, no LLM or paid API calls.

### Key Entities

- **Search call**: reason, source, query, hit count, number screened, timestamp.
- **Screened work**: work_key, title, year, reason, stance, decision, exclusion reason.
- **Evidence entry**: verified work with identity, cache hash, locator, method, finding, quote, direct, music_domain,
  bearing, limitations.
- **Reason audit**: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict,
  proposed wording, must_answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At least 8 queries per reason preregistered and run (at least 32 logged calls).
- **SC-002**: At least 15 hits screened per query (or all hits when fewer), with stance counts per reason reported.
- **SC-003**: Each reason has at least 2 verified opposing or mixed evidence entries with sha256, or an explicit
  statement that none was found.
- **SC-004**: Every reason has a verdict from the fixed set and proposed wording; the claim has a verdict and one
  strongest counterargument.
- **SC-005**: All three output files parse (JSON, JSONL, CSV) and contain no quote of 15 words or more.

## Assumptions

- Clarify questions are resolved with documented defaults from the brief; no stop for owner input.
- "Direct" follows the paper convention: for tool, agent and validation mechanisms, direct = tested in LLM agents or
  applications; for music claims, direct = measured on symbolic music or music generation.
- OpenAlex relevance ranking defines "top 15"; Crossref is a secondary source for selected queries.
- Base rates count each screened work once per reason; irrelevant hits count only in `screened`.
- Scratch work lives in the session scratchpad `redteam-c05/`.
