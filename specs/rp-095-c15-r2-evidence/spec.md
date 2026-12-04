# Feature Specification: Evidence C15-R2 (motif and theme operations give measurable recurrence)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-095, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-095 (`docs/lab/paper/ledger.json`), "Evidence C15-R2", priority P2, baseline
3 verified / 3 direct. Reason C15-R2 (narrowed): "Because explicit motif/theme conditioning and development
operations produce recurrence of thematic material that can be measured (theme consistency, form-control accuracy,
transformed-pattern occurrences)." Original text: "Because motif transformations encode continuity."

## Context and baseline

C15-R2 has 3 counted links in `claim-evidence-matrix.csv`, all direct: Theme Transformer (Shih et al. 2023,
doi:10.1109/tmm.2022.3161851), MeloForm (Lu et al. 2022, arxiv:2208.14345) and SIARCT-CFP (Collins et al. 2013,
ismir:2013-161 / doi:10.5281/zenodo.1416622). Contrary items: SIARCT-CFP Sec 4 (one algorithm for all variation
techniques likely gives false positives) and Theme Transformer Sec VIII-C (recurrence without development). The
round-2 review judged the argument note "sound": it matches the narrowed reason (recurrence, not development).

Scout round 3 offered one candidate (`candidates/scout-theory/C15-R2.json`; `scout-contra/C15.json` is empty):
Richards 2016, "Film Music Themes: Analysis and Corpus Study" (doi:10.30535/mto.22.1.3, Music Theory Online 22(1)),
proposed include, indirect: in 482 film main themes, the most frequent theme types restate the basic idea within the
theme, so recurrence of a basic idea is an annotatable, countable property.

Definitions are inherited from `specs/rp-001-evidence-round2`: direct = mechanism tested on symbolic music or LLM
music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note at
most 4 sentences; 3 links is a target, not a cap.

## Clarifications

### Session 2026-12-03

- Q: (Lead decision) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored); `out/paper-cache` is only a legacy
  fallback. The candidate PDF `richards2016-mto-film-themes.pdf` is present in `docs/pdf/`.
- Q: (Lead decision) What does "closure" count? → A: Only reviewed (matrix-counted) links; merged links end
  "awaiting re-review" and do not raise the counted total.
- Q: Which directness label does the Richards link get? → A: Indirect. It is an analyst-labelled corpus of film
  themes with no generation test; this matches the scout label and the reviewer precedent for corpus analyses
  without generation (Dai et al. on C15-R1). The link also gets `"music_domain": true`.
- Q: Richards shows recurrence in human themes, not that conditioning produces it; does it pass the "why" test? →
  A: Only for the reason's measurability clause. Implement words its `entailment` as "recurrence of a basic idea is
  a countable property of real themes", states in `limitations` that it does not test conditioning or development
  operations, and does not let the argument note use it for the "produce" clause.
- Q: Does this task run new searches? → A: No; C15-R2 already meets 3 counted / 3 direct. Only verification queries
  are logged, unless verification drops a counted link.
- Q: How does the argument note mark a merged item that awaits re-review? → A: It may name the item with
  "(pending re-review)"; the entailment rests on the counted links (Theme Transformer, MeloForm, SIARCT-CFP).
- Q: (Closing checklist pass) Outcome of re-review? → A: The round-3 independent re-review
  (`lit/review-round3-C15.json`) kept Richards on C15-R2 as indirect with verdict partial; later rounds rewrote the
  note under their own reviews, so "(pending re-review)" no longer applies.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The scout candidate is verified and merged or dropped (Priority: P1)

The integration lead needs the Richards candidate checked (identity, cached full text, locator) and merged as a
supporting link with all its fields, so that the re-reviewer sees a complete, traceable item.

**Why this priority**: It is the only new item for C15-R2 and adds repertoire evidence that recurrence of a basic
idea is a real, countable property, beyond generation papers.

**Independent Test**: The screening file has a decision row for the candidate; if merged, it appears under C15-R2
links with `revision: 3`, `merged_from: "scout-theory"` and `music_domain: true`.

**Acceptance Scenarios**:

1. **Given** the DOI resolves to the recorded title, author, year and venue, the cached PDF hash matches and paras
   [58]-[62] and [69] support the finding, **When** verified, **Then** the candidate is merged as an indirect link.
2. **Given** any check fails, **When** verified, **Then** the candidate is not merged and the reason is logged.

### User Story 2 - The argument note stays sound (Priority: P1)

**Independent Test**: The note has 4 or fewer sentences, names only counted or merged items, keeps the concession
that recurrence is not development and that inexact-pattern detection has false positives, and, if Richards is
merged, states its limit (single-analyst labels, counts of theme types, not computed similarity).

### User Story 3 - Searches and decisions are logged (Priority: P2)

**Independent Test**: `lit/search-log-C15.jsonl` holds the verification queries tagged RP-095 and
`lit/screening-C15.csv` a row for the candidate under C15-R2.

### Edge Cases

- Hash mismatch or locator not supporting the finding: correct the finding from the text read, or drop and log.
- Locator unreadable (no text layer or missing paragraph): the candidate is not merged and "locator unreadable" is
  logged in `lit/screening-C15.csv`.
- A figure in the finding (e.g., 482 themes, 74%) differs from the text read: the finding is corrected to the text
  before merging and the correction is noted in the screening row.
- The reviewer-sound note already fits after the merge: the note is left unchanged (or Richards is added only as
  "(pending re-review)" within 4 sentences) and the reason for no change is recorded in tasks.md (research.md D4).
- The same work is also proposed for C15-R3 (RP-096): each reason merges its own entry with its own locator; the
  two features do not merge each other's entry.
- Concurrent edits to `lit/C15.json`: wait for "proceed" and re-read before writing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C15-R2 MUST keep at least 3 counted full-text links and at least 1 direct link (baseline 3/3).
- **FR-002**: The candidate MUST be verified before merging: identity via Crossref (and OpenAlex where available),
  the cached PDF in `docs/pdf/` with its sha256, and the locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged into `links` keeping all its fields, with `revision: 3`,
  `merged_from: "scout-theory"` and `music_domain: true`.
- **FR-004**: Works already present under C15-R2 MUST be skipped.
- **FR-005**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C15.csv`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, name only counted or newly merged items, explain the
  joint entailment and concede the strongest counterevidence.
- **FR-007**: Every verification query MUST be logged in `lit/search-log-C15.jsonl` with the tag RP-095.
- **FR-008**: Writes MUST be limited to `lit/C15.json`, `lit/search-log-C15.jsonl`, `lit/screening-C15.csv` and this
  feature directory; no git writes; `.specify/feature.json` untouched.
- **FR-009**: The merged item MUST stay uncounted until the lead's re-review; the task ends "implemented, awaiting
  re-review".
- **FR-010**: Quotes MUST be under 15 words; open-access full text only.
- **FR-011**: The merged Richards link MUST be labelled indirect with `music_domain: true`, its entailment limited
  to measurability, and its limitations MUST state that it tests no conditioning or development operation.
- **FR-012**: The argument note's entailment MUST rest on counted links; merged items MAY be named only with
  "(pending re-review)".

### Key Entities

- **Reason C15-R2**: id, text, revised text, status (narrowed), links, contrary, note, argument note.
- **Candidate**: scout source, work key, identity fields, locator, finding, entailment, limitations, cache file and
  sha256, proposed verdict.
- **Verification record**: identity result, hash match, locator read, decision with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 scout candidate for C15-R2 has a logged decision.
- **SC-002**: C15-R2 ends with 3 or more counted full-text links and 1 or more direct links.
- **SC-003**: The argument note has 4 or fewer sentences and 100% of the works it names are counted or merged items
  of C15-R2.
- **SC-004**: 0 files written outside the three permitted lit files and this feature directory.

## Assumptions

- The ledger baseline (3/3) and the matrix agree for C15-R2.
- Existing counted links keep their review verdicts.
- Implementation starts only after the lead's "proceed".
