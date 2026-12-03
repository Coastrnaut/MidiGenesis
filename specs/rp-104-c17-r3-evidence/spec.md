# Feature Specification: Evidence C17-R3, section seams generated from both sides and checked (RP-104)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-104, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-104 Evidence C17-R3. Reason (narrowed): Because section seams can be generated
conditioned on both neighbouring sections and tested for fit, and real songs mark boundaries with checkable harmonic
conventions. Matrix: 3 counted, 1 direct (ledger baseline 2/0 is stale). Merge and verify the scout candidates for
C17-R3 (scout-hci: Tan et al. 2022 melody infilling with structural context, Huang et al. AI Song Contest 2020;
scout-music: Temperley 2011 cadential IV, Dai et al. 2021 hierarchical structure, Nobile 2022 teleology, Dahale et
al. 2022 drum fills, de Clercq 2017 ambiguity as contrary), update the argument note. Writes only in lit/C17.json,
lit/search-log-C17.jsonl, lit/screening-C17.csv. Umbrella definitions from specs/rp-001-evidence-round2."

## Context and baseline

Reason C17-R3 (status narrowed) has 3 counted full-text links, 1 direct (matrix, 2026-12-03):

| Work | Matrix directness | `C17.json` directness | Locator |
|---|---|---|---|
| Chang et al. 2021, variable-length infilling, arxiv:2108.05064 | indirect | direct | Sec 1; Tables 2-3 |
| Dai, Zhang and Dannenberg 2020, arxiv:2010.07518 | indirect | indirect | Sec 5 |
| Pati, Lerch and Hadjeres 2019, arxiv:1907.01164 | direct | direct | Sec 1-4, Table 2, Sec 4.6, Fig. 9 |

The ledger baseline for RP-104 (verified 2, direct 0) predates the round-2 review; the matrix shows 3 counted, 1
direct. Ledger baselines are lead-owned; the discrepancy is reported, not edited.

No contrary items are recorded for R3. `dropped_links` holds Music SketchNet (revision 2).

Round-2 review: Pati et al. countable and direct; the note's null listener result is stated correctly; verdict
"follows; honest".

Open candidates (7 entries, 6 support and 1 contrary):

- `lit/candidates/scout-hci/C17-R3.json`: Tan, Su and Yang 2022, "Melody Infilling with User-Provided Structural
  Context" (arxiv:2210.02829, proposed direct); Huang et al. 2020, "AI Song Contest: Human-AI Co-Creation in
  Songwriting" (arxiv:2010.05388, ISMIR 2020, proposed indirect).
- `lit/candidates/scout-music/C17-R3.json`: Temperley 2011, "The Cadential IV in Rock" (MTO 17(1),
  doi:10.30535/mto.17.1.8, proposed direct); Dai, Jin, Gomes and Dannenberg 2021, "Controllable Deep Melody Generation
  via Hierarchical Music Structure Representation" (ISMIR 2021, doi:10.5281/zenodo.5625667, arXiv 2109.00663,
  proposed direct); Nobile 2022, "Teleology in Verse-Prechorus-Chorus Form, 1965-2020" (MTO 28(3),
  doi:10.30535/mto.28.3.8, indirect); Dahale et al. 2022, "Generating Coherent Drum Accompaniment With Fills And
  Improvisations" (arxiv:2209.00291, indirect); de Clercq 2017, "Embracing Ambiguity in the Analysis of Form in
  Pop/Rock Music, 1982-1991" (MTO 23(3), doi:10.30535/mto.23.3.4, contrary).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Which PDF cache is authoritative? → A: `docs/pdf/`; `out/paper-cache` is a legacy fallback (standing lead
  decision).
- Q: Which directness label wins? → A: Review-file labels (matrix) win: Chang et al. is aligned to `indirect` in
  `C17.json` and the change recorded in `specs/rp-104-c17-r3-evidence/trace.md`. For candidates, directness is set by
  own reading against the umbrella definition (mechanism tested on symbolic music): two-sided seam generation tested
  for fit, or a boundary convention checked on generated symbolic output, is direct; corpus or analytical statistics
  alone are indirect (consistent with Dai 2020 Sec 5 being indirect). Default labels: Tan et al. direct; Dai et al.
  2021 direct (a structure-conditioned generator's section-end tonic rate is checked against data); Temperley
  indirect (overriding the scout's `direct`); Nobile, Dahale et al. and Huang et al. indirect.
- Q: Dai et al. 2021 already appears in `lit/C01.json` (C01-R1, `doi:10.5281/zenodo.5574609`, bibkey
  Dai2021controllable) under a different Zenodo DOI than the scout's `doi:10.5281/zenodo.5625667`. How is it keyed? →
  A: One study. Implement resolves both DOIs (DataCite) and keys the C17 record by the DOI that resolves to this paper,
  recording the other in `limitations`; any C01/C17 key mismatch is reported to the lead (the bibliography is
  lead-owned).
- Q: Are Dai 2020 and Dai 2021 independent? → A: No; same group (Dannenberg lab), POP909-based. The note says so.
- Q: Does the AI Song Contest study pass the why test for R3? → A: Only for its two-sided bridging (one team bridged
  sections through per-section latent spaces) and the reported need to stitch sections by hand; if own reading shows
  the finding bears only on the need for coordination (R1), it is dropped from R3 with the reason "better fit C17-R1,
  noted for the lead", not moved.
- Q: Where does de Clercq go? → A: `contrary`, with a `bearing`, `"music_domain": true`.
- Q: How is closure counted? → A: Counted links only: "counted 3 + merged pending M". R3 has 1 counted direct link
  (Pati et al.), so no `no_direct_search` is required.
- Q: Strongest counterevidence? → A: Pati et al.'s null listener result (two-sided inpainting not preferred over
  baselines), then de Clercq (boundary ambiguity, about 77% boundary and 67% label agreement, cited figures), Temperley
  (41% of songs have no sectional cadence) and Nobile (after 1991 texture often replaces harmonic seam marking). The
  note concedes that harmonic seam checks are optional and style-relative.
- Q: Do the limiting findings inside supporting works (Temperley's 41% without sectional cadence, Nobile's post-1991
  shift, Tan et al.'s over-copying) become separate contrary entries? → A: No; they stay in each link's
  `counterevidence` field and are conceded in the note; only de Clercq is a separate contrary entry.
- Q: Do existing links get `music_domain`? → A: No; only merged items (standing decision); existing links are touched
  only for the Chang et al. directness alignment.

- Q: (checklist review 2026-12-03) Do this feature's FRs and SCs also bind the later rounds on C17-R3? → A: No.
  They describe the RP-104 revision-3 task and are judged on the state it handed over (the RP-104 rows of
  `specs/rp-104-c17-r3-evidence/trace.md`). Later changes to C17-R3 came from the independent re-reviews
  (`lit/review-round3-C17.json` to `lit/review-round6-C17.json`) and the red team RP-154 (`lit/redteam-C17.json`) and
  are governed by those files and the RP-134 node budget. In particular: after review round 3 the lead adopted the C17
  directness rule (direct = measured on symbolic music or symbolic music generation), which supersedes the directness
  defaults and alignments of this spec; entries with `merged_from` `redteam-RP-154` or a review file are later-round
  merges, not this feature's; and the 4-sentence `argument_note` limit binds the note this task wrote, while the later
  answered note is governed by the review rounds.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and merged (Priority: P1)

The lead needs the seven C17-R3 candidates checked by a second reader and merged into `links` or `contrary`, or
dropped with a logged reason.

**Why this priority**: R3 is the reason about the seams a section plan creates; its limits (ambiguous boundaries,
style-relative cadences) must be on record.

**Independent Test**: Each of the 7 entries is in C17-R3 `links` or `contrary` with `revision: 3`, `merged_from`,
`music_domain`, or logged as dropped in `lit/screening-C17.csv`.

**Acceptance Scenarios**:

1. **Given** a verified candidate, **When** merged, **Then** it keeps all scout fields and gains `revision: 3`,
   `merged_from` and `music_domain`, with directness set by own reading.
2. **Given** Dai et al. 2021, **When** merged, **Then** the DOI used is the one that resolves to the paper and the
   C01 key difference is reported.
3. **Given** a candidate failing a check, **When** screened, **Then** it is dropped and the reason logged.

### User Story 2 - Argument note (Priority: P1)

**Independent Test**: At most 4 sentences; supporting statements trace to C17-R3 links (merged ones marked pending
re-review); the null listener result and boundary ambiguity are conceded; the Dannenberg-group non-independence is
stated.

### User Story 3 - Directness aligned (Priority: P2)

**Independent Test**: Chang et al. reads `indirect` in `C17.json`, matching the matrix; the change is in the trace
table.

### Edge Cases

- Tan et al. is a preprint; if a published version (e.g. ISMIR 2022) is found and lawfully readable, it is preferred
  and both IDs recorded; otherwise `version: preprint` stays.
- MTO articles are HTML with a PDF rendering; the cached PDF hash is checked; locators are paragraph numbers.
- de Clercq's agreement figures are cited from other studies; `limitations` says so and they are not presented as
  measured by de Clercq.
- A candidate's identity does not match (title, authors or year), or the cached PDF is missing in `docs/pdf/` or its
  sha256 differs from the scout `cache_sha256`: check `out/paper-cache`, re-fetch lawfully once (arXiv >= 3 s spacing,
  60 s on HTTP 429); if it still differs or cannot be read, the candidate is dropped and the reason logged.
- A locator does not contain the paraphrased finding: corrected from own reading (logged) or dropped.
- Another agent is editing `lit/C17.json`: Phase B waits for "proceed"; RP-102..RP-105 edit serially.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C17-R3 MUST keep at least 3 verified full-text links (target 3, not a cap).
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref/DataCite, cached PDF
  in `docs/pdf/` with matching sha256, and the locator read by the implementer.
- **FR-003**: Each merged item MUST keep all scout fields and add `"revision": 3`, `"merged_from": "scout-<name>"` and
  `"music_domain"`; contrary items also carry `bearing`.
- **FR-004**: Works already present MUST be skipped; one study counts once across preprint and published versions.
- **FR-005**: Each decision MUST be logged in `lit/screening-C17.csv`; each query in `lit/search-log-C17.jsonl` tagged
  RP-104.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, follow only from counted or newly merged links, and
  concede the null listener result and boundary ambiguity.
- **FR-007**: Existing link directness MUST be aligned with the matrix; candidate directness MUST follow the umbrella
  definition, with any override of a scout label recorded in the trace table.
- **FR-008**: Writes MUST be limited to `lit/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv` and this
  feature directory; no git writes, no `.specify/feature.json` edits.
- **FR-009**: Quotes under 15 words; open-access full text only.
- **FR-010**: Merged items remain unreviewed; the feature ends "implemented, awaiting re-review", reporting
  "counted 3 + merged pending M".

### Key Entities

- **Reason C17-R3**: id, text, revised text, status, links, contrary, dropped_links, argument_note, note.
- **Candidate**: scout name, work key, identity fields, locator, finding, directness, music_domain, cache sha256,
  cache file; contrary candidates also carry `bearing`.
- **Screening record**: work key, title, year, stage, decision, reason, claim_reason.
- **Search-log record**: date, source, query, filters, returned, examined, notes (tagged RP-104).
- **Trace row**: field changed, old value, new value, source of the decision (in `trace.md`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 7 of 7 scout entries are decided (merged or dropped with a logged reason).
- **SC-002**: The report states "counted 3 + merged pending M" (M = merged items in `links` plus `contrary`, at most 7).
- **SC-003**: The note has at most 4 sentences and concedes at least 2 limiting findings.
- **SC-004**: 0 merged items lack identity check, cache hash or own-read locator.
- **SC-005**: 0 existing links whose directness differs from the matrix label.

## Assumptions

- Umbrella definitions of `specs/rp-001-evidence-round2` apply unchanged.
- PDF cache `docs/pdf/`; review-file directness labels win.
- Phase B waits for the lead's "proceed"; ledger baselines are lead-owned (stale RP-104 baseline reported).
