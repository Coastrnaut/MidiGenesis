# Feature Specification: RP-143 Red team C06 (systematic opposing literature review)

**Feature Branch**: `main` (research ledger feature RP-143; no branch)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-143 Red team C06: systematic opposing literature review against 'Bounded critique and revision can improve specified constraints without necessarily improving aesthetics.' Blind phase from claim and four reason texts only; negation per reason; preregister >=8 queries per reason; log every query; screen top 15+ hits per query; verify included works; build the strongest opposing case per reason. Unblinded phase: audit C06 selection, verdict per reason stands/narrow/concede/drop with proposed wording. Outputs docs/lab/paper/evidence/literature/redteam-C06.json, search-log-redteam-C06.jsonl, screening-redteam-C06.csv."

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C06.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text` (C06-R1..R4).
- `docs/lab/paper/scope.md`.

Claim (original): "Bounded critique and revision can improve specified constraints without necessarily improving aesthetics."
The revised claim already concedes that intrinsic self-critique can degrade correct content, that much of the benefit may
come from a verifier plus resampling (Stechly et al.), and that the aesthetic half is untested.

Reason texts (original / revised, abbreviated):
- **C06-R1**: feedback reveals omissions / specific, preferably checkable feedback reveals omissions a revision step can repair.
- **C06-R2**: local changes preserve accepted content / unrestricted revision damages correct content; edits confined to an identified location fix errors with fewer losses.
- **C06-R3**: stopping rules limit search / most revision benefit arrives in the first one to three rounds, so a small fixed round limit captures most gains and limits cost.
- **C06-R4**: independent checks detect regression / checks independent of the reviser (tests, oracles, tools, a stronger model) catch the regressions intrinsic self-review misses.

## Negations (blind, written before any search)

- **N1 (against R1)**: Feedback does not reliably reveal omissions: LLM critics fail to locate errors (low error-detection
  recall), produce generic or wrong feedback, and revision gains vanish against a resampling or best-of-n baseline at
  equal compute; where feedback is checkable, the gain is attributable to the checker's selection signal, not to the
  revealed omission being repaired. Evidence: null/negative self-correction results, critique-ability benchmarks,
  compute-matched comparisons with sampling, feedback-quality studies showing models ignore or misuse feedback.
- **N2 (against R2)**: Confining changes to a location does not preserve accepted content: localized edits still cause
  regressions elsewhere (ripple effects, interacting constraints), LLMs localize faults poorly so "local" edits hit the
  wrong place, and full regeneration or whole-program repair performs as well or better. Evidence: model-editing
  ripple/side-effect studies, program-repair regression studies (patch overfitting, plausible-but-incorrect patches),
  fault-localization accuracy of LLMs, constraint-interaction results in constrained music generation.
- **N3 (against R3)**: A small fixed round limit does not capture most gains, or gains do not saturate predictably:
  some tasks keep improving with many iterations or scale with sampling, others oscillate or degrade after round 1;
  stopping rules are poorly calibrated (models do not know when they are done), and fixed limits are no better than
  adaptive or budget-matched resampling. Evidence: iteration-count curves, test-time compute scaling studies, studies
  of over-correction/oscillation, self-assessment calibration failures.
- **N4 (against R4)**: Independent checks do not reliably catch regressions: test suites are weak and are overfitted or
  gamed (reward hacking, test manipulation), external LLM judges and stronger models share biases and miss errors,
  oracle-based checks cover only what is specified, so unspecified (e.g. musical) regressions pass. Evidence: test
  adequacy/overfitting in automated repair, specification gaming in LLM agents, LLM-judge reliability failures,
  automatic music metrics that do not track quality.
- **Aesthetic clause (claim level)**: the opposite of "without necessarily improving aesthetics" is either that
  constraint-driven revision also improves quality (so the hedge is empty) or that it measurably harms quality (so it
  should say "may degrade"). Evidence: constrained/controlled music generation studies reporting quality alongside
  constraint accuracy; alignment-tax style trade-offs.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex works search (covers arXiv; per-page 10, pages 1-2, so 20 hits screened per query), Crossref works
search for queries marked (X) (rows 15).

### R1 (feedback reveals omissions)
1. `large language models cannot self-correct reasoning yet` (X)
2. `self-correction large language models survey when does it work`
3. `LLM critique ability benchmark error identification`
4. `self-refine iterative refinement evaluation limitations`
5. `feedback quality large language model revision fails to improve`
6. `self-verification versus sampling compute matched comparison`
7. `natural language feedback code generation repair effectiveness` (X)
8. `LLM feedback music generation revision`
9. `self-critique null result planning large language models`

### R2 (local changes preserve accepted content)
1. `knowledge editing ripple effects side effects language models` (X)
2. `automated program repair patch overfitting regression`
3. `large language model fault localization accuracy`
4. `LLM code editing introduces new bugs regression`
5. `localized edit versus full regeneration large language model`
6. `self-correction changes correct answers to incorrect`
7. `constraint interaction symbolic music generation inpainting` (X)
8. `targeted revision preserve content text editing evaluation`
9. `iterative refinement degrades previously correct output`

### R3 (stopping rules limit search)
1. `number of refinement iterations diminishing returns large language model` (X)
2. `scaling test-time compute sampling versus revision`
3. `iterative self-refinement oscillation over-correction`
4. `LLM know when to stop self-evaluation calibration`
5. `repeated sampling coverage scaling inference`
6. `self-debugging iterations performance curve`
7. `stopping criterion iterative generation language model` (X)
8. `self-repair cost effectiveness code generation`
9. `adaptive computation early stopping reasoning LLM`

### R4 (independent checks detect regression)
1. `test suite overfitting automated program repair weak tests` (X)
2. `reward hacking LLM agents test manipulation`
3. `LLM-as-a-judge reliability errors bias` (X)
4. `external verifier large language model planning soundness`
5. `stronger model feedback weak-to-strong critique`
6. `specification gaming language models`
7. `objective evaluation metrics symbolic music generation validity` (X)
8. `regression testing LLM-generated code detection`
9. `tool-interactive critiquing verification large language models`

### Claim level (aesthetic clause; logged under reason "claim")
1. `controllable symbolic music generation constraint accuracy quality trade-off` (X)
2. `music generation attribute control musical quality evaluation`
3. `constrained decoding output quality degradation language models`
4. `alignment tax capability trade-off fine-tuning constraints`
5. `iterative refinement music composition large language model evaluation`
6. `rule-based music evaluation versus listener judgement`
7. `steerable music generation fidelity controllability`
8. `format constraints degrade LLM performance`

## Clarifications

### Session 2026-12-03

Resolved autonomously with defaults from the red-team brief (no owner stop).

- Q: Which screened works get decision "include"? → A: On-topic works with stance opposes or mixed (and supports works needed to judge representativeness) whose open-access full text can be read for verification; all others are "exclude" with a reason (off-topic, no OA full text, duplicate, not about the mechanism, superseded by a stronger work).
- Q: How many hits count as "top 15+" given the OpenAlex per-page limit of 10? → A: Two OpenAlex pages of 10 (20 hits) per query; Crossref rows 15. Each call (page) is logged; screened count = hits seen.
- Q: What decides a verdict? → A: stands = every verified opposing work is answered by equal-or-stronger direct evidence; narrow = the reason holds only in a stated sub-scope; concede = it holds but must state a named contrary finding; drop = verified opposing evidence outweighs support or support is indirect only.
- Q: How is "strongest" opposing evidence ranked? → A: Surveys, meta-analyses, multi-benchmark and replication studies above single benchmarks; direct above indirect; compute-matched comparisons above unmatched.
- Q: Where do claim-level (aesthetic) queries go in base rates? → A: Logged and counted under a separate key "claim"; base_rate keeps R1..R4 plus "claim".
- Q: Against which wording is stance judged, given the revised texts already concede intrinsic self-correction failures? → A: Stance is judged against the original reason text; the audit then reports separately whether the revised text already concedes the opposing finding (conceded) or still contradicts it (unanswered).
- Q: What makes a work "mixed" rather than "opposes"? → A: mixed = the work reports both a gain and a loss/null for the mechanism (e.g. gains on some tasks, degradation on others, or gains that vanish under compute matching); opposes = its main result is null or negative for the mechanism.

### Checklist review 2026-12-03

Recorded while closing the feature; these resolve wording gaps found by the requirements-quality checklist and state
what was delivered, without changing it.

- Q (checklist review 2026-12-03): How are targeted title or DOI lookups outside the preregistered queries kept from
  inflating base rates? → A: They are allowed only for a known work the preregistered search surfaced under another
  reason or just beyond the top 20 (research.md); each is logged in `search-log-redteam-C06.jsonl` with source
  `openalex-title`, the reason and `screened: 1`, and is named in `redteam-C06.json` `notes`. Each adds at most one
  screened work (4 such lookups against 1,011 screened works in `base_rate`), and no verdict rests on a lookup alone.
- Q (checklist review 2026-12-03): Where do "sample" and "numbers" live in an evidence entry? → A: An entry carries
  `work_key`, `title`, `authors`, `year`, `venue`, `doi`/`arxiv`/`openalex`/`url` (identity), `pdf_path` and
  `cache_sha256` (cache), `locator`, `method` (design and sample size), `finding` (results with numbers), `quote`
  (fewer than 15 whitespace-separated tokens), `direct`, `music_domain`, `bearing` and `limitations`; stance is given
  by `bearing` relative to the reason under which the entry is listed.
- Q (checklist review 2026-12-03): Are abstracts enough? → A: For screening stance, yes (title plus abstract, research.md
  decision 1); for evidence, no: an entry needs the open-access full text read at its locator, otherwise it stays a
  screening row reported as unverified (Edge Cases).
- Q (checklist review 2026-12-03): What if OpenAlex is unavailable or returns HTTP 429? → A: Per the owner rule no
  keyless or anonymous OpenAlex call is made; the remaining searches and identity checks use Crossref, DataCite, the
  arXiv API or Europe PMC, and the deviation is logged in the search log and `notes` (as happened: the OpenAlex search
  budget ran out after the 44 preregistered OpenAlex queries; four free single-work DOI lookups followed). The key is
  read from file at call time and sent only as a bearer header, never printed, logged, written to a file or put in a
  URL.
- Q (checklist review 2026-12-03): How does RP-123 use this output? → A: `contracts/redteam-output.md` makes RP-123 a
  consumer: the RP-058..RP-061 reconcile answers every finding in `lit/C06.json` `redteam_response` (one entry per
  `must_answer` and audit item) and the C06 node uses `strongest_counterargument`; this feature itself writes neither.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C06 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-123 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C06.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote < 15 words, method/result with numbers, direct, music_domain).

**Acceptance Scenarios**:

1. **Given** the preregistered queries, **When** the search runs, **Then** every call is logged with hit counts and at
   least 15 top hits of each query are screened with stance and decision.
2. **Given** an included work, **When** it is verified, **Then** its identity resolves in OpenAlex and Crossref/DataCite,
   its open-access PDF is cached in docs/pdf with sha256, and its locator was read.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead needs per-reason findings on missed contrary works, cherry-picked or overstated links,
directness disputes, base rate, and a verdict with proposed wording.

**Independent Test**: each reason object in `redteam-C06.json` has a filled `audit`, `verdict` in
{stands, narrow, concede, drop}, `proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** lit/C06.json and the review files, **When** the audit compares them to the red-team corpus, **Then** every
   included opposing work is either reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording, including a ruling
on the aesthetic clause.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- An included work has no open-access PDF: it may be listed in screening, but not as verified evidence (pdf_path and
  sha256 required); report it as unverified.
- A hit duplicates one already screened under the same reason: record once per reason.
- Crossref/OpenAlex disagree on metadata: record OpenAlex id and Crossref DOI, prefer the version of record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, including failure, null-result, replication,
  limitation, survey and neutral terms, written before any search call.
- **FR-003**: Every search call MUST be appended to `docs/lab/paper/evidence/literature/search-log-redteam-C06.jsonl` as
  `{"ts","rp":"RP-143","reason","source","query","hits","screened"}`.
- **FR-004**: At least the top 15 hits of each query MUST be screened into `screening-redteam-C06.csv` with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`; stance in {opposes,supports,mixed,irrelevant},
  decision in {include,exclude}; inclusion follows the Clarifications rule and every exclude carries a reason.
- **FR-005**: Every included evidence work MUST have identity in OpenAlex plus Crossref or DataCite, an open-access PDF
  in docs/pdf with sha256, a locator read by the agent, method/sample/result with numbers, a quote under 15 words,
  `direct` and `music_domain`.
- **FR-006**: Per reason (and "claim"), the output MUST give base rate counts (screened, opposes, supports, mixed).
- **FR-007**: Phase 2 MUST read lit/C06.json in full, review-round2-*.json, review-round3-C06.json if present,
  argument-nodes/C06.md and the C06 section of counterarguments.md, and report missed contrary works, cherry-picking,
  overstated links, directness disputes, base-rate comment, verdict and proposed wording per reason.
- **FR-008**: Output `redteam-C06.json` MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-009**: The work MUST write only the spec dir, the three redteam lit files and new PDFs in docs/pdf; no git writes;
  OpenAlex key only as bearer header, never logged, printed, written or put in a URL; on OpenAlex HTTP 429 no keyless
  fallback (Crossref, DataCite, arXiv or Europe PMC instead, deviation logged); no Semantic Scholar, no paywall bypass,
  no LLM/paid API calls; no `.specify/feature.json` edits.

### Key Entities

- **Search call**: reason, source, query, hit count, number screened, timestamp.
- **Screened work**: work_key, title, year, reason, stance, decision, exclusion reason.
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
- **SC-005**: All three output files parse (JSON / JSONL / CSV) and contain no quote of 15 or more
  whitespace-separated tokens.

## Assumptions

- Clarify questions are resolved by the brief's defaults; no stop for owner input.
- "Direct" follows the paper convention: for agent/revision/verification mechanisms, direct = tested in LLM agents or
  applications; for music claims, direct = measured on symbolic music or music generation.
- OpenAlex relevance ranking defines "top hits"; Crossref is a secondary source for selected queries.
- Base rates count each screened work once per reason; irrelevant hits count in `screened` only.
- Scratch work lives in the session scratchpad `redteam-c06/`.
