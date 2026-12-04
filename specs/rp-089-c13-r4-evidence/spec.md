# Feature Specification: Evidence C13-R4 (uncertainty and missingness change interpretation)

**Feature Branch**: none (research ledger task RP-089; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-089 "Evidence C13-R4" (kind evidence, priority P1) from
`docs/lab/paper/ledger.json`, under the umbrella work package `specs/rp-001-evidence-round2` (RP-WP1). Claim C13:
"Symbolic metrics are diagnostics rather than universal musical-quality measures." Reason C13-R4 (unchanged):
"Because uncertainty and missingness change interpretation."

## Context and baseline

- Ledger baseline: 2 verified links, 0 direct. Progress after round 2: 3 counted links (Agarwal et al. 2021, indirect;
  Sterne et al. 2009, indirect; Urbano et al. 2011 ISMIR, direct for uncertainty only), argument note judged "sound".
- Round-2 claim comment: R4 missingness evidence is non-music. No contrary entries recorded; Urbano 2011 notes that
  significant differences never reversed sign (stated in its counterevidence field).
- Unreviewed scout candidates (revision 3) in `lit/candidates/scout-eval/C13-R4.json`: Urbano, Schedl and Serra 2013
  "Evaluation in Music Information Retrieval" (confidence intervals for evaluation scores; filed direct), Yin et al.
  2023 "Deep learning's shallow gains" (Bayesian tests show graded evidence, including evidence for no difference;
  filed direct), Madaan et al. 2024 "Quantifying Variance in Evaluation Benchmarks" (seed variance in LLM benchmarks;
  indirect). None addresses missingness.

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-001-evidence-round2` (not re-asked): direct = mechanism tested on symbolic music
or LLM music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note
at most 4 sentences; 3 links is a target, not a cap.

Standing lead decisions (recorded, not re-asked):

- PDF cache is `docs/pdf/`; `out/paper-cache` is only a legacy fallback (the ledger acceptance text still names it).
- Directness labels in the round-2 review files win over worker fields; C13 keeps the umbrella definition of
  "direct". Every merged link also gets `"music_domain": true/false`.
- `no_direct_search` is a one-line string; the full query trail goes in `lit/search-log-C13.jsonl`, tagged RP-089.
- The reviewer checklist (`checklists/evidence.md`) stays open for the independent reviewer; when implement flags it,
  note it and proceed.
- `lit/C13.json` was updated by the review-fix pass (commit f274dff4); re-read it immediately before any edit.
- Closure counts only reviewed (counted) links; merged links end "awaiting re-review". Audit trace tables stay inside
  this feature directory.

Resolved autonomously with documented defaults (no owner questions asked):

- Q: Should implement search for music-domain missingness evidence, since no scout candidate covers it? → A: Yes, one
  bounded search of at least 6 logged queries over 2 or more sources (OpenAlex, Crossref) for missing or undefined
  metric values in music evaluation; a hit is merged only after full verification; if none, the gap is recorded as a
  one-line `missingness_gap` note on the reason (not `no_direct_search`, since R4 has a counted direct link).
- Q: What directness does Urbano, Schedl and Serra 2013 get? → A: Proposed direct with `music_domain: true`, matching
  the round-2 label for Urbano et al. 2011 (MIR evaluation methodology); limitations state retrieval, not generation;
  the re-review label wins.
- Q: Is Yin et al. admissible when its uncertainty concerns listener ratings, not symbolic metrics? → A: Yes, proposed
  direct (symbolic music generation evaluation) with that limit stated in `limitations`; the note must not say it
  concerns metric values.
- Q: How is a work linked under both C13-R1 and C13-R4 (Urbano 2013, Yin et al.)? → A: Separately per reason, each with
  its own locator and finding (R4: Sec. 4.1 confidence intervals; Bayesian testing pages), as the scout entries give.
- Q: Which counterevidence does the note concede? → A: Urbano et al. 2011: properly tested significant differences
  never reversed sign, so the reason concerns untested point comparisons; plus the missingness domain gap.
- Q (checklist review 2026-12-03): Do later review rounds change this feature's targets? → A: No. Review rounds 3-5
  (`lit/review-round3-C13.json`..`review-round5-C13.json`), `lit/review-rereview-C04-C05-C06-C10-C11-C12-C13-C14.json`
  and the RP-150 red-team merges (`merged_from: "redteam-RP-150"`) later relabelled directness, replaced the
  true/false `music_domain` with a descriptive domain string (round 3: state the domain wherever the work is cited),
  moved or added entries and revised the argument note (`argument_note_revision`). The counts, placements and labels in
  this spec are this feature's revision-3 snapshot; FR-001/FR-002 are judged on the reviewed state the lead's
  `tools/integrate.py` produces. The 4-sentence `argument_note` limit applies to the note as first written by this
  feature; later revisions and red-team merges are governed by their review files.
- Q (checklist review 2026-12-03): Is every candidate decision logged, or only drops? → A: Every candidate decision
  (merge to links, merge to contrary, drop) gets one row in `lit/screening-C13.csv` whose `reason` names this
  feature's RP ID, and every registry call gets one line in `lit/search-log-C13.jsonl` whose `notes` name the RP ID.
- Q (checklist review 2026-12-03): How is SC-003 checked from recorded fields alone? → A: A merged entry (link or
  contrary) passes when it has a resolved identifier (`doi`, `openalex` or `arxiv`), `cache_file`, `cache_sha256`,
  `source_url`, a non-empty `locator` and `finding`, and a `music_domain` value (true/false as first written, or the
  descriptive string later review rounds substituted); merged contrary entries also carry `bearing`. The hash is
  confirmed by recomputing the sha256 of `docs/pdf/<cache_file>`; the decision is the RP-tagged screening row.
- Q (checklist review 2026-12-03): What if every candidate fails verification? → A: Nothing is merged; each candidate
  gets a logged drop; the reason keeps its counted links (3, so FR-001 and FR-002 still hold) and the note may not cite
  a dropped work; the feature still closes as implemented.
- Q (checklist review 2026-12-03): What if OpenAlex is unavailable? → A: The OpenAlex key is sent only as a bearer
  header and never printed or written; on HTTP 429 no keyless or anonymous OpenAlex call is made; identity checks and
  searches fall back to Crossref, DataCite, the arXiv API or Europe PMC, and the 429 is logged in
  `lit/search-log-C13.jsonl`.
- Q (checklist review 2026-12-03): What counts as "missingness in music evaluation" for the search? → A: A work is
  relevant if it measures or discusses metric values that are undefined or not computable for some pieces, generated
  outputs missing or excluded from aggregates, or missing reference annotations that change evaluation scores; work
  on annotation cost, imputation outside evaluation or general audio datasets is off-topic (logged as exclude).
- Q (checklist review 2026-12-03): What if a relevant hit has no lawful open-access full text? → A: It is screened
  and excluded with reason "no OA full text" (or excluded at abstract stage if off-topic); it may be named in
  `missingness_gap` as a lead only, never as a link.
- Q (checklist review 2026-12-03): Is a contrary work met during the search merged? → A: It is screened and logged; it
  is merged into `contrary` only after the three FR-003 checks; otherwise it stays a screening row for the lead.
- Q (checklist review 2026-12-03): How is SC-006 counted and SC-004 judged? → A: SC-006 counts lines of
  `lit/search-log-C13.jsonl` whose `notes` name "RP-089 missingness", grouped by `source`. SC-004 is met when the note
  says either that the missingness half rests on non-music evidence or names the music work that supports it.
- Q (checklist review 2026-12-03): Why does `missingness_gap` exist although McFee et al. 2016 was merged? → A: The
  round-3 review (`lit/review-round3-C13.json`) moved McFee et al. 2016 (incomplete reference annotations) to context,
  not a counted link, and the round-3 pass added 4 Crossref queries; the gap note records both (FR-009's "otherwise"
  branch applies to the reviewed state).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason's evidence is complete and verified (Priority: P1)

The integration lead needs C13-R4 to rest on at least 3 verified full-text links covering both halves of the reason
(uncertainty and missingness), every scout candidate merged after verification or dropped with a logged reason, so
that a reviewer asking "why report intervals and missing values with every metric?" gets checkable evidence and an
honest statement of where the music-domain evidence stops.

**Why this priority**: The paper reports metric comparisons with intervals and missing-metric counts (X6 reports 39 of
110 metrics measurable); this reason justifies that practice.

**Independent Test**: Read `lit/C13.json` reason C13-R4: every link has identity, full_text access, locator,
paraphrase, directness, `music_domain` (merged), sha256 and source URL; all 3 scout candidates appear as link,
contrary or logged drop; the note states whether missingness has music-domain support.

**Acceptance Scenarios**:

1. **Given** a verified candidate supporting the uncertainty half in music evaluation (Urbano 2013, Yin et al.),
   **When** merged, **Then** it enters links with `revision: 3`, `merged_from: "scout-eval"`, `music_domain: true`.
2. **Given** a candidate whose evidence concerns listener-rating uncertainty rather than metric uncertainty (Yin et
   al.), **When** merged, **Then** its `limitations` say so and the note does not overstate it.
3. **Given** no candidate addresses missingness, **When** the note is written, **Then** it states that missingness
   support remains non-music (Sterne et al.).
4. **Given** a candidate failing verification, **When** screened, **Then** it is dropped with a logged reason.

### User Story 2 - The argument note follows only from counted evidence (Priority: P1)

**Independent Test**: At most 4 sentences; names only counted or newly merged links; concedes the strongest
counterevidence (properly tested differences are stable) and the missingness gap.

**Acceptance Scenarios**:

1. **Given** the merged evidence, **When** the note is rewritten, **Then** it passes the "why?" and "because" tests for
   both halves of the reason or says which half rests on non-music evidence.

### Edge Cases

- The same work is offered for C13-R1 and C13-R4 (Urbano 2013, Yin et al.): it may be linked under both reasons only
  with a distinct locator and finding for each.
- A scout's "direct" label for MIR retrieval methodology (Urbano 2013): directness follows the umbrella definition
  (mechanism tested on symbolic music or LLM music generation); the entry records `music_domain` separately.
- No missingness candidate exists: a bounded missingness search runs (see Clarifications); if it finds nothing
  verifiable, the note concedes the gap; a direct-link search is not required because R4 already has a counted direct
  link (Urbano 2011).
- Concurrent edits to `lit/C13.json`: wait for "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C13-R4 MUST end with at least 3 verified full-text links (currently 3 counted).
- **FR-002**: C13-R4 MUST keep at least 1 direct link (currently 1, Urbano 2011).
- **FR-003**: Every scout candidate for C13-R4 MUST be verified before merging: identity via OpenAlex or Crossref,
  cached PDF in `docs/pdf` with sha256 recomputed, locator read.
- **FR-004**: Verified candidates MUST be merged by bearing with `revision: 3`, `merged_from: "scout-eval"`,
  `music_domain`; no duplicates within R4; no work in both lists.
- **FR-005**: Drops logged in `screening-C13.csv`; verification queries in `search-log-C13.jsonl`, tagged RP-089.
- **FR-006**: The `argument_note` MUST be at most 4 sentences, follow only from counted or newly merged links, concede
  the strongest counterevidence and state the missingness domain gap.
- **FR-009**: A bounded missingness search (at least 6 logged queries over 2 or more sources) MUST run; a verified hit
  is merged like a scout candidate; otherwise a one-line `missingness_gap` note is added to the reason.
- **FR-007**: Merged links stay unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-008**: Writes limited to `lit/C13.json`, `search-log-C13.jsonl`, `screening-C13.csv`, new PDFs in `docs/pdf/`
  and this feature directory; no git writes; quotes under 15 words; open access only; OpenAlex key only as bearer
  header.

### Key Entities

- **Reason C13-R4**: text, links, contrary (empty), argument note.
- **Scout candidate** and **verification record**: as in the umbrella spec.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 scout candidates end as merged link, merged contrary or logged drop.
- **SC-002**: C13-R4 has at least 3 counted (reviewed) full-text links and at least 1 counted direct link; merged
  links are reported separately as awaiting re-review.
- **SC-006**: The missingness search logs at least 6 queries over 2 or more sources, tagged RP-089.
- **SC-003**: 0 merged entries lack identity, locator, sha256, source URL or `music_domain`.
- **SC-004**: The note has at most 4 sentences and states the missingness gap.
- **SC-005**: 0 writes outside the allowed files.

## Assumptions

- The lead's "proceed" gates implementation.
- Direct = mechanism tested on symbolic music or LLM music generation.
- `tools/integrate.py` is rerun by the lead.
