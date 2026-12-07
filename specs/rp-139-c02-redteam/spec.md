# Feature Specification: RP-139 Red team C02 (opposing literature review)

**Feature Branch**: `rp-139-c02-redteam` (no branch; shared checkout, lead commits)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-139: Red team C02 - systematic opposing literature review against 'Hierarchical musical plans can improve explicit long-form structural control.' Blind phase from claim and four reason texts only, negation per reason, >=8 preregistered queries per reason, logged OpenAlex/Crossref/arXiv-via-OpenAlex search, top-15 screening per query, verified OA full text with sha256 and locators, strongest opposing case per reason; unblinded audit of C02 selection, verdict per reason (stands/narrow/concede/drop) and proposed wording; output docs/lab/paper/evidence/literature/redteam-C02.json."

## Clarifications

### Session 2026-12-03

Resolved by the agent with documented defaults from the red-team brief (no owner questions asked).

- Q: What does each screening stance mean? → A: opposes = evidence that the reason's mechanism fails, is matched by a flat/no-plan/self-check alternative, or is not validly measured; supports = evidence the mechanism helps; mixed = both arms or conditional; irrelevant = off-topic for the reason.
- Q: Which screened works are included? → A: include only on-topic works (any stance except irrelevant) with open-access full text that bear materially on the reason; opposing and mixed works are prioritised for verification, supporting works are counted for the base rate.
- Q: Which sources run the preregistered queries? → A: OpenAlex works search for every query (covers arXiv); Crossref is used for DOI identity checks and DataCite for arXiv DOIs, not as a second screening stream (to keep the top-15 screening count defined per query).

### Checklist review 2026-12-03

- Q: What does each verdict require in the output? → A: stands = no change to the reason, `must_answer` names what the
  paper must still answer; narrow = `proposed_wording` gives the narrower text; concede = the reason keeps its scope
  but `proposed_wording` and `must_answer` state the concession the paper must make; drop = the reason is removed and
  `proposed_wording` explains why. Every verdict carries `proposed_wording` and `must_answer`.
- Q: Do the preregistered queries cover every query type? → A: Every reason has failure or limitation and survey or
  evaluation terms plus neutral topic terms; no reason has a separate "replication" query, and R2-R4 have no explicit
  "null result" query. This is recorded as a limitation of the preregistration; the queries were fixed before any
  search and were not changed afterwards.
- Q: How is supporting evidence reported? → A: Supporting works are counted in `base_rate` and may be included as
  evidence with a "Supports" or "Mixed" bearing; each `base_rate_comment` weighs them against the opposing works.
- Q: How is a quote measured? → A: Fewer than 15 whitespace-separated tokens.

## Blind inputs (Phase 1 reads only these)

- `docs/lab/paper/evidence/literature/C02.json`: fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text` only.
- `docs/lab/paper/scope.md`.

Not read until Phase 2: links, contrary entries, notes, argument_note, screening and search logs of C02, the C02
argument node, counterarguments.md, review files.

Claim C02: "Hierarchical musical plans can improve explicit long-form structural control."

## Negations (Phase 1)

- **NEG-R1** (against "section hierarchy exposes global form"): Explicit section-level hierarchy (form plans, lead
  sheets, structure graphs or labels) does not reliably improve measured or rated long-form structure over flat,
  end-to-end generators; long-context flat models (or larger training corpora) reach comparable structure; gains
  depend on hierarchies copied from real songs; and the structure metrics used are not valid measures of perceived
  form. Evidence that would establish it: null or negative ablations of structure conditioning, flat baselines that
  match hierarchical systems, listening tests with no structure advantage, metric-validity failures, surveys reporting
  long-term structure as unsolved despite hierarchy.
- **NEG-R2** (against "named motifs specify recurrence"): Giving explicit motifs/themes does not make recurrence and
  development controllable: models copy rather than develop, repetition measures conflate copying with structure,
  motif-conditioned systems drift, and automatic pattern/motif detection is unreliable so "measurable" recurrence is
  not valid. Evidence: copying/memorisation studies, failure of theme conditioning ablations, pattern-discovery
  evaluation showing low agreement with annotators.
- **NEG-R3** (against "harmony and meter timelines synchronize boundaries"): Explicit harmonic/metric timelines do
  not produce perceptible boundaries: models given beat/chord/position information still misplace cadences,
  implicit (learned) position suffices, boundary marking is not what listeners use, and phrase-boundary annotation
  has low agreement. Evidence: null position-encoding ablations, listening tests, boundary-annotation reliability
  studies, chord-conditioned melody failures.
- **NEG-R4** (against "plan lint detects omissions"): External validators of LLM plans do not reliably improve plans:
  feedback gains are small or vanish, LLMs fail to use critiques, validators only catch what they encode
  (omissions outside the schema pass), self-correction can match external checking, and planning benchmarks show
  persistent failure even with feedback. Evidence: self-correction null results, verifier-feedback studies with
  limited gains, surveys of feedback-based correction, benchmark failures.

## Preregistered queries (written before any search was run)

Each query runs on OpenAlex works search (includes arXiv-indexed works); Crossref and DataCite are used only for
identity checks (Clarification 3). The top 15 hits per query are screened.

### R1
1. hierarchical music generation long-term structure
2. music transformer long-term structure repetition evaluation
3. structure-aware symbolic music generation ablation
4. long-term structure music generation failure
5. music generation without explicit structure coherence
6. symbolic music generation evaluation survey
7. whole song generation hierarchical cascade
8. music generation structure metrics validity
9. structure conditioning music generation no improvement
10. large language model symbolic music generation structure

### R2
1. motif development music generation
2. theme conditioned music generation
3. motif repetition variation symbolic music generation evaluation
4. music generation memorization copying training data
5. motif conditioning melody generation ablation
6. musical pattern discovery evaluation
7. repetition structure music generation limitation
8. thematic development computational composition survey
9. motif large language model music composition

### R3
1. phrase boundary melody generation cadence
2. chord conditioned melody generation phrase structure
3. beat position encoding music generation ablation
4. melody harmonization phrase boundary evaluation
5. metrical structure music generation failure
6. phrase segmentation symbolic music boundary detection agreement
7. cadence generation neural music model evaluation
8. lead sheet generation chord melody alignment
9. listening test phrase structure generated music

### R4
1. large language model planning external verifier
2. large language models cannot self-correct reasoning
3. LLM plan validation feedback failure
4. verifier feedback LLM planning improvement
5. self-refine iterative refinement feedback
6. large language model planning benchmark limitations
7. LLM-modulo planning
8. critic feedback LLM code repair limitations
9. self-verification large language models survey

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead receives, for each C02 reason, a negation and the strongest opposing argument built only from verified
evidence found by preregistered searches, without having seen the paper's own sources.

**Why this priority**: the owner requires each claim to be tested against the opposite argument, not cherry-picked.

**Independent Test**: redteam-C02.json lists, per reason, the negation, at least one verified evidence item (identity,
sha256 of the cached PDF, locator, quote under 15 words) and an opposing argument.

**Acceptance Scenarios**:

1. **Given** the blind inputs, **When** queries are run, **Then** every query appears in the search log with hit count
   and every screened work appears in the screening CSV with stance and decision.
2. **Given** an included work, **When** it is cited as evidence, **Then** its identity is resolved in OpenAlex and
   Crossref/DataCite and its full text was read at the stated locator.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead gets per reason the missed contrary works, cherry-picked/overstated links, directness
disputes, a base-rate comment, a verdict (stands / narrow / concede / drop) and proposed wording.

**Independent Test**: each reason object has an `audit` block and a verdict from the allowed set.

**Acceptance Scenarios**:

1. **Given** C02.json and its reviews, **When** compared to the red-team corpus, **Then** each missed contrary work
   names a work_key and locator.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead gets a claim verdict, the single strongest counterargument and proposed claim wording for RP-119.

### Edge Cases

- A query returns fewer than 15 hits: screen all, record the count.
- No open-access full text: the work may be screened but is not included as evidence.
- The same work appears under several queries/reasons: one screening row per (work, reason).
- A work cited in the blind inputs' wording (e.g., named systems) is found by search: screen it normally.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST read only the blind inputs listed above before searching.
- **FR-002**: The spec MUST hold at least 8 preregistered queries per reason before any query runs.
- **FR-003**: Every search call MUST be logged as one JSON line `{ts, rp, reason, source, query, hits, screened}`.
- **FR-004**: The top 15 OpenAlex hits (or all if fewer) of each query MUST be screened into the CSV with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`.
- **FR-005**: Included evidence MUST have OpenAlex plus Crossref/DataCite identity, a docs/pdf copy with sha256, a
  locator read by the agent, method/sample/result with numbers, direct flag, music_domain flag and a quote under 15
  words.
- **FR-006**: Each reason MUST get a negation, an opposing argument, an audit block, a verdict and proposed wording.
- **FR-007**: The output JSON MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-008**: The agent MUST NOT write outside its spec dir, the three red-team lit files and new docs/pdf PDFs, and
  MUST NOT perform git writes.
- **FR-009**: No Semantic Scholar, no paywall bypass, no LLM or paid provider calls; the OpenAlex key only in the
  Authorization header, never printed, logged or written to any file.

- **FR-010**: Opposing arguments MUST weigh surveys, meta-analyses and replications above single cases, and MUST state
  how representative each opposing work is (one dramatic case is not a trend).
- **FR-011**: Supporting evidence found by the searches MUST be reported (base-rate counts and, where included,
  evidence items with a supporting or mixed bearing), not only opposing evidence.

### Key Entities

- **Query**: reason, source, text, hit count, screened count.
- **Screened work**: work_key, title, year, reason, stance, decision, exclusion reason.
- **Evidence item**: identity fields, cache path and sha256, locator, method, finding, quote, direct, music_domain,
  bearing, limitations.
- **Reason verdict**: negation, opposing argument, audit, verdict, wording, must_answer.

## Success Criteria *(mandatory)*

- **SC-001**: >=8 queries per reason logged; >=15 screened works per query (or all hits).
- **SC-002**: Base rate (screened/opposes/supports/mixed) reported per reason.
- **SC-003**: Every included evidence item has sha256 matching the cached file and a quote of fewer than 15
  whitespace-separated tokens.
- **SC-004**: All four reasons have a verdict from {stands, narrow, concede, drop} and proposed wording.
- **SC-005**: redteam-C02.json parses and contains every key of the RedTeamReport schema in data-model.md (the brief
  schema).

## Assumptions

- Stance is judged from title/abstract for screening and from full text for included works.
- "Direct" follows the paper convention: for R1-R3, measured on symbolic music or music generation; for R4,
  mechanism tested in LLM agents/applications.
- Crossref is queried by DOI for identity; arXiv items are resolved via OpenAlex and DataCite (arXiv DOIs).
- The lead commits; this feature performs no git writes.
