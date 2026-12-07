# Feature Specification: Evidence C14-R1 (musically relevant objectives can conflict)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-090)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-090 Evidence C14-R1. Reason C14-R1 of claim C14 'Pareto search can retain distinct
tradeoffs better than an unqualified single score.' Revised reason: 'Because musically relevant objectives can conflict
(shown for constructed harmonization objectives and for likelihood versus music-theory rewards); in the paper's own X7
the five MidiGenesis objectives conflicted only weakly on real candidates (median |rho| <= 0.22).' Priority P1; ledger
baseline 2 verified, 0 direct. Counted: Freitas and Guimaraes 2011, Jaques et al. 2017; Cideron et al. 2024 partial,
uncounted. Scout candidates: lit/candidates/scout-eval/C14-R1.json (MetaCompose 2017, Wu et al. 2026, Caccia et al.
2020). Writes only lit/C14.json, lit/search-log-C14.jsonl, lit/screening-C14.csv; no git writes. Merged links end
awaiting re-review; closure counts only reviewed (counted) links."

## Context and baseline

Umbrella: `specs/rp-001-evidence-round2` (definitions reused unchanged). Baseline in `docs/lab/paper/evidence/literature/C14.json`
(after the review-fix commit 560379dd): C14-R1 status `narrowed`. Counted links in `claim-evidence-matrix.csv`:
Freitas and Guimaraes 2011 (Zenodo 849964, constructed harmonization objectives, indirect) and Jaques et al. 2017
(Sequence Tutor, arXiv 1611.02796, likelihood versus music-theory reward, indirect). Cideron et al. 2024 (arXiv
2410.06084) is present but `partial` and not counted (round-2 review: a quality-diversity trade-off among generator
settings, not a conflict between per-candidate objectives). Contrary entries: Akhter et al. 2024 (joint optimum gives
a one-point front), Kapoor et al. 2025 (objectives that look competing often do not conflict), Cideron (the front can
move), and the paper's own X7 (repository experiment, never literature): within a brief the five objectives were nearly
uncorrelated (median |rho| <= 0.22; largest chord-tone vs groove, median rho -0.22) and a median 8 of 10 candidates
were nondominated (`docs/lab/paper/experiments.md` X7). Scout candidates for this reason
(`lit/candidates/scout-eval/C14-R1.json`): Scirea et al. 2017 MetaCompose (GPEM 18(4), proposed direct), Wu et al. 2026
(ICLR, arXiv 2511.17879, melody-to-chord RL post-training, proposed direct, partly contrary), Caccia et al. 2020
Language GANs Falling Short (ICLR, arXiv 1811.02549, text, proposed indirect). All three cached PDFs are present in
`docs/pdf/`.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Is MetaCompose a direct link, given that it asserts rather than measures objective conflict? → A: Proposed
  direct (multiobjective selection over music-theory objectives in symbolic melody generation, `music_domain: true`),
  with "conflict asserted by design, not measured" in `limitations`; the independent reviewer's label wins. While any
  direct candidate (MetaCompose or Wu et al.) verifies, no `no_direct_search` is added; if all direct candidates fail
  verification, the no-direct closure (6+ queries, 2+ sources) is required.
- Q: Does Wu et al. 2026 go to `links` or `contrary`? → A: `links` (its central finding: optimizing harmonic
  coherence alone collapsed chord diversity in symbolic accompaniment), with the combined-reward result recorded in
  `counterevidence` and conceded in the note; it is not duplicated in `contrary`.
- Q: How is Caccia et al. (temperature-controlled quality-diversity trade-off in text) treated? → A: Merged to `links`
  if it verifies, `music_domain: false`, indirect, with its entailment stating that it is a set-level trade-off among
  sampler settings, the same limit the review gave Cideron (partial); the note does not use it as per-candidate
  conflict evidence.
- Q: Where are PDFs cached and verified? → A: In the gitignored `docs/pdf/` (standing lead decision), sha256
  recomputed, `cache_file` and `source_url` kept; `out/paper-cache` is only a legacy fallback and the ledger's
  `out/paper-cache` wording is superseded.
- Q: How does the paper's own X7 enter this reason? → A: Only as conceded counterevidence in the argument note and the
  existing `contrary` entry (median |rho| <= 0.22; median 8 of 10 nondominated), never as a link or count; the note
  claims that musical objectives *can* conflict, not that MidiGenesis's objectives do.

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

### User Story 1 - The conflict reason gains music-domain support (Priority: P1)

The paper's integration lead needs C14-R1 to rest on verified full-text evidence that objectives relevant to symbolic
music actually conflict, so that a reviewer asking "why believe musical objectives conflict?" is answered by checkable
studies, ideally at least one in symbolic music generation.

**Why this priority**: R1 has only 2 counted links and 0 direct; without conflict the claim's premise fails, and C14
is the claim the paper's own X7 already weakens.

**Independent Test**: Read `lit/C14.json` reason C14-R1: the counted links plus the newly merged links (revision 3,
`merged_from`) each have identity, cached PDF sha256 and a read locator; directness follows the strict definition.

**Acceptance Scenarios**:

1. **Given** the three scout candidates, **When** each is verified (identity, sha256, locator read), **Then** it is
   merged into C14-R1 `links` (or `contrary` if its finding opposes the reason) with revision 3 and `merged_from`, or
   dropped with a logged reason.
2. **Given** merged links are unreviewed, **When** the feature ends, **Then** the reason's counted total stays 2 until
   the independent re-review, and the feature reports "implemented, awaiting re-review".

### User Story 2 - The paper's own weak-conflict result is stated honestly (Priority: P1)

The lead needs the argument note to concede that X7 found near-zero correlations among the five MidiGenesis objectives (median |rho| <= 0.22, read as neither conflict nor agreement), so
the reason claims only that musical objectives *can* conflict, not that MidiGenesis's do.

**Why this priority**: The round-2 review rejected the earlier "untested" wording; the lead requires C14 to state X7
honestly.

**Independent Test**: The note is 4 sentences or fewer, cites only counted or newly merged works as support, and names
X7 (median |rho| <= 0.22, median 8 of 10 nondominated) as the paper's own counterevidence, never as a link.

**Acceptance Scenarios**:

1. **Given** the final link set, **When** the note is rewritten, **Then** it passes the "because" and "why" tests and
   concedes X7 and the strongest literature counterevidence (joint optima; conflict that moves with the method).

### User Story 3 - Partial or method-dependent conflict is recorded at its real strength (Priority: P2)

The lead needs Wu et al. (conflict under single-objective RL, resolved by a combined objective) and Caccia et al.
(temperature-controlled quality-diversity trade-off, like Cideron's set-level trade-off) recorded with their limits so
the reviewer can count or reject them without re-reading.

**Independent Test**: Each merged entry's `limitations` and `counterevidence` fields state the limit; `music_domain` is
set on every merged link.

**Acceptance Scenarios**:

1. **Given** a candidate whose conflict is set-level or method-dependent, **When** merged, **Then** that limit is
   stated in its fields and the note does not use it as evidence of per-candidate conflict.

### Edge Cases

- MetaCompose asserts conflict by design rather than measuring it: recorded with that limit; directness set by the
  strict definition, and the reviewer's label wins.
- A candidate's cached PDF hash differs from the recorded one or is missing: re-download from its open-access source
  into `docs/pdf/`; if still unavailable, drop and log.
- The author-manuscript pagination of MetaCompose differs from the journal: the locator names manuscript pages.
- Wu et al. is partly contrary: kept in `links` with its counterevidence recorded, because its central finding (one
  objective alone collapsed the other) supports the reason; the combined-objective result is conceded.
- Every direct candidate fails verification: `no_direct_search` is added as a one-line string and the full query trail
  (at least 6 queries across 2 or more sources) goes to `lit/search-log-C14.jsonl` tagged RP-090.
- Concurrent edits to `lit/C14.json` change the R1 baseline before Phase B: re-read the file and re-derive the
  baseline before merging.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C14-R1 MUST end with at least 3 verified full-text links (counted plus newly merged); closure is reported
  on counted links only, so the feature ends awaiting re-review.
- **FR-002**: Each link's directness MUST follow the umbrella definition (mechanism tested on symbolic music or LLM
  music generation); directness labels in the round-2 review files win over worker fields.
- **FR-003**: Each merged candidate MUST have its identity checked against OpenAlex or Crossref (title, authors, year,
  venue as resolved).
- **FR-004**: Each merged candidate MUST have a cached open-access PDF in `docs/pdf/` whose sha256 is recomputed and
  recorded, and its locator MUST be read by the worker.
- **FR-005**: A merged candidate MUST keep all its fields and gain `"revision": 3`, `"merged_from": "scout-eval"` and
  `"music_domain": true|false`; works already present under the reason MUST NOT be duplicated.
- **FR-006**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C14.csv`.
- **FR-007**: The `argument_note` MUST be 4 sentences or fewer, cite as support only counted or newly merged works,
  and concede the strongest counterevidence, including the paper's own X7 weak-conflict result, which MUST NOT be
  counted as a link.
- **FR-008**: If no direct link remains after verification, `no_direct_search` MUST be a one-line string, with the full
  trail (at least 6 queries across 2 or more sources) in `lit/search-log-C14.jsonl` tagged RP-090.
- **FR-009**: Every query MUST be logged in `lit/search-log-C14.jsonl` and every screening decision in
  `lit/screening-C14.csv`.
- **FR-010**: Writes MUST be limited to `lit/C14.json`, `lit/search-log-C14.jsonl`, `lit/screening-C14.csv` (plus new
  PDFs in the gitignored `docs/pdf/`); no git writes; `.specify/feature.json` is not written.
- **FR-011**: Quotes MUST be under 15 words; only open-access sources; no paywall bypass.

### Key Entities

- **Reason C14-R1**: text, revised text, status, links, contrary, note, argument note, optional no_direct_search.
- **Link / contrary entry**: work key, identity fields, access, locator, finding, entailment or bearing, directness,
  music_domain, cache sha256, source URL, revision, merged_from.
- **Screening row**: work key, title, year, stage, decision, reason, claim_reason.
- **Search-log line**: date, source, query, filters, returned, examined, notes (tagged RP-090).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C14-R1 has 3 or more verified full-text links in total (2 counted now plus up to 3 merged); the report
  states counted and awaiting-re-review numbers separately.
- **SC-002**: At least 1 merged link is direct (symbolic music), or a `no_direct_search` closure with at least 6
  queries across 2 or more sources is recorded.
- **SC-003**: 3 of 3 scout candidates are either merged with revision 3, merged_from and music_domain, or logged as
  dropped with a reason.
- **SC-004**: The argument note is 4 sentences or fewer and names X7's weak-conflict result and the strongest
  literature counterevidence.
- **SC-005**: 0 merged items lack a verified sha256, an identity check or a read locator.

## Assumptions

- Definitions from `specs/rp-001-evidence-round2` apply (direct, no-direct closure, argument note length, 3 as target).
- Cached PDFs live in `docs/pdf/` (gitignored); the ledger's `out/paper-cache` wording is superseded (legacy fallback).
- The independent re-review and `tools/integrate.py` rerun are done by the lead after this feature.
- Implementation (Phase B) waits for the lead's "proceed" because another agent is editing `lit/C14.json`.
