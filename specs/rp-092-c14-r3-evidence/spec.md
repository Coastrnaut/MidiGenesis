# Feature Specification: Evidence C14-R3 (one elite per behaviour region returns diverse alternatives)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-092)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-092 Evidence C14-R3. Reason C14-R3: 'Because keeping one elite per region of a
behaviour/feature space returns diverse alternatives instead of many near-copies of one optimum.' Priority P1; ledger
baseline 2 verified, 0 direct; now 3 counted (Mouret and Clune 2015, Pugh et al. 2016, QDAIF 2024; overlapping authors);
Jonsson et al. 2026 partial. Scout candidates: scout-eval/C14-R3.json (Kulesza and Taskar 2012, Neumann et al. 2019).
No direct music link exists: no_direct_search unless found. X7 tested Pareto vs one score, not the near-duplicate
filter. Writes only lit/C14.json, search-log-C14.jsonl, screening-C14.csv; merged links end awaiting re-review."

## Context and baseline

Umbrella: `specs/rp-001-evidence-round2` (definitions reused unchanged). Baseline in `docs/lab/paper/evidence/literature/C14.json`
(after 560379dd): C14-R3 status `narrowed`. Counted links in `claim-evidence-matrix.csv`: Mouret and Clune 2015
(MAP-Elites, arXiv 1504.04909, indirect), Pugh et al. 2016 (Quality Diversity, Frontiers in Robotics and AI, indirect),
Bradley et al. 2024 (QDAIF, arXiv 2310.13032, creative text; review lowered it to indirect; shares Clune and Stanley
with the first two, so at most two independent sources). Jonsson et al. 2026 (arXiv 2606.09780, QD in sound generation)
is `partial` and uncounted (no non-QD diversity baseline; class coverage largely by construction). Contrary entries:
Pugh et al. (some behaviour characterizations make finding the best harder; diversity depends on a valid behaviour
measure) and Jonsson Sec 3.5 (single-class runs reached higher class scores, with 1/6 of the iterations). The ledger
baseline (2 verified, 0 direct) predates QDAIF; the round-2 review counts 3, 0 direct. The paper's own X7 compared
Pareto selection with one score and did not test a near-duplicate or niche filter. Scout candidates
(`lit/candidates/scout-eval/C14-R3.json`): Kulesza and Taskar 2012 (Determinantal Point Processes for Machine Learning,
FnT ML 5(2-3), arXiv 1207.6083: repulsive set selection; DPP and MMR beat a lead baseline in DUC 2004 summarization;
indirect) and Neumann et al. 2019 (GECCO, arXiv 1811.06804: indicator-based diversity optimization spreads solutions
over a feature space while meeting a quality threshold; indirect). Both cached PDFs are present in `docs/pdf/`.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Does a redundancy-penalty method (DPPs, MMR) support a reason about one elite per behaviour region? → A: Yes,
  partly: the reason's contrast is "diverse alternatives instead of near-copies of one optimum"; Kulesza and Taskar
  support that contrast by set-level repulsion, so its entailment is limited to redundancy suppression and the note does
  not present it as evidence for per-cell elitism. Neumann et al. supports the feature-space spread directly.
- Q: How many queries does the no-direct closure need, and where? → A: At least 6 queries across 2 or more sources
  (OpenAlex plus Crossref or arXiv listing via OpenAlex), covering quality-diversity, MAP-Elites, novelty search and
  diversity-aware selection in symbolic music or LLM music generation; logged in `lit/search-log-C14.jsonl` tagged
  RP-092; earlier C14 queries count only if they meet the same scope.
- Q: Do the author-overlap facts change counting? → A: No; counts stay as reviewed (3 counted), but the note and the
  report state "at most two independent sources" before the merge, and the new links are recorded as independent
  groups only after their author lists are checked against Mouret, Clune, Pugh, Soros and Stanley.
- Q: Where are PDFs cached and verified? → A: In the gitignored `docs/pdf/` (standing lead decision), sha256
  recomputed; `out/paper-cache` is only a legacy fallback.
- Q: Does X7 bear on R3? → A: Only as a scope statement in the note: X7 compared Pareto selection with one score and
  did not test the near-duplicate or niche filter; X7 is never a link.

- Q: How are this task's counts, directness labels and note limit read after later review rounds? (checklist
  review 2026-12-03) → A: They are this task's snapshot. Later rounds changed them: `lit/review-round3-C14.json`
  adopted the C14 directness rule (direct when the reason's own mechanism is tested in music generation or on outputs
  or configurations of an LLM or other learned generative model; recorded in `gaps` as adopted post hoc, with the
  music-only count beside it), which relabelled Jaques et al. (R1), Freitas and Guimaraes (R2), Kapoor et al. (R2) and
  QDAIF (R3) direct and Akhter et al. (R2) indirect; RP-151 red-team merges (`merged_from: "redteam-RP-151"`) and
  review rounds 4-6 added links and rewrote the argument notes past 4 sentences under the RP-131 word budget. Review
  files are read last-wins per reason and work_key and govern the paper's state as `tools/integrate.py` builds it;
  this task's FR/SC are judged on its own merge. A merged link counts as unreviewed while no review-round file holds a
  verdict for its reason and work_key; `revision: 3` plus `merged_from` mark it as merged by this task. For the
  4-sentence limit a sentence is text ending in '.', '?' or '!' followed by a space or the end of the note;
  abbreviations (et al., e.g.) and decimals do not end a sentence.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The diversity reason gains independent support (Priority: P1)

The integration lead needs C14-R3 to rest on verified evidence from more than one research group that selecting by
region or with a redundancy penalty returns distinct alternatives, because the three counted links come from
overlapping authors.

**Why this priority**: The review counts at most two independent sources for R3 and no direct music link; independent
groups (Kulesza and Taskar; Neumann et al.) address the independence gap.

**Independent Test**: C14-R3 `links` include the verified candidates with revision 3, `merged_from: "scout-eval"` and
`music_domain: false`, or the screening file records why they were dropped.

**Acceptance Scenarios**:

1. **Given** each candidate verifies (identity, sha256, locator read), **When** merged, **Then** all its fields are
   kept and it is marked unreviewed.
2. **Given** the DPP evidence concerns redundancy penalties rather than behaviour-space cells, **When** merged, **Then**
   its entailment states that it supports the redundancy-suppression half of the reason, not per-cell elitism.

### User Story 2 - The missing direct evidence is closed honestly (Priority: P1)

The lead needs either a verified direct link (niche or redundancy-aware selection tested on symbolic music or LLM music
generation) or a logged no-direct closure, so the paper does not imply music-domain support it lacks.

**Independent Test**: C14-R3 has a direct link, or a one-line `no_direct_search` with at least 6 logged queries across
2 or more sources tagged RP-092 in `lit/search-log-C14.jsonl`.

**Acceptance Scenarios**:

1. **Given** the searches find no direct study, **When** closed, **Then** `no_direct_search` names the query families
   and sources, and the screening file lists the examined near-misses (for example Jonsson et al., sound synthesis).

### User Story 3 - The argument note concedes measure validity and X7's scope (Priority: P2)

**Independent Test**: The note is 4 sentences or fewer, cites only counted or newly merged works, states the author
overlap, concedes that diversity depends on a valid behaviour or similarity measure, and says X7 did not test this
filter.

**Acceptance Scenarios**:

1. **Given** the final link set, **When** the note is rewritten, **Then** it passes the "because" and "why" tests and
   does not use Jonsson et al. (partial) as support.

### Edge Cases

- Kulesza and Taskar is a monograph read as the arXiv author version: identity is resolved via Crossref for DOI
  10.1561/2200000044 and the arXiv ID; the locator names PDF pages.
- Neumann et al. was read as arXiv v1, not the GECCO version: recorded as preprint of the published paper, both IDs.
- The DPP gains over MMR are small and no quality-only top-k baseline isolates redundancy suppression: stated in
  `limitations`; the note does not overstate it.
- A direct study appears in the search but is abstract-only: recorded `access: "abstract_only"`, provisional and not
  counted; the no-direct closure still applies.
- A cached PDF hash differs or is missing: re-download from the open-access source into `docs/pdf/`; else drop and log.
- Concurrent edits change the R3 baseline before Phase B: re-read `lit/C14.json` before merging.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C14-R3 MUST keep at least 3 verified full-text counted links (current 3); closure is reported on counted
  links only and merged links end awaiting re-review.
- **FR-002**: Directness MUST follow the umbrella definition; review labels win; QDAIF stays indirect in this task (the round-3 review later
  relabelled it direct under the C14 rule; see Clarifications).
- **FR-003**: Each merged candidate MUST have its identity checked against OpenAlex or Crossref.
- **FR-004**: Each merged candidate MUST have a cached open-access PDF in `docs/pdf/` with recomputed sha256 and a
  locator read by the worker.
- **FR-005**: A merged candidate MUST keep all its fields and gain `"revision": 3`, `"merged_from": "scout-eval"` and
  `"music_domain": false` (or true if the text shows music); no duplicates.
- **FR-006**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C14.csv`.
- **FR-007**: If no direct link exists after the search, `no_direct_search` MUST be a one-line string, with the full
  trail (at least 6 queries across 2 or more sources) in `lit/search-log-C14.jsonl` tagged RP-092.
- **FR-008**: The `argument_note` MUST be 4 sentences or fewer, cite as support only counted or newly merged works,
  state the author overlap, concede the behaviour-measure dependence and say that X7 did not test this filter.
- **FR-009**: Every query and screening decision MUST be logged.
- **FR-010**: Writes MUST be limited to `lit/C14.json`, `lit/search-log-C14.jsonl`, `lit/screening-C14.csv` (plus new
  PDFs in the gitignored `docs/pdf/`); no git writes; `.specify/feature.json` is not written.
- **FR-011**: Quotes under 15 words; open access only; no paywall bypass.

### Key Entities

- **Reason C14-R3**: text, revised text, status, links, contrary, note, argument note, no_direct_search.
- **Link / contrary entry**: identity fields, access, locator, finding, entailment or bearing, directness,
  music_domain, cache sha256, source URL, revision, merged_from.
- **Screening row**: work_key, title, year, stage, decision, reason, claim_reason (columns of
  `lit/screening-C14.csv`); a dropped candidate has decision `exclude` and the failed check in `reason`.
- **Search-log line**: date, source, query, filters, returned, examined, notes (the notes start with the task tag).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C14-R3 keeps 3 or more counted links and gains up to 2 links awaiting re-review from groups independent
  of Mouret, Clune, Pugh and Stanley.
- **SC-002**: Either 1 or more direct links, or a no-direct closure with at least 6 queries across 2 or more sources.
- **SC-003**: 2 of 2 scout candidates are merged with revision 3, merged_from and music_domain, or logged as dropped.
- **SC-004**: The argument note is 4 sentences or fewer and contains the measure-validity concession and the X7 scope
  statement.
- **SC-005**: 0 merged items lack a verified sha256, an identity check or a read locator.

## Assumptions

- Definitions from `specs/rp-001-evidence-round2` apply.
- Cached PDFs live in `docs/pdf/` (gitignored); `out/paper-cache` is only a legacy fallback.
- The independent re-review and `tools/integrate.py` rerun are done by the lead.
- Phase B waits for the lead's "proceed" because another agent is editing `lit/C14.json`.
