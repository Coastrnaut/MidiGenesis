# Feature Specification: Evidence C17-R4, tension targets separable from rhythm and length (RP-105)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-105, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-105 Evidence C17-R4. Reason (narrowed): Because a tonal-tension contour can be
targeted as its own per-bar target for a section of fixed length, so a tension target and duration can be specified as
separate plan fields; the fields are only approximately separable, and only at short lengths (tonal tension, not energy
in general). Matrix: 3 counted, 2 direct (ledger baseline 2/1 is stale). Merge and verify the scout candidate for
C17-R4 (scout-music: Guo et al. MusIAC, EvoMUSART 2022, doi:10.1007/978-3-031-03789-4_22, arXiv 2202.05528), keep the
round-2 corrections (density 0.88 to 0.62 with the token; 0.85 at 8 bars and 0.62 at 16 bars with beam search), update
the argument note and the stale reason-level note. Writes only in lit/C17.json, lit/search-log-C17.jsonl,
lit/screening-C17.csv. Umbrella definitions from specs/rp-001-evidence-round2."

## Context and baseline

Reason C17-R4 (status narrowed) has 3 counted full-text links, 2 direct (matrix, 2026-12-03):

| Work | Directness | Locator |
|---|---|---|
| Herremans and Chew 2019, MorpheuS, doi:10.1109/taffc.2017.2737984 | direct | Sec 5.2; Sec 7.2, Fig. 10 |
| Guo et al. 2020, tension VAE, arxiv:2010.06230 | indirect | Abstract; Table 1, Fig. 2 |
| Ebrahimzadeh et al. 2025, arxiv:2511.19342 | direct | Abstract; Sec 3; Sec 5.1, Tables 1-2; Sec 5.2 |

The ledger baseline for RP-105 (verified 2, direct 1) predates the round-2 review; the matrix shows 3 counted, 2
direct. Reported to the lead, not edited.

Contrary items: Music FaderNets (arxiv:2007.15474, entangled density and arousal), MuseCoco (arxiv:2306.00110, length
attributes met at 71.8% and 65.8%), and Ebrahimzadeh et al. (density accuracy drop under tension control).

Round-2 review: Ebrahimzadeh countable and direct; note "follows; honest"; keep "approximately separable at short
lengths". The reason-level `note` field still says "Only 2 support links" (stale since round 2).

Open candidate: `lit/candidates/scout-music/C17-R4.json`: Guo, Simpson, Kiefer, Magnusson and Herremans 2022,
"MusIAC: An Extensible Generative Framework for Music Infilling Applications with Multi-level Control" (EvoMUSART 2022,
LNCS, doi:10.1007/978-3-031-03789-4_22; arXiv 2202.05528 read), proposed indirect support.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Which PDF cache is authoritative? → A: `docs/pdf/`; `out/paper-cache` is a legacy fallback (standing lead
  decision).
- Q: MusIAC: links or contrary, and which directness? → A: `links`, `indirect` (one worked example; systematic
  adherence testing left to future work by the authors), `"music_domain": true`, pending re-review.
- Q: Is MusIAC independent of MorpheuS and Guo et al. 2020? → A: No; all three come from the Herremans group. The
  note keeps Ebrahimzadeh et al. as the only independent group.
- Q: MusIAC was also merged into `lit/C01.json` (C01-R4) by the C01 agent. Is reuse allowed? → A: Yes, as a distinct
  reason with its own locator (tension tokens, Sec 3.1 and Sec 5.2), not the C01 infilling locator. Reported to the
  lead for bibliography consistency.
- Q: Which version is read? → A: The arXiv copy (open access); the LNCS chapter is the published version of record;
  both IDs recorded, differences noted in `limitations`.
- Q: The stale reason-level `note` ("Only 2 support links")? → A: Implement appends a "Revision 3" sentence with the
  current count statement ("counted 3 + merged pending M") rather than deleting history; the change goes in the trace
  table.
- Q: How is closure counted? → A: Counted links only. R4 has 2 counted direct links, so no `no_direct_search` is
  required.
- Q: Strongest counterevidence? → A: Ebrahimzadeh et al.'s density drop at 16 bars (0.85 to 0.62) and Music FaderNets'
  entanglement; MuseCoco's length-attribute accuracy shows a learned generator does not separate duration
  automatically. Conceded: approximately separable, at short lengths, tonal tension only.
- Q: Are new literature searches required for R4? → A: No; R4 already has 2 counted direct links. Only the identity
  lookups for MusIAC (OpenAlex, Crossref) are logged in `lit/search-log-C17.jsonl`, tagged RP-105.
- Q: Do existing links get `music_domain`? → A: No; only the merged item (standing decision).

- Q: (checklist review 2026-12-03) Do this feature's FRs and SCs also bind the later rounds on C17-R4? → A: No.
  They describe the RP-105 revision-3 task and are judged on the state it handed over (the RP-105 rows of
  `specs/rp-105-c17-r4-evidence/trace.md`). Later changes to C17-R4 came from the independent re-reviews
  (`lit/review-round3-C17.json` to `lit/review-round6-C17.json`) and the red team RP-154 (`lit/redteam-C17.json`) and
  are governed by those files and the RP-134 node budget. In particular: after review round 3 the lead adopted the C17
  directness rule (direct = measured on symbolic music or symbolic music generation), which supersedes the directness
  defaults and alignments of this spec; entries with `merged_from` `redteam-RP-154` or a review file are later-round
  merges, not this feature's; and the 4-sentence `argument_note` limit binds the note this task wrote, while the later
  answered note is governed by the review rounds.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidate verified and merged (Priority: P1)

**Why this priority**: R4 has 3 counted links but two share a group; a further link must not be read as independent
corroboration.

**Independent Test**: MusIAC is in C17-R4 `links` with `revision: 3`, `merged_from: "scout-music"`, `music_domain`, or
logged as dropped in `lit/screening-C17.csv`.

**Acceptance Scenarios**:

1. **Given** verified identity, hash and locator, **When** merged, **Then** all scout fields are kept and
   `revision: 3`, `merged_from` and `music_domain` added.
2. **Given** a failed check, **When** screened, **Then** it is dropped and logged.

### User Story 2 - Argument note (Priority: P1)

**Independent Test**: At most 4 sentences; keeps the round-2 numbers exactly; states that MorpheuS, Guo 2020 and
MusIAC are one group; concedes the density interaction, entanglement and tonal-tension-only scope.

### Edge Cases

- The LNCS DOI resolves to a chapter title differing from the arXiv title: one study if authors and content match;
  logged.
- The cached `arxiv-2202.05528.pdf` hash differs: re-fetch once from arXiv (at least 3 s spacing, 60 s on HTTP 429);
  if it still differs or cannot be read, MusIAC is dropped and logged, and R4 stays at 3 counted links (FR-001 met).
- The locator does not contain the paraphrased finding: corrected from own reading (logged) or dropped.
- Another agent is editing `lit/C17.json`: Phase B waits for "proceed"; RP-102..RP-105 edit serially.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C17-R4 MUST keep at least 3 verified full-text links (target 3, not a cap).
- **FR-002**: The candidate MUST be verified before merging: identity via Crossref and OpenAlex, cached PDF in
  `docs/pdf/` with matching sha256, locator read by the implementer.
- **FR-003**: A merged item MUST keep all scout fields and add `"revision": 3`, `"merged_from": "scout-music"`,
  `"music_domain": true`.
- **FR-004**: Each decision MUST be logged in `lit/screening-C17.csv`; each query in `lit/search-log-C17.jsonl` tagged
  RP-105.
- **FR-005**: The `argument_note` MUST have at most 4 sentences, follow only from counted or newly merged links, keep
  the round-2 numbers verbatim (density adherence 0.88 to 0.62 with the tension token; 0.85 at 8 bars and 0.62 at
  16 bars with beam search), name the group dependence (MorpheuS, Guo 2020 and MusIAC one group; Ebrahimzadeh et al.
  independent) and concede the strongest counterevidence with the same scope wording as the reason text
  ("approximately separable, at short lengths, tonal tension only").
- **FR-006**: The stale reason-level `note` MUST be corrected by appending, with the change in the trace table.
- **FR-007**: Writes MUST be limited to `lit/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv` and this
  feature directory; no git writes, no `.specify/feature.json` edits.
- **FR-008**: Quotes under 15 words; open-access full text only.
- **FR-009**: Merged items remain unreviewed; the feature ends "implemented, awaiting re-review", reporting
  "counted 3 + merged pending M".

### Key Entities

- **Reason C17-R4**: id, text, revised text, status, links, contrary, argument_note, note.
- **Candidate**: scout name, work key, identity fields, locator, finding, directness, music_domain, cache sha256,
  cache file.
- **Screening record**: work key, title, year, stage, decision, reason, claim_reason.
- **Search-log record**: date, source, query, filters, returned, examined, notes (tagged RP-105).
- **Trace row**: field changed, old value, new value, source of the decision (in `trace.md`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 scout candidate decided.
- **SC-002**: The report states "counted 3 + merged pending M" (M at most 1).
- **SC-003**: The note has at most 4 sentences and names at least 2 contrary findings.
- **SC-004**: 0 merged items lack identity check, cache hash or own-read locator.
- **SC-005**: 0 stale count statements left in the reason's `note` without a revision-3 correction.

## Assumptions

- Umbrella definitions of `specs/rp-001-evidence-round2` apply unchanged.
- PDF cache `docs/pdf/`; review-file directness labels win.
- Phase B waits for the lead's "proceed"; ledger baselines are lead-owned (stale RP-105 baseline reported).
