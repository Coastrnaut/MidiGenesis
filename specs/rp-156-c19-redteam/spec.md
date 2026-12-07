# Feature Specification: RP-156 Red team C19 (systematic opposing literature review)

**Feature Branch**: `main` (research ledger feature RP-156; shared checkout, no branch, no git writes)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-156 red team C19: systematic opposing literature review against claim C19 'Provenance
and similarity screening support auditable overlap-risk assessment, not proof of originality' (R1 provenance traces
transformations, R2 similarity flags possible overlap, R3 licensing metadata documents reference origins, R4 novelty
differs from aesthetic merit). Blind phase from claim/reason text and scope.md only; negation per reason; >=8
preregistered queries per reason; logged search (OpenAlex budget exhausted today: Crossref + DataCite arXiv fallback,
Europe PMC if useful, source recorded); screening of top 15+ hits per query; verified evidence; unblind audit of C19
selection; verdict per reason with proposed wording. Outputs lit/redteam-C19.json, search-log-redteam-C19.jsonl,
screening-redteam-C19.csv."

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults from the red-team brief (no owner stop).

- Q: How is `direct` set per reason? → A: R2 and R4 are music claims: `direct` only when measured on symbolic music or
  music generation (audio music generation counts as music generation; perception studies of music listeners count as
  music_domain but `direct=false` unless about generated music). R1 and R3 are provenance/licensing claims: `direct`
  when the mechanism was tested on ML/LLM pipelines, datasets or applications.
- Q: What counts as "opposes" for a reason that is a near-truism (e.g. "similarity flags possible overlap")? → A: A work
  opposes if it shows the mechanism fails at the job the claim gives it (provenance misses relevant transformations,
  similarity misses or falsely flags overlap at material rates, licence metadata wrong at material rates, novelty and
  merit not separable); `mixed` when it shows the mechanism works only partially or with stated error rates;
  `supports` when it shows it works.
- Q: Which screened works are included as verified evidence? → A: On-topic works with stance opposes or mixed (plus
  supports where needed for an honest base rate) whose open-access full text was read; all others excluded with a
  recorded reason (off-topic, duplicate, no OA full text, weaker than an included work). At least 2 opposing or mixed
  verified works per reason when the corpus has them; never padded with unverified works.
- Q: How many hits per query are screened and how are duplicates counted? → A: Crossref top 20 plus DataCite-arXiv top
  15 per query; a work appearing twice within one reason is screened once (first occurrence); a work may be screened
  under two reasons. Known works found outside the preregistered queries are logged as supplementary post hoc
  lookups, never silently.

### Checklist review 2026-12-03

Added in the checklist pass before closing (no owner questions; the delivered `redteam-C19.json`, search log and
screening CSV were read).

- Q: When may Phase 2 begin? → A: Once the negation and the opposing argument are drafted for all four reasons (the
  `negation` and `opposing_argument` fields of each reason, built from blind inputs and Phase 1 evidence only). Reading
  any other C19 material before that point is a breach.
- Q: How would a breach of blindness be recorded? → A: In `redteam-C19.json` `blind_inputs` (the extra file or field
  read and when) and in the hand-off report, with the affected reason's verdict marked as not blind. None occurred: the
  delivered `blind_inputs` lists only the inputs above.
- Q: Do the supplementary post hoc rows inflate the base rate? → A: No. They are kept in `screening-redteam-C19.csv`
  so that the JSON counts equal the CSV counts per reason, but every such search call carries `"supplementary": "post
  hoc, not preregistered"` and each reason's `base_rate` reports `of_which_supplementary_post_hoc`; the preregistered
  base rate is the count minus those rows. (This replaces research D5's "counted separately" wording.)
- Q: What does the OpenAlex outage do to comparability? → A: The base rate comes from Crossref relevance ranking (DataCite
  AND semantics returned few hits), so it is not directly comparable with base rates drawn from OpenAlex for other
  claims and is a floor for the opposing literature; `search_deviation` in `redteam-C19.json` records this.
- Q: Are all FR-002 query types present for every reason? → A: Not literally. Failure or limitation terms appear for
  R1-R3 (for example "fail", "limitations", "false negatives", "mislabeled") and validity terms for R4 (query 5);
  survey terms appear for R1 (queries 2, 7), with audit and evaluation terms standing in elsewhere; neutral terms
  appear for every reason; no query string literally targets null results or replications. This is recorded as a limitation of the preregistration; it was fixed before the first
  search and is not changed after the fact.
- Q: What do the verdicts mean? → A: `stands` (the reason holds as worded), `narrow` (holds only in a narrower wording,
  given in `proposed_wording`), `concede` (the opposing case wins; the reason is kept only as a conceded limit),
  `drop` (the reason should be removed or replaced). Every verdict carries `proposed_wording` and `must_answer`.

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C19.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text`
  (C19-R1..R4; all four `revised_text` values are "same").
- `docs/lab/paper/scope.md` (computational-only systems paper; no listening tests; no claims of legal originality).

Claim (original): "Provenance and similarity screening support auditable overlap-risk assessment, not proof of
originality."
The revised claim adds: provenance evidence comes from scientific-workflow studies (a music-score diff method shows
version differences can be recovered but is not provenance); licensing evidence from a documentation framework and
text-dataset and audio/music-dataset audits; listening-test results in cited works concern those works' own systems.

Reason texts (original = revised):
- **C19-R1**: Because provenance traces transformations.
- **C19-R2**: Because similarity flags possible overlap.
- **C19-R3**: Because licensing metadata documents reference origins.
- **C19-R4**: Because novelty differs from aesthetic merit.

## Negations (blind, written before any search)

- **N1 (against R1)**: Provenance does not trace the transformations that matter for overlap risk. Workflow provenance
  records only the steps a system instruments; it is incomplete, coarse-grained, costly to capture, and can be
  tampered with or lost; and in an LLM-assisted pipeline the decisive transformation (material reproduced from a
  model's training data) happens inside the model, where no provenance record exists and training-data attribution
  methods are unreliable. So a provenance trail can be complete for the pipeline yet silent on the source of
  overlap. Evidence: provenance completeness/capture studies and surveys of open problems; training-data attribution
  and influence-function failure or non-replication; memorization in generative models that is invisible to the
  pipeline; provenance tampering or integrity problems.
- **N2 (against R2)**: Similarity screening does not reliably flag overlap. Music similarity measures disagree with
  each other and with expert or court judgements of copying; melodic similarity depends on representation
  (transposition, rhythm, segmentation) so transformed copies escape and common idioms produce false alarms;
  memorization/plagiarism detectors for generative models have unknown recall; thresholds are arbitrary. Evidence:
  music plagiarism detection evaluations against legal cases, melodic similarity agreement studies, memorization
  detection studies in symbolic and audio music models, text-plagiarism detector evasion by paraphrase.
- **N3 (against R3)**: Licensing metadata does not document reference origins. Dataset and model licence metadata is
  frequently missing, wrong or laundered through re-hosting; audits find large shares of mislabelled licences; MIDI
  and music corpora are scraped with unknown rights; documentation frameworks are rarely completed and are not
  verified. A metadata field therefore records an assertion, not an origin. Evidence: dataset licence audits,
  documentation-practice studies (datasheets, model cards completion rates), music dataset provenance audits,
  licence-compliance studies of open-source and ML artifacts.
- **N4 (against R4)**: Novelty and aesthetic merit are not cleanly separable, or the distinction does not help. The
  standard definition of creativity couples novelty with value; empirical aesthetics finds novelty and liking related
  (inverted-U, familiarity effects), so measured novelty is partly a merit signal; computational novelty metrics have
  weak validity and do not track either human novelty or quality judgements. Conversely, if novelty and merit are
  independent, novelty screening gives no information about the value of output, so a paper that reports only
  overlap risk says nothing about whether the music is worth anything. Evidence: creativity-definition and
  evaluation surveys in computational creativity, empirical studies of novelty/typicality vs preference,
  validity studies of novelty metrics in music generation.
- **Claim level**: Screening cannot support even "risk assessment" if its error rates are unmeasured: without
  calibrated recall against known copying cases, an audit trail documents the process, not the risk. And copyright
  judgement depends on access and substantial similarity standards that symbolic similarity does not capture.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex works search is the preferred source, but on 2026-12-03 its daily budget is exhausted (HTTP 429, per
the lead's note; not re-tried to evade the limit). Each query therefore runs on Crossref works search (`query`, rows 20,
top 20 screened) and on DataCite DOIs search restricted to arXiv (`client-id=arxiv.content`, page size 15, all
screened). The source is recorded per call. Europe PMC is not used unless a supplementary query is flagged post hoc.
No funds are added; no arXiv API (PDFs only via https://arxiv.org/pdf/ID).

### R1 (provenance traces transformations)
1. `provenance capture completeness limitations scientific workflows`
2. `provenance open problems survey`
3. `training data attribution unreliable large language models`
4. `influence functions fail large models`
5. `memorization generative models training data extraction`
6. `provenance tampering integrity security`
7. `data provenance machine learning pipelines survey`
8. `content provenance watermark removal generated media`
9. `music version tracking provenance score editing`

### R2 (similarity flags possible overlap)
1. `music plagiarism detection evaluation court cases`
2. `melodic similarity measures agreement human judgments`
3. `music similarity copyright infringement computational analysis`
4. `memorization symbolic music generation copying training data`
5. `plagiarism detection evasion paraphrasing false negatives`
6. `music generative model replication training data audio`
7. `melodic similarity algorithm comparison evaluation`
8. `near-duplicate detection false positives limitations`
9. `originality detection music generation evaluation`

### R3 (licensing metadata documents reference origins)
1. `dataset licensing audit provenance AI training data`
2. `license compliance machine learning datasets mislabeled`
3. `datasheets for datasets documentation practice adoption`
4. `model cards documentation completeness study`
5. `music dataset copyright licensing audit`
6. `open source license metadata inconsistency incompatibility`
7. `data provenance documentation failure web scraped datasets`
8. `Hugging Face dataset license documentation empirical`
9. `MIDI dataset copyright Lakh provenance`

### R4 (novelty differs from aesthetic merit)
1. `novelty value creativity definition computational creativity evaluation`
2. `novelty preference inverted U aesthetic`
3. `typicality novelty preference music liking`
4. `familiarity music liking exposure effect`
5. `computational creativity evaluation novelty metrics validity`
6. `music generation evaluation novelty originality metrics`
7. `creativity judgments novelty usefulness correlation`
8. `surprise information content music preference`
9. `large language model creativity novelty quality tradeoff`

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C19 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-136 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C19.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote under 15 words, method/result with numbers, direct, music_domain).

**Acceptance Scenarios**:

1. **Given** the preregistered queries, **When** the search runs, **Then** every call is logged with hit counts and the
   top 15+ hits of each query are screened with stance and decision.
2. **Given** an included work, **When** it is verified, **Then** its identity resolves in Crossref or DataCite (OpenAlex
   when the budget allows), its open-access PDF is cached in docs/pdf with sha256, and its locator was read.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead needs per-reason findings on missed contrary works, cherry-picked or overstated links,
directness disputes, base rate, and a verdict with proposed wording.

**Independent Test**: each reason object has a filled `audit`, `verdict` in {stands, narrow, concede, drop},
`proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** lit/C19.json and the review files, **When** the audit compares them to the red-team corpus, **Then** every
   included opposing work is either reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- OpenAlex budget exhausted (429): run on Crossref and DataCite, record `source` per call; never add funds, never call
  OpenAlex without the key.
- An included work has no open-access PDF: listed in screening but not as verified evidence.
- A hit duplicates one already screened under the same reason: record once per reason.
- Crossref/DataCite metadata disagree (preprint vs version of record): record both ids, prefer the version of record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, including failure, null-result, limitation,
  survey and neutral terms, written before any search call.
- **FR-003**: Every search call MUST be appended to `docs/lab/paper/evidence/literature/search-log-redteam-C19.jsonl` as
  `{"ts","rp":"RP-156","reason","source","query","hits","screened"}`.
- **FR-004**: At least the top 15 hits of each query MUST be screened into `screening-redteam-C19.csv` with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`; every exclude carries a reason.
- **FR-005**: Every included evidence work MUST have identity in Crossref or DataCite (OpenAlex when reachable), an
  open-access PDF in docs/pdf with sha256, a locator read by the agent, method/sample/result with numbers, a quote
  under 15 words, `direct` (music claims R2/R4: measured on symbolic music or music generation; provenance/licensing
  claims R1/R3: mechanism tested in LLM/ML applications or datasets) and `music_domain`.
- **FR-006**: Per reason, the output MUST give base-rate counts (screened, opposes, supports, mixed, irrelevant,
  included, of_which_supplementary_post_hoc) equal to the row counts of `screening-redteam-C19.csv` for that reason.
- **FR-007**: Phase 2 MUST read lit/C19.json in full, review-round2-*.json covering C19, review-round3-C19.json if
  present, argument-nodes/C19.md and the C19 section of counterarguments.md, and report per reason the audit fields
  `missed_contrary`, `cherry_picking`, `overstated_links`, `directness_disputes` and `base_rate_comment`.
- **FR-008**: Output `redteam-C19.json` MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-009**: Writes only to the spec dir, the three redteam lit files and new PDFs in docs/pdf; no git writes;
  OpenAlex key only as bearer header, never logged; no Semantic Scholar, no arXiv API, no paywall bypass, no LLM/paid
  API calls; OpenAlex is never called without the key and no funds are added.
- **FR-010**: Each `base_rate_comment` MUST weigh the kind of evidence (empirical audits, surveys and replications
  above single cases, frameworks and tool descriptions) when comparing the paper's link-to-contrary ratio with the base
  rate.

### Key Entities

- **Search call**: reason, source, query, hit count, number screened, timestamp.
- **Screened work**: work_key, title, year, reason, stance, decision, exclusion reason.
- **Evidence entry**: verified work with identity, cache hash, locator, method, finding, quote, direct, music_domain,
  bearing, limitations.
- **Reason audit**: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict,
  proposed wording, must_answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: >= 8 queries per reason preregistered and run (>= 32 queries, each logged per source).
- **SC-002**: >= 15 hits screened per query (or all hits when fewer), with stance counts per reason reported.
- **SC-003**: Each reason has >= 2 verified opposing or mixed evidence entries with sha256, or an explicit statement that
  none was found.
- **SC-004**: Every reason has a verdict from the fixed set and proposed wording; the claim has a verdict and a single
  strongest counterargument.
- **SC-005**: All three output files parse (JSON / JSONL / CSV) and contain no quote of 15 words or more.

## Assumptions

- Documented defaults (brief): clarify questions are resolved from the brief; no stop for owner input.
- Relevance ranking of the source used defines "top hits".
- Base rates count each screened work once per reason; irrelevant hits count in `screened` only.
- Scratch work lives in the session scratchpad `redteam-c19/`.
