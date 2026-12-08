# Feature Specification: RP-152 Red team C15 (opposing literature review)

**Feature Branch**: `rp-152-c15-redteam` (no branch; shared checkout, lead commits)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-152 red team C15. Systematic opposing literature review against claim C15 'Explicit harmonic context and motifs can improve defined melody-structure measures.' Blind phase from claim and four reason texts only, negation per reason, >=8 preregistered queries per reason incl failure/null/replication/limitation/survey/neutral terms, logged search (OpenAlex, Crossref/DataCite/Europe PMC fallback), screen top 15+ hits per query, verified opposing evidence with sha256 and locators, then unblinded audit of lit/C15.json selection with verdict per reason and proposed wording. Outputs lit/redteam-C15.json, lit/search-log-redteam-C15.jsonl, lit/screening-redteam-C15.csv."

## Clarifications

### Session 2026-12-03

Resolved by the agent with documented defaults from the red-team brief (no owner questions asked).

- Q: What does each screening stance mean? → A: opposes = evidence that the reason's mechanism fails, is matched by
  an implicit/unconditioned alternative, or that its measure is not valid; supports = evidence the mechanism helps or
  the measure is valid; mixed = both arms, conditional or trade-off results; irrelevant = off-topic for the reason.
- Q: Which screened works are included as evidence? → A: on-topic works (not irrelevant) with open-access full text
  that bear materially on the reason; opposing and mixed works are prioritised for verification, supporting works are
  counted for the base rate only.
- Q: How many hits per query are screened and how is paging done? → A: request at most 10 per page and fetch two
  pages (20 hits), screening at least the top 15; the log records hits (total count) and screened (number screened).
- Q: What happens if OpenAlex refuses (budget exhausted)? → A: never add funds; rerun the same query on Crossref
  (Europe PMC for perception queries) and log that source; Crossref/DataCite also serve DOI identity checks.
- Q: (Closing checklist pass) What does each verdict require? → A: stands = no verified opposing evidence defeats the
  reason; proposed_wording may equal the current text. narrow = verified evidence defeats part of the scope;
  proposed_wording restricts the scope and must_answer names the evidence. concede = the opposing case holds for the
  reason's main inference; proposed_wording states the concession and the reason keeps only what survives. drop = the
  reason cannot be supported; proposed_wording is empty and must_answer says why. Every verdict cites at least one
  evidence item or the base-rate comment.
- Q: (Closing checklist pass) Is OpenAlex identity required when OpenAlex refuses every call? → A: No. Identity uses
  OpenAlex where available, else Crossref or DataCite alone; the `openalex` field is null and `search_conditions`
  records the refusal (HTTP 429, no funds added).
- Q: (Closing checklist pass) How do base-rate counts relate to the CSV? → A: `base_rate` counts the preregistered
  stream and `base_rate_supplementary` the supplementary stream; per reason their sum equals the CSV counts. A work
  appears once per (work, reason) in the CSV, so it is counted once, in the stream that first screened it.
- Q: (Closing checklist pass) Does the red team report supporting evidence? → A: Yes, as counts in the base rate
  (SC-002) and in the audit's base_rate_comment; supporting works are not verified as evidence items.

## Blind inputs (Phase 1 reads only these)

- `docs/lab/paper/evidence/literature/C15.json` (committed HEAD state): fields `claim_text`, `revised_claim`, and each reason's
  `text` / `revised_text` only.
- `docs/lab/paper/scope.md`.

Not read until Phase 2: links, contrary entries, notes, argument_note, counterargument, closest_work, gaps,
wording_log, screening and search logs of C15, the C15 argument node, counterarguments.md, review files.

Claim C15: "Explicit harmonic context and motifs can improve defined melody-structure measures." The revised claim
narrows this to: such plans make the measures (chord-tone and consonance ratios, theme recurrence, repetition
structure, registral separation, part crossing) controllable and checkable, without implying better music.

Reasons (blind wording):
- R1: Because chord context defines measurable pitch relations.
- R2: Because explicit motif/theme conditioning and development operations produce recurrence of thematic material
  that can be measured (theme consistency, form-control accuracy, transformed-pattern occurrences).
- R3: Because repetition/variation structure at phrase and section level is a measurable property that unconstrained
  generators tend to lack; whether explicit structure supplies it must be measured on the realised output.
- R4: Because explicit per-part pitch ranges are an enforceable constraint, and pitch separation and part crossing
  between parts are score-computable quantities that perceived segregation of parts depends on.

## Negations (Phase 1)

- **NEG-R1** (against "chord context defines measurable pitch relations"): The pitch relations that chord context
  "defines" are not well defined or not valid: chord labels are ambiguous and annotators disagree, so chord-tone and
  consonance ratios depend on a contested labelling; real melodies use many non-chord tones, so a higher chord-tone
  ratio is not a structure gain and can signal blandness; harmony-melody consistency metrics correlate weakly or not
  at all with listener judgements; and chord-conditioned melody generators show null, small or trade-off results
  against unconditioned or implicitly conditioned baselines. Evidence that would establish it: chord-annotation
  agreement studies, non-chord-tone corpus statistics, metric-validity studies of objective symbolic metrics,
  ablations where chord conditioning does not improve or worsens measured or rated quality.
- **NEG-R2** (against "explicit motif/theme conditioning produces measurable recurrence"): Explicit theme/motif
  conditioning does not reliably produce controlled recurrence: models copy the prompt literally (recurrence without
  development) or drift away from it; recurrence measures conflate copying, memorisation and structure; automatic
  pattern/motif discovery agrees poorly with human annotations, so "measured recurrence" lacks validity; and
  end-to-end models without explicit themes reach comparable repetition. Evidence: theme-conditioning failures or
  nulls, copying/memorisation studies, pattern-discovery evaluations (MIREX-style) with low precision/recall,
  melodic similarity measures with weak perceptual validity.
- **NEG-R3** (against "repetition/variation structure is measurable and unconstrained generators lack it"):
  Unconstrained generators do produce repetition (often too much: degenerate loops), so the deficit claim is
  wrong or ill-posed; structure tokens and form conditioning do not guarantee realised structure; repetition
  measures (self-similarity, compression) do not capture perceived form; structure annotation itself has low
  inter-annotator agreement. Evidence: repetition-degeneration studies, structure-conditioning ablations with null
  effects, form-annotation agreement studies, listening studies where repetition metrics did not predict ratings.
- **NEG-R4** (against "per-part pitch ranges are enforceable; separation and crossing are score-computable and
  perception depends on them"): Range bounds do not prevent collisions (overlap and unison clashes happen inside
  ranges); perceived part segregation depends on timbre, timing, loudness and spatial cues more than on pitch
  separation, so score-computed separation is a weak proxy; voice-leading rules such as avoiding crossings have
  mixed perceptual support; voice/stream separation algorithms disagree with human annotation, so "part" itself is
  not cleanly computable in polyphonic textures. Evidence: auditory scene analysis studies of timbre vs pitch cues,
  empirical tests of voice-leading rules, voice-separation evaluations, multitrack generation papers reporting
  collision or range failures despite constraints.

## Preregistered queries (written before any search was run)

Each query runs on OpenAlex works search (covers arXiv-indexed works); if OpenAlex is unavailable (budget exhausted),
the same query runs on Crossref (and Europe PMC for perception queries), with the source recorded per log line. The
top 15 hits per query are screened.

### R1
1. chord conditioned melody generation evaluation
2. chord tone ratio melody generation metric
3. melody harmony consistency metric listening test correlation
4. chord recognition annotation agreement subjectivity
5. objective metrics symbolic music generation validity
6. non-chord tones melody corpus analysis
7. chord conditioning melody generation no improvement
8. harmonic context melody generation ablation
9. symbolic music generation evaluation survey
10. tonal tension harmony melody model

### R2
1. motif conditioned music generation
2. theme conditioned melody generation transformer
3. music generation copying training data plagiarism
4. musical pattern discovery algorithm evaluation annotation
5. motif variation development generation failure
6. repetition generated music evaluation
7. motif extraction symbolic music reliability
8. thematic development computational composition survey
9. melodic similarity measure perception validity

### R3
1. repetition structure music generation evaluation
2. self-similarity matrix generated music structure
3. structure tokens music transformer form
4. long-term structure symbolic music generation limitation
5. neural music generation repetition degeneration
6. music structure analysis annotator agreement
7. form conditioning music generation ablation
8. repetition variation perception music listeners
9. unconditional music generation structure evaluation

### R4
1. voice crossing voice leading constraint generation
2. auditory stream segregation pitch separation timbre
3. pitch range constraint music generation
4. voice separation symbolic music evaluation
5. multitrack music generation instrument range
6. voice leading rules perception empirical
7. polyphonic music generation constraint violation
8. orchestration register masking
9. voice crossing perception counterpoint

### Amendment 2026-12-03 (still blind): source degradation and supplementary queries

OpenAlex refused every call (daily budget exhausted, HTTP 429 `daily_budget`); no funds were added. All 37
preregistered queries therefore ran on Crossref (plus Europe PMC for R4 queries 2, 6, 8, 9) and, as a second stream,
on DataCite (arXiv and Zenodo DOIs, which cover arXiv and ISMIR papers). Crossref relevance ranking for free-text
queries is poor (many off-topic hits), so the preregistered base rate is dominated by irrelevant rows. To reduce the
risk that the opposing case is weak only because the search engine is weak, the following supplementary queries were
written before they were run. They are partly known-item searches from the reviewer's prior knowledge (a declared
bias); their rows are screened and logged like the others but reported as a separate base rate.

- R1-S: evaluation of generative models in music objective metrics; comprehensive survey evaluation methodologies
  AI-generated music; objective evaluation metrics subjective listening symbolic music correlation; melody
  harmonization evaluation human study chord; chord label ambiguity harmonic analysis disagreement
- R2-S: theme transformer theme conditioned symbolic music; motif development large language model music
  composition; discovery of repeated themes and sections evaluation; memorization symbolic music generative model
  training data
- R3-S: what is missing in deep music generation repetition structure; self-repetition music generation adversarial;
  music transformer relative attention long-term structure; music structure boundary annotation listeners agreement
- R4-S: Bach chorale generation voice crossing evaluation; high voice superiority polyphonic music; timbre melodic
  stream segregation instruments; neural chorale harmonization voice leading constraints

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead receives, for each C15 reason, a negation and the strongest opposing argument built only from verified
evidence found by preregistered searches, without having seen the paper's own sources.

**Why this priority**: the owner requires each claim to be tested against the opposite argument, not cherry-picked.

**Independent Test**: redteam-C15.json lists, per reason, the negation, at least one verified evidence item (identity,
sha256 of the cached PDF, locator, quote under 15 words) and an opposing argument.

**Acceptance Scenarios**:

1. **Given** the blind inputs, **When** queries are run, **Then** every query appears in the search log with hit count
   and every screened work appears in the screening CSV with stance and decision.
2. **Given** an included work, **When** it is cited as evidence, **Then** its identity is resolved in Crossref/DataCite
   (and OpenAlex where available) and its full text was read at the stated locator.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead gets per reason the missed contrary works, cherry-picked/overstated links, directness
disputes, a base-rate comment, a verdict (stands / narrow / concede / drop) and proposed wording.

**Independent Test**: each reason object has an `audit` block and a verdict from the allowed set.

**Acceptance Scenarios**:

1. **Given** C15.json (committed and working copy) and its reviews, **When** compared to the red-team corpus, **Then**
   each missed contrary work names a work_key and locator.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead gets a claim verdict, the single strongest counterargument and proposed claim wording for RP-132.

### Edge Cases

- A query returns fewer than 15 hits: screen all, record the count.
- OpenAlex budget exhausted: rerun the query on Crossref/Europe PMC and log the source; never add funds.
- No open-access full text: the work may be screened but is not included as evidence.
- The same work appears under several queries/reasons: one screening row per (work, reason).
- Another agent edits lit/C15.json concurrently: read HEAD and working copy, never write it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST read only the blind inputs listed above before searching.
- **FR-002**: The spec MUST hold at least 8 preregistered queries per reason before any query runs.
- **FR-003**: Every search call MUST be logged as one JSON line `{ts, rp, reason, source, query, hits, screened}`.
- **FR-004**: The top 15 hits (or all if fewer; fetched at most 10 per page) of each query MUST be screened into the CSV with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`.
- **FR-005**: Included evidence MUST have Crossref/DataCite identity (plus OpenAlex where available), a docs/pdf copy with sha256, a
  locator read by the agent, method/sample/result with numbers, direct flag, music_domain flag and a quote under 15
  words.
- **FR-006**: Each reason MUST get a negation, an opposing argument, an audit block, a verdict and proposed wording.
- **FR-007**: The output JSON MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-008**: The agent MUST NOT write outside its spec dir, the three red-team lit files and new docs/pdf PDFs, and
  MUST NOT perform git writes or edit lit/C15.json.
- **FR-009**: No Semantic Scholar, no paywall bypass, no LLM or paid provider calls; the OpenAlex key only in the
  Authorization header.
- **FR-010**: Opposing arguments MUST weigh surveys, meta-analyses and replications above single cases, and MUST state
  how representative each opposing work is.

### Key Entities

- **Query**: reason, source, text, hit count, screened count.
- **Screened work**: work_key, title, year, reason, stance, decision, exclusion reason.
- **Evidence item**: identity fields, cache path and sha256, locator, method, finding, quote, direct, music_domain,
  bearing, limitations.
- **Reason verdict**: negation, opposing argument, audit, verdict, wording, must_answer.

## Success Criteria *(mandatory)*

- **SC-001**: >=8 queries per reason logged; >=15 screened works per query (or all hits).
- **SC-002**: Base rate (screened/opposes/supports/mixed) reported per reason, preregistered and supplementary
  streams separately, summing to the CSV counts.
- **SC-003**: Every included evidence item has sha256 matching the cached file and a quote under 15 words.
- **SC-004**: All four reasons have a verdict from {stands, narrow, concede, drop} and proposed wording.
- **SC-005**: redteam-C15.json parses and contains every key of the brief schema.

## Assumptions

- Stance is judged from title/abstract for screening and from full text for included works.
- "Direct" follows the paper convention: C15 is a music claim, so direct means measured on symbolic music or music
  generation; perception studies on non-generated stimuli are indirect for R4.
- Crossref is queried by DOI for identity; arXiv items are resolved via OpenAlex and DataCite (arXiv DOIs).
- The lead commits; this feature performs no git writes.
