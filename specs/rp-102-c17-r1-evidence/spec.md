# Feature Specification: Evidence C17-R1, local generators lose long-range repetition (RP-102)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-102, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-102 Evidence C17-R1. Reason (revised): Because models that generate locally lose
long-range repetition and drift from earlier material, so relations between distant sections need explicit
coordination. Baseline 3 counted, 0 direct (matrix). Merge and verify the scout candidates for C17-R1 (scout-music:
Medeot et al. StructureNet, ISMIR 2018, doi:10.5281/zenodo.1492519, proposed direct support; scout-contra: Wang et
al. NotaGen, IJCAI 2025, doi:10.24963/ijcai.2025/1134, contrary), apply the round-2 reviewer fix (de Berardinis et
al. credited with multi-level structure only, directness indirect), update the argument note, add no_direct_search if
no direct link. Writes only in lit/C17.json, lit/search-log-C17.jsonl, lit/screening-C17.csv. Umbrella definitions
from specs/rp-001-evidence-round2."

## Context and baseline

Claim C17 (original): "Section-level plans can improve measurable full-song brief adherence." The revised claim in
`lit/C17.json` hedges it to a plausible route to measurable full-song structure, with direct evidence limited to
trained hierarchical systems.

Reason C17-R1 (status supported) has 3 counted full-text links, 0 direct (matrix, 2026-12-03):

| Work | Matrix directness | `C17.json` directness | Locator |
|---|---|---|---|
| Wu and Yang 2020, Jazz Transformer, doi:10.5281/zenodo.4245389 | indirect | direct | Sec 5.4; Sec 6, Table 2, Fig. 4 |
| Shih et al. 2023, Theme Transformer, doi:10.1109/tmm.2022.3161851 | indirect | direct | Fig. 1; Sec VII-B, Table II |
| Dai, Yu and Dannenberg 2022, arxiv:2209.00182 | indirect | indirect | Sec 4.1.1; Sec 4.1.3, Figs 7, 11 |
| de Berardinis et al. 2022, doi:10.1109/taslp.2022.3178203 (partial, not counted) | indirect | direct | Abstract; Sec V; Sec VII |

Contrary items already recorded: Music Transformer (arxiv:1809.04281), Yin et al. 2023 "Deep learning's shallow
gains" (doi:10.1007/s10994-023-06309-w, parity over 30 s spans only) and Museformer (arxiv:2210.10349, full-song
repetition without section plans).

Round-2 review (`review-round2-C01-C02-C03-C17.json`): de Berardinis et al. is partial and indirect (metric-validation
design; hierarchical-segmentation complexity of old RNN outputs, not long-range repetition or drift); the note should
credit it with multi-level structure only. Countable links stay 3, direct 0.

Open candidates for this reason:

- `lit/candidates/scout-music/C17-R1.json`: Medeot et al. 2018, "StructureNet: Inducing Structure in Generated
  Melodies" (ISMIR 2018, doi:10.5281/zenodo.1492519), proposed direct support (an LSTM alone under-produces repeats; a
  separate structure network restores repeat statistics).
- `lit/candidates/scout-contra/C17.json` (target C17-R1): Wang et al. 2025, "NotaGen" (IJCAI 2025,
  doi:10.24963/ijcai.2025/1134, arXiv 2502.18008), contrary (a flat end-to-end model approached human-rated coherence
  without a section plan).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Which PDF cache is authoritative? → A: `docs/pdf/` (gitignored); `out/paper-cache` is only a legacy fallback
  (standing lead decision). Hash mismatches are re-fetched once lawfully into `docs/pdf/`.
- Q: Which directness label wins when `C17.json` and the review files differ? → A: The review files (as reflected in
  the matrix) win over worker or scout fields (standing lead decision). Implement aligns the `directness` fields of
  Jazz Transformer, Theme Transformer and de Berardinis et al. to `indirect` and records each change in the feature's
  trace table (`specs/rp-102-c17-r1-evidence/trace.md`).
- Q: Does StructureNet go into `links` or `contrary`, and is it direct? → A: `links`, if verified. By the umbrella
  definition (mechanism tested on symbolic music) it is direct: an unconstrained local melody model under-produced
  repeats and an explicit structure layer restored them. Its scale (16-bar melodies, lookbacks up to 16 crotchets) is
  phrase-level, not section-level, and is stated in `limitations`. It gets `"music_domain": true` and stays pending
  re-review.
- Q: Does NotaGen go into `contrary`? → A: Yes, with its `bearing` and `rebuttal_hint` kept; `"music_domain": true`.
  It is answered in the note by scope (classical pieces of moderate length, no separate structure score), not
  dismissed.
- Q: How is closure counted given that merged links are unreviewed? → A: Only reviewed (counted) links count toward
  closure; merged links end "awaiting re-review". The report states "counted 3 + merged pending M" (lead decision).
- Q: Is `no_direct_search` needed if StructureNet (direct) is merged? → A: Yes. Counted direct links stay 0 until the
  re-review, so the reason carries a one-line `no_direct_search` (query count, sources, result, date, "candidate
  direct link StructureNet pending re-review"); the full trail goes into `lit/search-log-C17.jsonl` tagged RP-102.
- Q: Is the round-2 note fix still needed? → A: The current note (after f274dff4) already credits de Berardinis et al.
  with shallower multi-level segmentation only; implement keeps that wording, labels it indirect, and rewrites the note
  only to add StructureNet (pending re-review) and concede NotaGen, within 4 sentences.
- Q: Which contrary work is the strongest? → A: Museformer (full-song scale, learned architecture, no plan); NotaGen is
  named second (human-rated coherence near human scores, no structure-specific score). Both are conceded as showing
  that architecture or scale can narrow the gap; the reason is kept for full-song spans of general-purpose LLM output.
- Q: Do existing (counted) links get a `music_domain` field too? → A: No; only merged items get it (standing lead
  decision covers links "you merge"). Existing links are touched only for the directness alignment.
- Q: Which sources make up the no-direct trail? → A: OpenAlex works search (bearer header) and Crossref, plus one
  OpenAlex `cites:` chaining step from Dai et al. 2022; arXiv papers are found through OpenAlex only (no arXiv API).
  Queries target full-song or section-span repetition and drift measured in LLM or symbolic generators.

- Q: (checklist review 2026-12-03) Do this feature's FRs and SCs also bind the later rounds on C17-R1? → A: No.
  They describe the RP-102 revision-3 task and are judged on the state it handed over (the RP-102 rows of
  `specs/rp-102-c17-r1-evidence/trace.md`). Later changes to C17-R1 came from the independent re-reviews
  (`lit/review-round3-C17.json` to `lit/review-round6-C17.json`) and the red team RP-154 (`lit/redteam-C17.json`) and
  are governed by those files and the RP-134 node budget. In particular: after review round 3 the lead adopted the C17
  directness rule (direct = measured on symbolic music or symbolic music generation), which supersedes the directness
  defaults and alignments of this spec; entries with `merged_from` `redteam-RP-154` or a review file are later-round
  merges, not this feature's; and the 4-sentence `argument_note` limit binds the note this task wrote, while the later
  answered note is governed by the review rounds.
- Q: (checklist review 2026-12-03) What happens when a no-direct query surfaces an LLM or symbolic full-song
  structure study? → A: It is screened at title/abstract and logged in `lit/screening-C17.csv` with decision `defer`;
  it is reported to the lead and not merged unverified (as delivered: TOMI, M6(GPT)3, Compose & Embellish deferred).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and merged (Priority: P1)

The paper's integration lead needs the C17-R1 scout candidates checked by a second reader and merged into the
reason's links or contrary list, so the reason rests on verified, representative evidence and the strongest contrary
results are on record.

**Why this priority**: R1 has no direct counted link; a verified symbolic-music study would make the reason's premise
direct, and NotaGen is a recent challenge to it.

**Independent Test**: Open `lit/C17.json`: each candidate is in C17-R1 `links` or `contrary` with `revision: 3`,
`merged_from: "scout-<name>"` and `music_domain`, or absent with a logged drop reason in `lit/screening-C17.csv`.

**Acceptance Scenarios**:

1. **Given** a candidate whose identity, cached PDF hash and locator all check out, **When** merged, **Then** it keeps
   all scout fields and gains `revision: 3`, `merged_from` and `music_domain`.
2. **Given** a candidate failing any check, **When** screened, **Then** it is not merged and the screening file
   records why.
3. **Given** a candidate already present under C17-R1 (same work key or a preprint/published twin), **When** merging,
   **Then** it is skipped and the skip is logged.

### User Story 2 - Argument note follows only from counted or newly merged links (Priority: P1)

The lead needs the C17-R1 `argument_note` to explain how the links jointly entail the reason, credit de Berardinis et
al. with multi-level structure only, and concede the strongest counterevidence (Museformer, NotaGen).

**Why this priority**: The owner's assertion-outline rules require that counterarguments be answered, not ignored.

**Independent Test**: The note has at most 4 sentences, cites only works in the reason's links for support, marks
merged links "pending re-review", and names Museformer and NotaGen with a concession or scoped rebuttal.

**Acceptance Scenarios**:

1. **Given** the merged items, **When** the note is rewritten, **Then** every supporting statement traces to a link in
   C17-R1 and the strongest counterevidence is named and answered by scope (full-song spans, general-purpose LLMs).

### User Story 3 - Directness recorded honestly (Priority: P2)

The lead needs the directness labels to match the reviewer labels and, while no counted direct link exists, a logged
search trail.

**Independent Test**: Directness fields of the existing links equal the matrix labels; C17-R1 carries a one-line
`no_direct_search` with at least 6 logged queries across at least 2 sources tagged RP-102.

### Edge Cases

- A candidate's DOI resolves to a different title or author list: dropped and logged.
- The cached PDF is missing in `docs/pdf/` or its sha256 differs: check `out/paper-cache`, re-fetch lawfully once;
  if it still fails, drop and log.
- The locator does not contain the paraphrased finding: corrected from own reading (logged) or dropped.
- NotaGen preprint (arXiv 2502.18008) and IJCAI version: one study, both IDs recorded, published preferred if lawfully
  readable, otherwise the arXiv copy is read and the difference noted in `limitations`.
- A candidate supports a different C17 reason better: not moved; noted for the lead.
- A no-direct query surfaces an LLM or symbolic full-song structure study: logged `defer`, reported to the lead,
  not merged unverified (see Clarifications).
- Another agent is editing `lit/C17.json`: implementation waits for the lead's "proceed"; RP-102..RP-105 edit the file
  serially.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C17-R1 MUST keep at least 3 verified full-text links (target 3, not a cap).
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref/DataCite, cached PDF
  in `docs/pdf/` with matching sha256, and the locator read by the implementer.
- **FR-003**: Each merged item MUST keep all scout fields and add `"revision": 3`, `"merged_from": "scout-<name>"` and
  `"music_domain": true|false`; existing links are not given `music_domain`.
- **FR-004**: Candidates already present under C17-R1 MUST be skipped; preprint and published versions count once.
- **FR-005**: Each candidate decision MUST be logged in `lit/screening-C17.csv`; each query in
  `lit/search-log-C17.jsonl` tagged RP-102.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, follow only from counted or newly merged links (merged
  ones marked pending re-review), credit de Berardinis et al. with multi-level structure only, and concede or answer
  Museformer and NotaGen.
- **FR-007**: Existing link `directness` fields MUST be aligned with the reviewer labels (matrix), each change recorded
  in the feature's trace table.
- **FR-008**: While counted direct links are 0, C17-R1 MUST carry `no_direct_search` as a one-line string, with at
  least 6 logged queries across 2 or more sources (OpenAlex, Crossref) tagged RP-102.
- **FR-009**: Writes MUST be limited to `lit/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv` and this
  feature directory; no git writes, no `.specify/feature.json` edits.
- **FR-010**: Quotes MUST stay under 15 words; only open-access full text; no paywall bypass.
- **FR-011**: Merged items MUST remain unreviewed; the feature ends "implemented, awaiting re-review", reporting
  "counted 3 + merged pending M".

### Key Entities

- **Reason C17-R1**: id, text, revised text, status, links, contrary, argument_note, note, optional no_direct_search.
- **Candidate**: scout name, work key, identity fields, locator, finding, directness, music_domain, cache sha256,
  cache file.
- **Screening record**: work key, title, year, stage, decision, reason, claim_reason.
- **Search-log record**: date, source, query, filters, returned, examined, notes.
- **Trace row**: field changed, old value, new value, source of the decision.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 scout candidates for C17-R1 are decided (merged or dropped with a logged reason).
- **SC-002**: C17-R1 keeps 3 counted links; the report states "counted 3 + merged pending M" (M = merged items in `links` plus `contrary`, at most 2; at most 1 in `links`).
- **SC-003**: The argument note has at most 4 sentences and names at least 2 contrary works.
- **SC-004**: 0 merged items lack identity check, cache hash or own-read locator.
- **SC-005**: 0 existing links whose `directness` differs from the matrix label.
- **SC-006**: At least 6 logged no-direct queries across at least 2 sources tagged RP-102.

## Assumptions

- The umbrella definitions in `specs/rp-001-evidence-round2` apply unchanged (direct = mechanism tested on symbolic
  music or LLM music generation; no-direct closure needs at least 6 queries over 2 or more sources; note at most 4
  sentences; 3 links is a target, not a cap).
- Directness labels in the review files are authoritative over worker or scout fields.
- PDF cache is `docs/pdf/`; `out/paper-cache` is a legacy fallback.
- Implementation (Phase B) starts only after the lead's "proceed"; another agent is editing `lit/C17.json` now.
- Ledger baselines are lead-owned; this feature reports discrepancies and does not edit `ledger.json`.
- The lead commits, reruns integration and organises the independent re-review.
