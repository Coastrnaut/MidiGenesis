# Feature Specification: Evidence C07-R1 (commit-time validation detects stale proposals)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-062)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-062 Evidence C07-R1. Reason C07-R1 'Because commit-time validation against the state
a proposal was based on detects proposals invalidated by intervening commits' of claim C07 'Revision-aware edit
contracts can preserve accepted composition state under conflicting proposals.' Priority P1; ledger baseline 3
verified, 0 direct; current lit/C07.json (after f274dff4): 4 counted (Kung-Robinson 1981, Berenson 1995, Gray 1981,
SeraEdit 2026 direct) + MOODS partial. Keep >=3 verified full-text links, >=1 direct; argument note; merge the
scout-contra contrary candidate Bailis et al. 2014 (Coordination Avoidance, VLDB, arXiv 1402.2237, target C07-R1)
after verification; writes only lit/C07.json, lit/search-log-C07.jsonl, lit/screening-C07.csv."

## Context and baseline

Umbrella: `specs/rp-001-evidence-round2` (definitions reused unchanged). Baseline in `docs/lab/paper/lit/C07.json`
(after the review-fix commit f274dff4): C07-R1 status `narrowed`, revised text "commit-time validation against the
state a proposal was based on detects proposals invalidated by intervening commits (lost updates), but only at the
granularity of what is checked". Counted links in `claim-evidence-matrix.csv`: Kung and Robinson 1981 (TODS,
indirect), Berenson et al. 1995 (SIGMOD, indirect), Gray 1981 (VLDB/TR, indirect), SeraEdit (Gao, SoftwareX 2026,
read as the author's R1 manuscript, direct; stale_source refused 20/20 on constructed fingerprint mismatches).
MOODS (Bellini et al., TOCHI 2002) is present but `partial` and not counted (round-2 review: version-derivation
filtering and serialised live edits, not commit-time stale detection). Contrary entries: Berenson (snapshot isolation
anomalies), Ellis and Gibbs 1989, Kleppmann et al. 2019 (merging alternatives), Gray 1981, Agrawal et al. 1987
(contention), Antila et al. 2017 (context only per review). The argument note was rewritten by the lead from the
round-2 review. Scout candidates for this reason: one contrary entry, `lit/candidates/scout-contra/C07.json`
(Bailis et al. 2014, Coordination Avoidance in Database Systems, PVLDB 8(3), arXiv 1402.2237, target C07-R1). No
scout-music, scout-sys or other supporting candidate exists for C07.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Does MOODS count as a direct link for C07-R1? → A: No. It stays `partial` and uncounted for R1 (round-2
  review: version-derivation filtering and serialised live edits, not commit-time stale detection); it remains counted
  for R3. Expected R1 direct count: 1 (SeraEdit).
- Q: Where is the Bailis et al. 2014 candidate recorded? → A: In C07-R1 `contrary` (its `target_reason`), directness
  indirect, with the bearing that whole-state revision checks refuse proposals that would be safe to merge; the
  argument note concedes it as the principled source of the over-refusal cost.
- Q: Must C07-R1 gain a new supporting link? → A: No. It already has 4 counted links and 1 direct; no new supporting
  search is required and the reason is not padded.
- Q: Where are PDFs cached and verified? → A: In the gitignored `docs/pdf/` (lead's brief), sha256 recomputed,
  `cache_file` and `source_url` kept; the ledger's older `out/paper-cache` wording is superseded by the brief.
- Q: May the paper's own X4 experiment appear in the argument note? → A: No. Repository experiments are not literature
  (worker brief); X4 belongs in the argument node RP-124 only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The stale-detection reason survives a hostile "why?" (Priority: P1)

The paper's integration lead needs C07-R1 to rest on at least 3 verified full-text links, at least one honestly
direct, so that a reviewer asking "why should I believe a revision check detects invalidated proposals?" is answered
by checkable studies, with the music-domain evidence stated at its real strength (one single-author study, constructed
fingerprint mismatches, no real intervening commit).

**Why this priority**: C07 is the safety pillar (P4) that the tool claims (C05) depend on; the direct count must be
correct before the argument node RP-124 relies on it.

**Independent Test**: Read `lit/C07.json` reason C07-R1 and the matrix: at least 3 counted full-text links; each
directness value matches the strict definition; at least 1 direct link; MOODS stays partial unless a new reading
supports more.

**Acceptance Scenarios**:

1. **Given** the 4 counted links, **When** the task is done, **Then** each still has identity, cached PDF sha256 and a
   read locator, and the direct count is 1 (SeraEdit) unless a newly verified direct link is added.
2. **Given** MOODS is partial for R1, **When** checked, **Then** it is not counted for R1 and the note does not use it
   as evidence of commit-time detection.

### User Story 2 - The over-refusal counterevidence is merged and answered (Priority: P1)

The lead needs the scout-contra finding (serializable coordination is often unnecessary; invariant-confluence lets
many constraints hold without coordination) verified and recorded as contrary evidence for C07-R1, and conceded or
answered in the argument note as the principled source of the over-refusal cost.

**Why this priority**: The owner's outline rules require counterarguments to be answered; this candidate explains
why whole-state revision checks refuse safe proposals, the cost the claim already concedes.

**Independent Test**: `lit/C07.json` C07-R1 `contrary` contains the Bailis et al. entry with revision 3 and
`merged_from: "scout-contra"`, or the screening file records why it was dropped; the argument note mentions it.

**Acceptance Scenarios**:

1. **Given** the candidate verifies (identity, cached PDF sha256, locator read), **When** merged, **Then** all its
   fields are kept and it is marked unreviewed (awaiting independent re-review).
2. **Given** any check fails, **When** processed, **Then** it is not merged and the reason is logged in the screening
   file.

### User Story 3 - The argument note follows only from counted links (Priority: P2)

The lead needs a note of at most 4 sentences that shows how the counted links jointly entail the narrowed reason and
concedes the strongest counterevidence (granularity, refusal cost, merging alternatives, coordination avoidance).

**Independent Test**: The note names only counted or newly merged works, is 4 sentences or fewer, and names Bailis et
al. (or states why it was dropped).

**Acceptance Scenarios**:

1. **Given** the final link set, **When** the note is rewritten, **Then** it passes the "because" and "why" tests
   and contains a concession or rebuttal.

### Edge Cases

- The Bailis arXiv extended version and the PVLDB version are the same study: recorded once with both IDs, published
  preferred, the read version stated.
- The cached PDF is missing or its hash differs from the candidate's: re-download from the candidate's OA source; if
  still unavailable, drop and log.
- The contrary finding concerns distributed-database throughput, not refusal rates of music edits: its bearing is
  recorded as analogical (indirect) and limited to "whole-state checks over-refuse".
- A search for further direct studies of stale-proposal detection in music editing finds none: no new supporting link
  is required (R1 already has 4 counted, 1 direct), and the search is logged.
- The lead's concurrent edits to `lit/C07.json` change the R1 baseline before Phase B: re-read the file and re-derive
  the baseline before merging.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C07-R1 MUST end with at least 3 verified full-text counted links.
- **FR-002**: Each link's directness MUST follow the umbrella definition (mechanism tested on symbolic music or LLM
  music generation); at least 1 link MUST be direct.
- **FR-003**: Each merged candidate MUST have its identity checked against OpenAlex or Crossref (title, authors, year,
  venue as resolved).
- **FR-004**: Each merged candidate MUST have a cached open-access PDF in `docs/pdf/` whose sha256 is recorded and
  recomputed, and its locator MUST be read by the worker.
- **FR-005**: A merged candidate MUST keep all its fields and gain `"revision": 3` and `"merged_from": "scout-<name>"`;
  works already present under the reason MUST NOT be duplicated.
- **FR-006**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C07.csv`.
- **FR-007**: The `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works and concede or
  answer the strongest counterevidence; it MUST NOT cite repository experiments (X1-X7) or count MOODS for R1.
- **FR-008**: Every query MUST be logged in `lit/search-log-C07.jsonl` and every screening decision in
  `lit/screening-C07.csv`.
- **FR-009**: Writes MUST be limited to `lit/C07.json`, `lit/search-log-C07.jsonl`, `lit/screening-C07.csv` (plus new
  PDFs in the gitignored `docs/pdf/`); no git writes.
- **FR-010**: Merged items MUST stay unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-011**: Quotes MUST be under 15 words; only open-access sources; no paywall bypass.

### Key Entities

- **Reason C07-R1**: text, revised text, status, links, contrary, note, argument note.
- **Link / contrary entry**: work key, identity fields, access, locator, finding, entailment or bearing, directness,
  cache sha256, source URL, revision, merged_from.
- **Screening row**: work key, title, year, stage, decision, reason, claim_reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C07-R1 has 3 or more counted full-text links (current 4; ledger baseline 3).
- **SC-002**: Direct count equals the number of links meeting the strict definition (expected 1: SeraEdit) and is at
  least 1.
- **SC-003**: 1 of 1 scout candidate for C07-R1 is either merged with revision 3 and merged_from, or logged as
  dropped with a reason.
- **SC-004**: The argument note is 4 sentences or fewer and names the strongest counterevidence.
- **SC-005**: 0 merged items lack a verified sha256, an identity check or a read locator.

## Assumptions

- Definitions from `specs/rp-001-evidence-round2` apply (direct, no-direct closure, argument note length, 3 as target).
- Cached PDFs live in `docs/pdf/` (gitignored); the candidate's `cache_file` (`arxiv-1402.2237.pdf`) refers there.
- The independent re-review and `tools/integrate.py` rerun are done by the lead after this feature.
- Implementation (Phase B) waits for the lead's "proceed" because another agent is editing `lit/C07.json`.
