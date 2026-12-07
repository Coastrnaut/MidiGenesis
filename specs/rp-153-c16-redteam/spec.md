# Feature Specification: RP-153 Red team C16 (systematic opposing literature review)

**Feature Branch**: `main` (research ledger feature RP-153; shared checkout, no branch, no git writes)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-153 red team C16: systematic opposing literature review against claim C16 'Explicit
rhythmic and expressive parameters can improve control of measurable performance attributes.' Blind phase from claim
text, revised_claim and 4 reason texts plus scope.md; negation per reason; >=8 preregistered queries per reason; log
every call (Crossref/DataCite fallback because OpenAlex answers 429 daily_budget); screen >=15 hits/query; verify
included works; strongest opposing argument per reason. Unblind phase: audit lit/C16.json, review files, argument node
C16, counterarguments C16 section; verdict per reason and proposed wording. Outputs: lit/redteam-C16.json,
search-log-redteam-C16.jsonl, screening-redteam-C16.csv. No git writes, no other file edits."

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults from the brief (no owner stop).

- Q: Which screened works are included as verified evidence? → A: On-topic works with stance opposes or mixed (plus
  supports only where needed to state the base rate honestly) whose open-access full text was read; all others excluded
  with a recorded reason (off-topic, duplicate, no OA full text, weaker than an included work).
- Q: How is `direct` judged for C16, a music claim? → A: As FR-005 states and the paper convention applies (corrected
  at convergence, T014): `direct` when measured on symbolic music or on music generation, audio-domain generation
  included; human performance-perception experiments, ensemble timing studies and reviews are `indirect` but
  `music_domain=true`; non-music works are `indirect`, `music_domain=false`. An earlier draft of this answer made
  audio generation indirect; that reading was withdrawn so that red-team and paper labels agree.
- Q: How deep is screening per query and what if OpenAlex is exhausted? → A: 20 Crossref hits (two pages of 10) per
  query plus 10 DataCite arXiv hits; source recorded per call; duplicates within a reason screened once (first
  occurrence counts toward the base rate).
- Q: How is stance judged when a work shows an attribute is controllable but the control is weak or the attribute's
  value is questioned? → A: Against the reason text as worded: a work reporting null/negative effects of the explicit
  parameter, or that the encoded attribute misrepresents performance, is `opposes`; a work that shows control plus a
  stated failure or limitation is `mixed`; clean positive control is `supports`.

- Q: The C16-R2 reason was replaced after the first round; how is the supplementary R2 round (T016-T020) run? → A:
  As a second blind pass on R2 only, with its blind negation and >= 10 preregistered queries written first in
  `r2-supplement.md` (FR-001, FR-002 apply). Sources: OpenAlex primary with the bearer key; on HTTP 429, Crossref,
  the arXiv API (key-term search, >= 3 s between calls) or Europe PMC, with the source recorded per call (the
  first round's "no arXiv API" rule applied to that round only; the later owner rule allows these fallbacks and
  forbids keyless OpenAlex). It writes only NEW files `lit/search-log-redteam-C16-R2.jsonl`,
  `lit/screening-redteam-C16-R2.csv` and `lit/redteam-C16-R2.json`; first-round files stay unchanged (FR-010).

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C16.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text`
  (C16-R1..R4).
- `docs/lab/paper/scope.md`.

Claim (original): "Explicit rhythmic and expressive parameters can improve control of measurable performance
attributes."
The revised claim already narrows: meter-aware rhythm representations and velocity/timing parameters make timing,
density and dynamics attributes controllable and measurable; cross-part relations are shown only in learned generators
(beat alignment only for audio against a reference drum track; chord agreement is harmonic, outside rhythm scope); no
symbolic evidence was found for rhythmic alignment between parts or for rule-based role rhythms; targets must be
style-relative, human-referenced ranges, not maxima; listening results of cited works do not transfer to MidiGenesis.

Reason texts (original / revised):
- **C16-R1**: Because meter-aware patterns constrain timing (same).
- **C16-R2**: Because role rhythms coordinate tracks / revised: in learned generators, conditioning one part on other
  parts or shared context yields measurable cross-part relations; no symbolic evidence for rhythmic alignment between
  parts was found.
- **C16-R3**: Because velocity and timing encode performance variation (same).
- **C16-R4**: Because genre-conditioned ranges avoid universal thresholds (same).

## Negations (blind, written before any search)

- **N1 (against R1)**: Explicit meter-aware representations do not measurably improve rhythmic control or timing
  quality over implicit/time-shift or end-to-end representations; tokenization comparisons give mixed or null
  results; constraining onsets to a metrical grid removes expressive microtiming and syncopation variety, yielding
  mechanical output; and "constrained timing" is trivially true of a grid, so it says nothing about controllability of
  *performance* attributes. Evidence: symbolic tokenization comparisons (REMI vs MIDI-like vs compound), quantization
  and grid studies, rhythm-complexity/syncopation evaluation of generators, surveys of controllable music generation
  reporting weak attribute adherence.
- **N2 (against R2)**: Conditioning one part on others or on shared context does not reliably yield cross-part
  coordination: multitrack generators show weak inter-track consistency, accompaniment models drift off the beat,
  cross-track metrics are poorly validated, and independent or rule-based generation performs comparably; rule-based
  "role rhythms" have no empirical support. Evidence: multitrack symbolic generation evaluations (MuseGAN-style
  inter-track metrics, MMM, multitrack transformers), drum/accompaniment generation with alignment failures,
  ensemble-synchronization studies showing human coordination is not reducible to shared grids.
- **N3 (against R3)**: MIDI velocity and onset timing are an impoverished and unreliable encoding of performance
  variation: velocity maps inconsistently to loudness across instruments and devices, articulation/pedal/timbre are
  missing, expressive-performance rendering models are hard to evaluate and often fail to beat simple baselines, and
  perceptual studies find added microtiming does not improve (or lowers) groove ratings. Evidence: expressive
  performance rendering surveys, velocity-loudness mapping studies, microtiming-groove perception experiments, null
  results for humanization.
- **N4 (against R4)**: Genre-conditioned ranges do not solve the threshold problem: genre labels are ill-defined and
  unreliable (dataset faults, low inter-annotator agreement), within-genre variance in tempo/density/dynamics rivals
  between-genre variance, ranges estimated from small corpora are unrepresentative, and range targets remain thresholds
  that reward the corpus mean; reference-distribution metrics depend on the reference set. Evidence: genre taxonomy
  and dataset-validity critiques, within/between genre feature variance studies, evaluation-metric critiques for
  symbolic generation.
- **Claim level**: "Control of measurable attributes" is close to a tautology (a parameter that sets a measurable
  attribute controls it); the substantive claim, that explicit parameters improve control over learned or implicit
  alternatives, and that the attributes matter for performance quality, may lack direct symbolic evidence.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex works search when available; OpenAlex currently answers HTTP 429 (daily_budget), so each query runs on
Crossref works search (`query.bibliographic`, rows 10, two pages, 20 hits screened per query), plus DataCite arXiv
(client `arxiv.content`, 10 hits) as supplementary arXiv coverage. The source is recorded per call. Never add funds.

### R1 (meter-aware patterns constrain timing)
1. `symbolic music tokenization comparison REMI MIDI-like representation evaluation`
2. `beat-based representation music transformer rhythm control`
3. `quantization expressive timing loss symbolic music generation`
4. `rhythm complexity syncopation evaluation generated music`
5. `controllable music generation attribute control failure limitation`
6. `metrical structure representation music generation null result`
7. `rhythm generation evaluation metrics survey`
8. `time-shift versus position tokens music language model comparison`
9. `controllable symbolic music generation survey`

### R2 (role rhythms / conditioning parts on shared context coordinates tracks)
1. `multitrack music generation inter-track consistency evaluation`
2. `accompaniment generation rhythmic alignment melody conditioning`
3. `drum track generation conditioned on other instruments evaluation`
4. `multi-instrument symbolic music generation limitations`
5. `ensemble synchronization timing coordination musicians`
6. `arrangement generation instrument roles evaluation`
7. `cross-track harmonicity metric multitrack generation validity`
8. `rule-based accompaniment pattern generation comparison learned`
9. `survey multitrack symbolic music generation`

### R3 (velocity and timing encode performance variation)
1. `expressive performance rendering evaluation survey`
2. `MIDI velocity loudness mapping perception`
3. `microtiming groove perception quantized`
4. `humanization drum timing perceived quality`
5. `expressive timing dynamics piano performance modeling limitations`
6. `performance rendering model listening test baseline`
7. `articulation pedal timbre missing MIDI representation expressive`
8. `inter-performer variability expressive timing`
9. `velocity prediction symbolic music evaluation`

### R4 (genre-conditioned ranges avoid universal thresholds)
1. `music genre classification validity GTZAN faults`
2. `music genre definition ambiguity taxonomy`
3. `tempo distribution across genres`
4. `within-genre variability rhythmic features`
5. `genre-conditioned music generation evaluation`
6. `objective evaluation symbolic music generation reference distribution`
7. `style-specific evaluation metrics music generation limitations`
8. `inter-annotator agreement genre labels`
9. `musical style features corpus analysis dynamics density`

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C16 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-133 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C16.json` lists, per reason, a negation, an opposing argument and verified evidence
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

1. **Given** lit/C16.json and the review files, **When** the audit compares them to the red-team corpus, **Then** every
   included opposing work is either reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- OpenAlex budget exhausted (429): run on Crossref/DataCite, record `source` per call; never add funds.
- An included work has no open-access PDF: listed in screening but not as verified evidence.
- A hit duplicates one already screened under the same reason: record once per reason.
- Crossref/DataCite metadata disagree: record both ids, prefer the version of record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, including failure, null-result, limitation,
  survey and neutral terms, written before any search call.
- **FR-003**: Every search call MUST be appended to `docs/lab/paper/evidence/literature/search-log-redteam-C16.jsonl` as
  `{"ts","rp":"RP-153","reason","source","query","hits","screened"}`.
- **FR-004**: At least the top 15 hits of each query MUST be screened into `screening-redteam-C16.csv` with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`; every exclude carries a reason.
- **FR-005**: Every included evidence work MUST have identity in Crossref or DataCite (OpenAlex if reachable), an
  open-access PDF in docs/pdf with sha256, a locator read by the agent, method/sample/result with numbers, a quote under
  15 words, `direct` (music claims: measured on symbolic music or music generation) and `music_domain`.
- **FR-006**: Per reason, the output MUST give base-rate counts (screened, opposes, supports, mixed).
- **FR-007**: Phase 2 MUST read lit/C16.json in full, review-round2-*.json, review-round3-C16.json if present,
  argument-nodes/C16.md and the C16 section of counterarguments.md, and report the audit fields per reason.
- **FR-008**: Output `redteam-C16.json` MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-009**: Writes only to the spec dir, the three redteam lit files and new PDFs in docs/pdf; no git writes;
  OpenAlex key only as bearer header, never logged; no Semantic Scholar, no arXiv API, no paywall bypass, no LLM/paid
  API calls.
- **FR-010**: The supplementary R2 round MUST write only its three new redteam-C16-R2 lit files, this spec directory
  and new PDFs in docs/pdf, MUST log each call's source, MUST NOT modify any first-round output, and follows the
  other rules of FR-009 except that the arXiv API and Europe PMC are permitted fallbacks after an OpenAlex 429.
### Key Entities

- **Search call**: reason, source, query, hit count, number screened, timestamp.
- **Screened work**: work_key, title, year, reason, stance, decision, exclusion reason.
- **Evidence entry**: verified work with identity, cache hash, locator, method, finding, quote, direct, music_domain,
  bearing, limitations.
- **Reason audit**: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict,
  proposed wording, must_answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: >= 8 queries per reason preregistered and run (>= 32 queries, each logged per call).
- **SC-002**: >= 15 hits screened per query (or all hits when fewer), with stance counts per reason reported.
- **SC-003**: Each reason has >= 2 verified opposing or mixed evidence entries with sha256, or an explicit statement that
  none was found.
- **SC-004**: Every reason has a verdict from the fixed set and proposed wording; the claim has a verdict and a single
  strongest counterargument.
- **SC-005**: All three output files parse (JSON / JSONL / CSV) and contain no quote of 15 words or more.

## Assumptions

- Documented defaults (brief): clarify questions are resolved by the brief; no stop for owner input.
- Relevance ranking of the source used defines "top hits".
- Base rates count each screened work once per reason; irrelevant hits count in `screened` only.
- Scratch work lives in the session scratchpad `redteam-c16/`.
- Known-item works the red team knows from prior knowledge (e.g. microtiming-groove experiments) may be added only if
  they also surface through a logged query or a logged known-item lookup.
