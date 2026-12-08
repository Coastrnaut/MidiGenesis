# Feature Specification: RP-154 Red team C17 (systematic opposing literature review)

**Feature Branch**: `research/paper` (research ledger feature RP-154; written in the research worktree
`C:/GIT/MidiGenesis/.claude/worktrees/research-paper` per the owner rule of 2026-12-03; no git writes by the worker)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-154 red team C17: systematic opposing literature review against claim C17
'Section-level plans can improve measurable full-song brief adherence' (R1 distant sections require global
coordination, R2 repeated hooks serve as structural anchors, R3 transitions permit compatibility checks, R4 duration and
energy targets are separable). Blind phase from claim/reason text and scope.md only; negation per reason; >=8
preregistered queries per reason; logged search (OpenAlex budget exhausted today, Crossref + DataCite arXiv fallback,
source recorded); screening of top 15+ hits per query; verified evidence; unblind audit of C17 selection; verdict per
reason with proposed wording. Outputs lit/redteam-C17.json, search-log-redteam-C17.jsonl, screening-redteam-C17.csv."

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults from the red-team brief (no owner stop).

- Q: Is stance judged against the original reason text or the revised_text? → A: Against both; a work opposes if it
  contradicts the original reason or the narrower revised_text, and the `bearing` field says which.
- Q: How is `direct` set for plan-then-write studies in text (stories, long documents)? → A: C17 is a music claim, so
  `direct` is true only when measured on symbolic music or music generation; LLM text-planning studies are
  `direct=false`, `music_domain=false`, and weigh as indirect analogues of LLM-authored plans.
- Q: Which screened works are included as verified evidence? → A: On-topic works with stance opposes or mixed (plus
  supports where needed to state the base rate honestly) whose open-access full text was read; all others excluded with
  a recorded reason (off-topic, duplicate, no OA full text, weaker than an included work). At least 2 opposing or mixed
  verified works per reason when the corpus has them; never padded with unverified works.
- Q: How many hits per query are screened, and how are cross-source duplicates counted? → A: Crossref top 20 plus
  DataCite-arXiv top 15 per query (35 screened per query, at least 15 from each when available); a work appearing twice
  within one reason is screened once (first occurrence), but a work may be screened under two reasons.
- Q: (checklist review 2026-12-03) What do the verdict values mean? → A: `stands`: the reason text survives the
  opposing evidence unchanged; `narrow`: it survives only in a narrower scope, given in `proposed_wording`;
  `concede`: the opposing evidence outweighs it and the reason becomes a stated limitation or design caution
  (`proposed_wording` gives that text); `drop`: the reason should be removed from the claim. Every verdict carries
  `proposed_wording` (unchanged text for `stands`) and `must_answer` (the points the argument feature RP-134 must
  answer, possibly empty for `stands`).
- Q: (checklist review 2026-12-03) Do all four reasons cover every query type FR-002 names? → A: No, and this is
  recorded as a limitation of the preregistration rather than repaired with post hoc queries: neutral terms and a
  failure or limitation term (R2.4-R2.5 and R2.8, R3.6 and R3.9, R4.4 and R4.7) appear for every reason, but explicit null-result and survey terms appear only in R1 (R1.8, R1.6).
  The other reasons' opposing evidence comes from failure/limitation queries and from the post hoc known-item lookups,
  which are flagged `supplementary` in the log (FR-003) and never presented as preregistered.
- Q: (checklist review 2026-12-03) Is `base_rate` per reason? → A: Yes: a top-level object keyed R1..R4 with
  `screened`, `opposes`, `supports`, `mixed`, `irrelevant` and `supplementary_known_item`; its counts equal the
  `screening-redteam-C17.csv` rows per reason (contract item 3; checked 2026-12-03: 719 rows, unique on work and
  reason, all counts equal).

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C17.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text`
  (C17-R1..R4).
- `docs/lab/paper/scope.md`.

Claim (original): "Section-level plans can improve measurable full-song brief adherence."
The revised claim already concedes: section plans are only "a plausible route" to measurable full-song structure
(section counts, recurrence, boundary cadences, tension curves); direct evidence is limited to trained hierarchical
systems; no study measures full-song brief adherence for LLM-authored section plans.

Reason texts (original / revised, abbreviated):
- **C17-R1**: distant sections require global coordination / models that generate locally lose long-range repetition
  and drift, so relations between distant sections need explicit coordination.
- **C17-R2**: repeated hooks serve as structural anchors / repeated material is most of a popular song and more
  repeated, representative sections are somewhat more recognizable, so recurring hooks are plausible anchors
  (perceptual and correlational evidence only).
- **C17-R3**: transitions permit compatibility checks / seams can be generated conditioned on both neighbours and
  tested for fit, and real songs mark boundaries with checkable harmonic conventions.
- **C17-R4**: duration and energy targets are separable / a tonal-tension contour can be targeted per bar for a section
  of fixed length (rhythm fixed by a template, two studies from one group), so tension and duration are separate plan
  fields; only approximately separable, short lengths, tonal tension not energy.

## Negations (blind, written before any search)

- **N1 (against R1)**: Long-range structure does not need an explicit section plan. End-to-end models with long
  context or relative attention (and large pretrained LLMs writing music as text) already reproduce long-range
  repetition; hierarchical or plan-conditioned models do not reliably beat flat models on structure metrics or human
  structure ratings; in text, plan-then-write pipelines give small, null or negative gains and propagate plan errors;
  and the "structure" metrics used to show drift (self-similarity, repetition counts) have weak validity. Evidence:
  flat-vs-hierarchical comparisons with null or mixed results, long-context generation results, story-planning null
  results, metric validity studies, surveys stating long-range structure remains unsolved even with hierarchy.
- **N2 (against R2)**: Repetition is not a reliable structural anchor. In generative models repetition is a
  degeneration failure (loops, copying) rather than an asset; listener preference for repetition is inverted-U or
  context dependent; hook salience and recognizability are driven by melodic/vocal features more than by repetition
  count; the "most of a song is repeated" statistic depends on the segmentation method and genre. Evidence: repetition
  degeneration in text and music generation, mere-exposure/overexposure studies, hook-catchiness studies, corpus
  studies of repetition across genres.
- **N3 (against R3)**: Seams are not reliably checkable. Boundary annotation has low inter-annotator agreement, so a
  "fit" test has no stable ground truth; popular-music section boundaries are not consistently marked by cadences
  (non-cadential, modal and loop-based harmony); infilling between two contexts yields weak or unvalidated quality;
  compatibility measures do not track perception. Evidence: segmentation agreement studies, popular-music harmony
  corpus studies, music infilling evaluations, mashup/compatibility studies.
- **N4 (against R4)**: Duration and energy/tension are not separable. Perceived tension depends jointly on harmony,
  loudness, tempo, density and time, so a tonal-tension target alone under-specifies energy; attribute-controlled
  generation shows entangled controls (changing one shifts others) and degraded adherence at longer lengths; tension
  perception itself depends on duration and position. Evidence: multi-feature tension models, attribute
  disentanglement/controllability studies in symbolic music, studies of control adherence over length.
- **Claim level**: "Section plans improve measurable full-song brief adherence" is untested for LLM-authored plans;
  LLMs fail to follow long-form, multi-constraint instructions, and plan-conditioned generation may simply move the
  failure to the plan. A flat generator plus post-hoc checking may be as good.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex works search is the preferred source, but on 2026-12-03 it answers HTTP 429 `daily_budget` (checked
once before this spec). Each query therefore runs on Crossref works search (`query`, rows 20, top 20 screened) and on
DataCite DOIs search restricted to arXiv (`client-id=arxiv.content`, page size 15, all screened). The source is
recorded per call. No funds are added; no arXiv API (PDFs only via https://arxiv.org/pdf/ID).

### R1 (distant sections require global coordination)
1. `long-term structure music generation transformer`
2. `hierarchical music generation versus flat model comparison`
3. `music generation repetition structure evaluation self-similarity`
4. `plan and write story generation planning evaluation`
5. `long-form text generation coherence planning limitations`
6. `symbolic music generation survey structure challenges`
7. `large language model music generation ABC notation evaluation`
8. `music structure generation failure null result listening test`
9. `structure-aware music generation section conditioning`

### R2 (repeated hooks serve as structural anchors)
1. `repetition in popular music corpus analysis`
2. `musical hooks catchiness recognition`
3. `repetition preference music liking exposure inverted U`
4. `degenerate repetition neural text generation`
5. `music generation repetitive loops plagiarism memorization`
6. `chorus detection repeated sections popular music`
7. `musical memory recognition repeated melody`
8. `repetition structure music perception limitations`
9. `motif repetition music generation evaluation`

### R3 (transitions permit compatibility checks)
1. `music structure segmentation inter-annotator agreement`
2. `music infilling inpainting symbolic evaluation`
3. `cadence section boundary popular music harmony corpus`
4. `music boundary perception cues segmentation`
5. `mashup compatibility music estimation`
6. `music structure analysis evaluation metrics ambiguity`
7. `transition generation between music segments`
8. `rock harmony corpus analysis cadences`
9. `section boundary detection symbolic music failure`

### R4 (duration and energy/tension targets are separable)
1. `musical tension model features harmony loudness`
2. `controllable symbolic music generation attribute control evaluation`
3. `tension controlled music generation`
4. `disentanglement music generation attributes entangled`
5. `musical tension perception duration time`
6. `music emotion arousal energy features generation`
7. `controllable generation length constraint failure`
8. `fine-grained control music transformer bar-level attributes`
9. `tension ribbons tonal tension model evaluation`

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C17 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-134 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C17.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote < 15 words, method/result with numbers, direct, music_domain).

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

1. **Given** lit/C17.json and the review files, **When** the audit compares them to the red-team corpus, **Then** every
   included opposing work is either reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- OpenAlex budget exhausted (429): run on Crossref and DataCite, record `source` per call; never add funds.
- An included work has no open-access PDF: listed in screening but not as verified evidence.
- A hit duplicates one already screened under the same reason: record once per reason.
- Crossref/DataCite metadata disagree (preprint vs version of record): record both ids, prefer the version of record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, including failure, null-result, limitation,
  survey and neutral terms, written before any search call.
- **FR-003**: Every search call MUST be appended to `docs/lab/paper/evidence/literature/search-log-redteam-C17.jsonl` as
  `{"ts","rp":"RP-154","reason","source","query","hits","screened"}`; any call whose query is not in the
  preregistered list above MUST carry `"supplementary": "post hoc, not preregistered (<why>)"` and is reported
  separately from the preregistered search.
- **FR-004**: At least the top 15 hits of each query MUST be screened into `screening-redteam-C17.csv` with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`; every exclude carries a reason.
- **FR-005**: Every included evidence work MUST have identity in Crossref or DataCite (OpenAlex when reachable), an
  open-access PDF in docs/pdf with sha256, a locator read by the agent, method/sample/result with numbers, a quote
  under 15 words, `direct` (music claims: measured on symbolic music or music generation; planning/agent claims:
  tested in LLM generation systems) and `music_domain`.
- **FR-006**: Per reason, the output MUST give base-rate counts (screened, opposes, supports, mixed).
- **FR-007**: Phase 2 MUST read lit/C17.json in full, every review file covering C17 present at the time
  (`review-C01-C02-C03-C17.json`, `review-rereview-C01-C02-C03-C17.json`, `review-round2-C01-C02-C03-C17.json`,
  `review-round3-C17.json` and any later `review-round*-C17.json`), argument-nodes/C17.md and the C17 section of
  counterarguments.md, and report the audit fields per reason.
- **FR-008**: Output `redteam-C17.json` MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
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

- **SC-001**: >= 8 queries per reason preregistered and run (>= 32 queries, each logged per source).
- **SC-002**: >= 15 hits screened per query (or all hits when fewer), with stance counts per reason reported.
- **SC-003**: Each reason has >= 2 verified opposing or mixed evidence entries with sha256, or an explicit statement that
  none was found.
- **SC-004**: Every reason has a verdict from the fixed set and proposed wording; the claim has a verdict and a single
  strongest counterargument.
- **SC-005**: All three output files parse (JSON / JSONL / CSV) and contain no quote of 15 words or more.

## Assumptions

- Documented defaults (brief): clarify questions are resolved by the brief; no stop for owner input.
- Relevance ranking of the source used defines "top hits".
- Base rates count each screened work once per reason (unique on work_key and reason, as in data-model.md);
  irrelevant hits count in `screened` and in the separate `irrelevant` count, never in opposes, supports or mixed.
- Scratch work lives in the session scratchpad `redteam-c17/`.
