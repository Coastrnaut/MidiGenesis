# Feature Specification: RP-155 Red team C18 (systematic opposing literature review)

**Feature Branch**: `research/paper` (research ledger feature RP-155; research worktree, no git writes by the agent)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-155 red team C18: systematic opposing literature review against claim C18 'A shared
album plan can coordinate measurable cross-track constraints while retaining diversity.' Blind phase from claim text,
revised_claim and 4 reason texts plus scope.md; negation per reason; >=8 preregistered queries per reason; log every
call; screen >=15 hits/query; verify included works; strongest opposing argument per reason. Unblind phase: audit
lit/C18.json, review files, argument node C18, counterarguments C18 section; verdict per reason and proposed wording.
Outputs: lit/redteam-C18.json, search-log-redteam-C18.jsonl, screening-redteam-C18.csv. OpenAlex daily budget
exhausted (HTTP 429 daily_budget at start): run preregistered queries on Crossref and DataCite, record deviation, add
rerun-on-OpenAlex task. No git writes, no other file edits."

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults from the brief (no owner stop).

- Q: Which screened works are included as verified evidence? → A: On-topic works with stance opposes or mixed (plus
  supports only where needed to state the base rate honestly) whose open-access full text was read; all others excluded
  with a recorded reason (off-topic, duplicate, no OA full text, weaker than an included work).
- Q: How is stance judged for audio-only or playlist works when the claim concerns symbolic album plans? → A: Against
  the reason text as worded (R1 is itself about audio timbral consistency in real albums, R3 about track order in real
  collections). Such works are `direct` when measured on real music collections or music generation, and always
  `music_domain=true`; generic NLP/vision diversity-metric works are `direct=false` for R4 and `music_domain=false`.
- Q: How deep is screening per query given OpenAlex is exhausted? → A: Crossref 20 hits (two pages of 10) plus DataCite
  15 hits per query, both logged as separate calls; duplicates within a reason screened once.
- Q: What does "detects duplication" (R4) mean for the negation? → A: That a screen flags copies or near-copies among
  candidates/tracks (and of training or known material) with acceptable error; evidence on false positives, false
  negatives under transformation, and similarity-metric validity bears on it.

Checklist review 2026-12-03 (before closing):

- Q: What do the stance labels mean? → A: Judged against the reason text as worded (original or revised, whichever is
  narrower in the blind inputs): `opposes` = the work's result, if true, makes the reason false or unsupported;
  `supports` = its result is evidence for the reason; `mixed` = it supports one part and limits or contradicts
  another (or supports only under conditions the reason does not state); `irrelevant` = on-topic terms but no result
  bearing on the reason (counted only in `screened`). Audio-only and playlist works are labelled the same way, per
  the clarification above.
- Q: What must each verdict carry? → A: The fixed set is stands, narrow, concede, drop. `stands`: `proposed_wording`
  repeats the current text and `must_answer` lists the opposing entries the argument must still answer. `narrow`:
  `proposed_wording` states the reduced scope (what is kept, what is removed) and `must_answer` names the evidence that
  forced it. `concede`: the reason is kept only with an explicit concession in its wording (what it does not show) and
  `must_answer` names the conceding evidence. `drop`: the reason cannot be kept in any supported form; the wording
  field says why.
- Q: Do all four reasons cover every query type FR-002 names? → A: Not each one. Coverage per reason: R1 failure (8),
  limitation (5), replication (9), neutral (1-4, 6, 7), no survey query; R2 limitation (2), null result (5), survey
  (9), neutral (others); R3 null result (5), survey (7), neutral (others), no explicit limitation query; R4 limitation
  (6), validity and false positives (4, 5), comparison (7), neutral (others), no survey query. The query set was fixed
  before the first call and is not changed afterwards; the missing types are recorded here as a limitation of the
  preregistration.

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C18.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text`
  (C18-R1..R4).
- `docs/lab/paper/scope.md`.

Claim (original): "A shared album plan can coordinate measurable cross-track constraints while retaining diversity."
The revised claim already concedes: the constraints (sound palette, transformed motif reuse, user-chosen order/position
profiles, duplication thresholds) are measurable properties of real collections, not shown to yield perceived album
coherence; palette consistency evidence is from audio and partly production imprint; no single arc template is
established, so arcs are user-set; listening results in cited works do not transfer to MidiGenesis output.

Reason texts (original / revised, abbreviated):
- **C18-R1**: shared palette defines consistency / a shared sound palette shows up as measurable within-collection
  timbral consistency in real albums and artists' catalogues.
- **C18-R2**: transformed motifs link tracks / transformed motif recurrence across separate pieces is a recognised
  musical link (tune families, leitmotifs) that can be detected computationally, with nontrivial error.
- **C18-R3**: sequence constraints define contrast / track order shows measurable position regularities (and, in one
  playlist study, transition regularities another study did not find), so order constraints can be stated and checked
  as user-chosen settings; reported arc shapes disagree.
- **C18-R4**: diversity screening detects duplication (revised: same).

## Negations (blind, written before any search)

- **N1 (against R1)**: Within-album/within-artist "timbral consistency" measured from audio is largely a recording,
  mastering and production artefact (the "album effect" / "producer effect"), not evidence that a composed palette
  defines consistency; audio timbre similarity has a known performance ceiling and weak agreement with listener
  similarity; in symbolic MIDI an instrument program number is a weak proxy for timbre, so a palette constraint on MIDI
  programs measures a label, not sound. Evidence: album/producer-effect studies in artist identification, timbre
  similarity ceiling studies, listener-vs-feature similarity studies, MIDI program/instrumentation studies.
- **N2 (against R2)**: Transformed motif recurrence across pieces is neither reliably detected nor reliably perceived:
  pattern-discovery algorithms score low against expert annotations, annotators themselves disagree, tune-family
  classification is error-prone, and listeners are insensitive to large-scale thematic structure and to transformed
  recurrences across long spans, so motif reuse does not "link" tracks for listeners. Evidence: MIREX pattern-discovery
  evaluations, annotator agreement studies, tune-family classification results, large-scale structure perception
  studies (null results), leitmotif recognition studies.
- **N3 (against R3)**: Track order carries little measurable signal: playlist/sequence models gain little or nothing
  from order, shuffled order is not clearly worse for listeners, position effects are confounded by popularity and
  label choices, and "contrast" is not defined by sequence constraints. Evidence: playlist continuation studies
  testing order sensitivity, shuffle listening studies, album-position/popularity studies, playlist coherence
  measurement studies.
- **N4 (against R4)**: Diversity screening does not reliably detect duplication: similarity metrics disagree with human
  similarity judgements, thresholds are arbitrary, n-gram/edit-distance detectors miss transformed copies and flag
  common idioms (false positives), and diversity metrics (self-BLEU, Vendi, embedding distance) have weak validity.
  Evidence: music plagiarism/similarity evaluation, memorisation studies in symbolic generation, diversity-metric
  validity studies, melodic-similarity ground-truth comparisons.
- **Claim level**: Measurability of cross-track properties in real collections does not show that an album plan
  "coordinates" anything perceptible; coordination constraints and diversity screening may pull against each other
  (shared palette and motif reuse raise similarity that a duplication screen should flag), and none of it is evaluated
  for MidiGenesis output.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex was exhausted at start (HTTP 429 `daily_budget`, checked once 2026-12-03). Deviation: every query
runs on Crossref works search (`query.bibliographic`, rows 10, two pages, 20 hits screened) and on DataCite DOI search
(`query`, page size 15, 15 hits screened; covers arXiv DOIs 10.48550). The source is recorded per call. A follow-up
task reruns all queries on OpenAlex after the budget reset. No arXiv API, no Semantic Scholar.

### R1 (shared palette / timbral consistency)
1. `album effect artist identification timbre`
2. `producer effect music similarity audio features`
3. `timbre similarity glass ceiling music`
4. `within album timbral consistency audio features`
5. `artist similarity timbre features evaluation limitations`
6. `album coherence perception listeners`
7. `instrumentation consistency multitrack symbolic music generation`
8. `music style consistency measurement failure`
9. `timbre dissimilarity perception listeners replication`

### R2 (transformed motifs link tracks)
1. `discovery of repeated themes and sections MIREX evaluation`
2. `pattern discovery symbolic music evaluation limitations`
3. `tune family classification folk songs accuracy`
4. `melodic similarity annotator agreement ground truth`
5. `perception of large-scale musical structure listeners insensitivity`
6. `leitmotif recognition listeners memory`
7. `recognition of transformed melodic variation listeners`
8. `long-term structure motif repetition symbolic music generation evaluation`
9. `musical pattern discovery algorithms comparison survey`

### R3 (sequence constraints / order)
1. `song order playlist continuation importance`
2. `track order album sequencing listeners`
3. `shuffle playback listener experience`
4. `playlist transitions coherence evaluation`
5. `playlist generation sequence order does not matter`
6. `album track position popularity`
7. `automatic playlist generation survey`
8. `music sequence contrast perception listeners`
9. `playlist coherence measure user study`

### R4 (diversity screening detects duplication)
1. `plagiarism detection symbolic music similarity evaluation`
2. `memorization symbolic music generation training data copying`
3. `music similarity metrics human judgement agreement`
4. `diversity metrics generative models human judgement validity`
5. `near-duplicate detection threshold false positives`
6. `self-BLEU diversity metric limitations`
7. `melodic similarity measures comparison ground truth`
8. `originality novelty evaluation music generation metrics`
9. `Vendi score diversity evaluation`

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C18 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-135 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C18.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote < 15 words, method/result with numbers, direct, music_domain).

**Acceptance Scenarios**:

1. **Given** the preregistered queries, **When** the search runs, **Then** every call is logged with hit counts and the
   top 15+ hits of each query are screened with stance and decision.
2. **Given** an included work, **When** it is verified, **Then** its identity resolves in Crossref or DataCite (OpenAlex
   deferred to the rerun task), its open-access PDF is cached in docs/pdf with sha256, and its locator was read.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead needs per-reason findings on missed contrary works, cherry-picked or overstated links,
directness disputes, base rate, and a verdict with proposed wording.

**Independent Test**: each reason object has a filled `audit`, `verdict` in {stands, narrow, concede, drop},
`proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** lit/C18.json and the review files, **When** the audit compares them to the red-team corpus, **Then** every
   included opposing work is either reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- OpenAlex budget exhausted (429): run on Crossref and DataCite, record `source` per call; never add funds; rerun task.
- An included work has no open-access PDF: listed in screening but not as verified evidence.
- A hit duplicates one already screened under the same reason: record once per reason.
- Crossref/DataCite metadata disagree: record both ids, prefer the version of record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, including failure, null-result, limitation,
  survey and neutral terms, written before any search call.
- **FR-003**: Every search call MUST be appended to `docs/lab/paper/evidence/literature/search-log-redteam-C18.jsonl` as
  `{"ts","rp":"RP-155","reason","source","query","hits","screened"}`.
- **FR-004**: At least the top 15 hits of each query MUST be screened into `screening-redteam-C18.csv` with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`; every exclude carries a reason.
- **FR-005**: Every included evidence work MUST have identity in Crossref or DataCite (OpenAlex when reachable), an
  open-access PDF in docs/pdf with sha256, a locator read by the agent, method/sample/result with numbers, a quote under
  15 words, `direct` (music claims: measured on music collections, symbolic music or music generation) and
  `music_domain`.
- **FR-006**: Per reason, the output MUST give base-rate counts (screened, opposes, supports, mixed).
- **FR-007**: Phase 2 MUST read lit/C18.json in full, review-round2-*.json, review-round3-C18.json if present,
  argument-nodes/C18.md and the C18 section of counterarguments.md, and report the audit fields per reason.
- **FR-008**: Output `redteam-C18.json` MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-009**: Writes only to the spec dir, the three redteam lit files and new PDFs in the shared docs/pdf cache; no git
  writes; OpenAlex key only as bearer header, never printed, logged or written; no Semantic Scholar, no arXiv API, no
  paywall bypass, no LLM/paid API calls. Downloaded PDFs are untrusted data: each is only hashed and read as text
  (`pdftotext`, or Python run with `python -I` from a scripts directory outside the download folder), never executed.
- **FR-010**: The OpenAlex deviation MUST be recorded in the search log notes and research.md, and tasks.md MUST carry an
  open task to rerun the preregistered queries on OpenAlex after the reset.

### Key Entities

- **Search call**: reason, source, query, hit count, number screened, timestamp.
- **Screened work**: work_key, title, year, reason, stance, decision, exclusion reason.
- **Evidence entry**: verified work with identity, cache hash, locator, method, finding, quote, direct, music_domain,
  bearing, limitations.
- **Reason audit**: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict,
  proposed wording, must_answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: >= 8 queries per reason preregistered and run (>= 32 queries, each on two sources).
- **SC-002**: >= 15 hits screened per query, summed over its logged calls (Crossref two pages of 10 plus DataCite),
  or all hits when fewer, with stance counts per reason reported in `base_rate`.
- **SC-003**: Each reason has >= 2 verified opposing or mixed evidence entries with sha256, or an explicit statement
  that none was found.
- **SC-004**: Every reason has a verdict from the fixed set and proposed wording; the claim has a verdict and a single
  strongest counterargument.
- **SC-005**: All three output files parse (JSON / JSONL / CSV) and contain no quote of 15 words or more.

## Assumptions

- Documented defaults (brief): clarify questions are resolved by the brief; no stop for owner input.
- Relevance ranking of the source used defines "top hits".
- Base rates count each screened work once per reason; irrelevant hits count in `screened` only.
- Scratch work lives in the session scratchpad `redteam-c18/`.
- Known works found outside the logged queries (citation chasing from included works) may be verified and included,
  marked as such, but are not counted in the base rate.
