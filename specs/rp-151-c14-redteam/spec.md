# Feature Specification: RP-151 Red team C14 (systematic opposing literature review)

**Feature Branch**: `main` (research ledger feature RP-151; shared checkout, no branch, no git writes)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-151 red team C14: systematic opposing literature review against claim C14 'Pareto
search can retain distinct tradeoffs better than an unqualified single score.' Blind phase from claim text,
revised_claim and 4 reason texts plus scope.md; negation per reason; >=8 preregistered queries per reason; log every
call; screen >=15 hits/query; verify included works; strongest opposing argument per reason. Unblind phase: audit
lit/C14.json, review files, argument node C14, counterarguments C14 section; verdict per reason and proposed wording.
Outputs: lit/redteam-C14.json, search-log-redteam-C14.jsonl, screening-redteam-C14.csv. No git writes, no other file
edits."

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults from the brief (no owner stop).

- Q: Which screened works are included as verified evidence? → A: On-topic works with stance opposes or mixed (plus
  supports only where needed to state the base rate honestly) with open-access full text read; all others excluded
  with a recorded reason (off-topic, duplicate, no OA full text, weaker than an included work).
- Q: How is stance judged for works on generic multi-objective optimization (not music)? → A: Against the reason text
  as worded: e.g. a study showing dominance loses discrimination at many objectives or decomposition beats dominance is
  `opposes` for R2; a study showing Pareto sets cover the front better than weighted sums is `supports`; works that
  show both are `mixed`. Such works are `direct` for the selection mechanism (tested in multi-objective search) but
  `music_domain=false`.
- Q: How deep is screening per query and what if OpenAlex is exhausted? → A: 20 hits (two pages of 10) per query from
  OpenAlex, or from Crossref when OpenAlex answers 429/budget errors; source recorded per call; duplicates within a
  reason screened once.
- Q: How are the preregistered query types covered per reason? (checklist review 2026-12-03) → A: FR-002's term
  types are required across each reason's query set, not in every reason: every reason has neutral queries and at
  least one failure or limitation query; survey queries exist for R1 and R3 only, and no query uses an explicit
  null-result term (R1 q8 "nonconflicting" and R4 q9 "imputation effect on conclusions" are closest). This is recorded
  as a limitation of the preregistration and was not repaired after the first call.
- Q: What does the search log and source set look like when OpenAlex is refused? (checklist review 2026-12-03) → A:
  OpenAlex answered HTTP 429 (daily budget) all session; no funds were added and no keyless call was made. All 36
  queries ran on Crossref (2 pages of 10) and, as a second, low-recall source, on the DataCite arXiv client (1 page of
  10); 4 post-hoc known-item lookups (DataCite, HAL) are logged and not counted. This deviation is recorded in
  `redteam-C14.json` `search_sources`. Irrelevant (off-topic) hits get stance `irrelevant` and count only in
  `screened`.
- Q: What counts as "unknown values" for R4? → A: objective values that are missing, failed, undefined or uncertain
  for a candidate (e.g. a metric that cannot be computed), and how dominance/ranking treats them.

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C14.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text`
  (C14-R1..R4).
- `docs/lab/paper/scope.md`.

Claim (original): "Pareto search can retain distinct tradeoffs better than an unqualified single score."
The revised claim already concedes: the advantage holds only when objectives genuinely conflict and are few; with many
objectives most candidates become nondominated (it names Allmendinger et al. 2022); other scalarizations (Chebyshev,
epsilon-constraint) reach non-convex points, so "single score" means a weighted sum; and the paper's own X7 found its
five objectives nearly uncorrelated (median |rho| <= 0.22), median 8 of 10 candidates nondominated, and nondominated
candidates outside the composite top three at 0.68 vs 0.70 for random ranking.

Reason texts (original / revised, abbreviated):
- **C14-R1**: objectives can conflict / musically relevant objectives can conflict (constructed harmonization
  objectives; likelihood vs music-theory rewards); the paper's own five objectives conflict only weakly.
- **C14-R2**: nondominated selection retains alternatives / returns a tradeoff set, whereas a weighted sum returns one
  point per weighting and cannot reach non-convex parts of the front (other scalarizations can).
- **C14-R3**: near-duplicate suppression reduces redundancy / one elite per behaviour/feature-space region returns
  diverse alternatives instead of near-copies.
- **C14-R4**: unknown values need explicit treatment (revised: same).

## Negations (blind, written before any search)

- **N1 (against R1)**: In practice the objectives used to evaluate generated music (and generation more widely) are
  mostly redundant or positively correlated, so genuine conflict is the exception; objective-reduction studies show many
  nominal objectives collapse to few; where "conflict" is shown it is on constructed or toy objectives. Evidence:
  objective-reduction / redundancy studies, correlation analyses of quality metrics, multi-attribute reward correlation
  in LLM alignment, music multi-objective studies reporting correlated fitnesses.
- **N2 (against R2)**: Retaining a nondominated set is not better than a well-chosen single score: with more than ~3
  objectives dominance loses selection pressure (most solutions nondominated), decomposition/scalarization methods
  match or beat Pareto-dominance methods, linear scalarization matches specialised multi-objective methods in
  multi-task learning, and returning many alternatives imposes a choice burden on the decision maker. Evidence:
  empirical MOEA comparisons, many-objective scalability studies, "unitary scalarization" results, MORL scalarization
  studies, decision-maker / choice-overload studies.
- **N3 (against R3)**: One-elite-per-niche (MAP-Elites, niching, novelty) does not reliably yield useful diversity: it
  is sensitive to the descriptor choice, collapses in high-dimensional descriptor spaces, wastes evaluations, and can
  be beaten in quality by pure objective search; deduplication of generations can lower quality. Evidence: QD
  benchmarks and surveys reporting failures, descriptor-sensitivity studies, novelty search limitations, music QD
  studies with null diversity gains.
- **N4 (against R4)**: Unknown objective values do not need special treatment: imputation or ignoring missing values
  changes selections little; or explicit treatment (worst-value, interval dominance) itself distorts selection and
  needs its own evidence; noise/uncertainty handling in MOEAs gives mixed results. Evidence: MOO with missing/failed
  evaluations, noisy and uncertain dominance studies, constraint-handling comparisons, missing-data-in-ranking work.
- **Claim level**: If the paper's own objectives barely conflict and dominance barely discriminates (X7), "Pareto
  retains distinct tradeoffs better" is untested for this system and the literature advantage is conditional on
  conditions MidiGenesis does not meet; a single transparent composite plus diversity filter may be the better design.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex works search (per-page 10, pages 1-2, 20 hits screened per query) when available; if OpenAlex
returns HTTP 429 or budget errors, the same query runs on Crossref works search (rows 10, two pages, 20 hits) and the
source is recorded per call. Europe PMC or DataCite may be used for identity, and DataCite as a second search source
when OpenAlex is refused (see Clarifications). No arXiv
API. Queries marked (X) also run on Crossref even when OpenAlex is available.

### R1 (objectives can conflict)
1. `objective conflict analysis many-objective optimization correlation between objectives`
2. `objective reduction redundant objectives multi-objective optimization`
3. `multi-objective music generation conflicting objectives` (X)
4. `music theory reward likelihood tradeoff reinforcement learning music generation`
5. `evolutionary music composition multiple fitness functions comparison`
6. `correlated objectives multi-objective optimization performance`
7. `multi-attribute reward correlation helpfulness harmlessness tradeoff language model`
8. `nonconflicting objectives failure limitation multi-objective evolutionary`
9. `survey multi-objective evolutionary algorithms music`

### R2 (nondominated selection retains alternatives vs weighted sum)
1. `weighted sum versus Pareto dominance comparison multi-objective`
2. `scalarization versus Pareto dominance many-objective performance` (X)
3. `many-objective optimization proportion nondominated solutions selection pressure`
4. `linear scalarization multi-task learning unitary scalarization`
5. `Pareto front decision maker too many alternatives choice`
6. `MOEA/D decomposition versus NSGA-II empirical comparison`
7. `multi-objective reinforcement learning linear scalarization limitations`
8. `Pareto front approximation failure many objectives scalability`
9. `multi-objective alignment language models Pareto front rewards`

### R3 (one elite per region reduces redundancy)
1. `MAP-Elites quality diversity survey`
2. `quality diversity music generation`
3. `quality diversity versus objective search comparison benchmark` (X)
4. `novelty search limitations failure`
5. `niching methods diversity preservation evolutionary algorithms comparison`
6. `behavior descriptor choice quality diversity sensitivity`
7. `deduplication diversity sampling language model generation quality`
8. `MAP-Elites high-dimensional behavior space`
9. `diversity quality tradeoff generative models evaluation`

### R4 (unknown values need explicit treatment)
1. `multi-objective optimization missing objective values`
2. `Pareto dominance uncertain objectives noisy dominance`
3. `missing data evolutionary optimization failed evaluations` (X)
4. `interval dominance uncertainty multi-objective`
5. `ranking with incomplete data missing values robust`
6. `constraint handling infeasible solutions multi-objective comparison`
7. `surrogate optimization crashed simulations hidden constraints`
8. `noise multi-objective evolutionary algorithm performance degradation`
9. `imputation effect on conclusions comparison methods`

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C14 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-131 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C14.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote < 15 words, method/result with numbers, direct, music_domain).

**Acceptance Scenarios**:

1. **Given** the preregistered queries, **When** the search runs, **Then** every call is logged with hit counts and the
   top 15+ hits of each query are screened with stance and decision.
2. **Given** an included work, **When** it is verified, **Then** its identity resolves in OpenAlex (when available) and
   Crossref/DataCite, its open-access PDF is cached in docs/pdf with sha256, and its locator was read.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead needs per-reason findings on missed contrary works, cherry-picked or overstated links,
directness disputes, base rate, and a verdict with proposed wording.

**Independent Test**: each reason object has a filled `audit`, `verdict` in {stands, narrow, concede, drop},
`proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** lit/C14.json and the review files, **When** the audit compares them to the red-team corpus, **Then** every
   included opposing work is either reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- OpenAlex budget exhausted (429): run on Crossref, record `source` per call; never add funds.
- An included work has no open-access PDF: listed in screening but not as verified evidence.
- A hit duplicates one already screened under the same reason: record once per reason.
- Crossref/OpenAlex metadata disagree: record both ids, prefer the version of record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, including failure, null-result, limitation,
  survey and neutral terms, written before any search call.
- **FR-003**: Every search call MUST be appended to `docs/lab/paper/evidence/literature/search-log-redteam-C14.jsonl` as
  `{"ts","rp":"RP-151","reason","source","query","page","hits","screened","note"}`, with `source` in
  openalex|crossref|datacite|europepmc|hal; where data-model.md or the contract list fewer fields or sources, this
  requirement governs.
- **FR-004**: At least the top 15 hits of each query MUST be screened into `screening-redteam-C14.csv` with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`; every exclude carries a reason.
- **FR-005**: Every included evidence work MUST have identity in OpenAlex (if reachable) plus Crossref or DataCite (or
  arXiv id via the abs page), an open-access PDF in docs/pdf with sha256, a locator read by the agent,
  method/sample/result with numbers, a quote under 15 words, `direct` (music claims: measured on symbolic music or
  music generation; optimization/selection mechanism claims: tested in multi-objective search or LLM/generative
  systems) and `music_domain`.
- **FR-006**: Per reason, the output MUST give base-rate counts (screened, opposes, supports, mixed).
- **FR-007**: Phase 2 MUST read lit/C14.json in full, review-round2-*.json, review-round3-C14.json if present,
  argument-nodes/C14.md and the C14 section of counterarguments.md, and report the audit fields per reason.
- **FR-008**: Output `redteam-C14.json` MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-009**: Writes only to the spec dir, the three redteam lit files and new PDFs in docs/pdf; no git writes;
  OpenAlex key only as bearer header, never logged; no Semantic Scholar, no arXiv API, no paywall bypass, no LLM/paid
  API calls.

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
- **SC-003**: Each reason has >= 2 verified opposing or mixed evidence entries with sha256, or an explicit statement in
  its `opposing_argument` that no (or little) opposing evidence was found.
- **SC-004**: Every reason has a verdict from the fixed set and proposed wording; the claim has a verdict and a single
  strongest counterargument.
- **SC-005**: All three output files parse (JSON / JSONL / CSV) and contain no quote of 15 words or more.

## Assumptions

- Documented defaults (brief): clarify questions are resolved by the brief; no stop for owner input.
- Relevance ranking of the source used defines "top hits".
- Base rates count each screened work once per reason; irrelevant hits count in `screened` only.
- Scratch work lives in the session scratchpad `redteam-c14/`.
