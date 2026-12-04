# Feature Specification: Evidence C15-R3 (phrase and section repetition structure is measurable)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-096, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-096 (`docs/lab/paper/ledger.json`), "Evidence C15-R3", priority P2, baseline
3 verified / 3 direct. Reason C15-R3 (narrowed): "Because repetition/variation structure at phrase and section level
is a measurable property that unconstrained generators tend to lack; whether explicit structure supplies it must be
measured on the realised output, since structure tokens alone did not guarantee it." Original text: "Because phrase
variation expresses repetition patterns."

## Context and baseline

C15-R3 has 3 counted links in `claim-evidence-matrix.csv`, all direct: Dai et al. 2020 (arxiv:2010.07518), the Jazz
Transformer study (Wu and Yang 2020, arxiv:2008.01307 / doi:10.5281/zenodo.4245389) and MeloForm (Lu et al. 2022,
arxiv:2208.14345). Contrary: Jazz Transformer Table 2 (structure tokens did not raise long-range repetition). The
round-2 review judged the argument note "sound with caveat": "'Unconstrained generators tend to lack' rests on one
generator family (Jazz Transformer); say 'one unconstrained generator fell short'." The current argument note
already says "one unconstrained generator falling short", but the reason's `revised_text` still reads "tend to
lack".

Scout round 3 offered two candidates (`candidates/scout-theory/C15-R3.json`; `scout-contra/C15.json` is empty):
- Richards 2016, film main themes (doi:10.30535/mto.22.1.3, MTO 22(1)), proposed include, indirect: phrase-level
  theme classes are defined by repetition, variation, return or contrast and counted over 482 themes;
- van Balen et al. 2013, chorus features in popular song (doi:10.5281/zenodo.1415623, ISMIR 2013), proposed
  include, indirect: chorus sections in 7,762 annotated sections have measurable acoustic correlates, while
  repetition stays the stronger cue.

Definitions are inherited from `specs/rp-001-evidence-round2`: direct = mechanism tested on symbolic music or LLM
music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note at
most 4 sentences; 3 links is a target, not a cap.

## Clarifications

### Session 2026-12-03

- Q: (Lead decision) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored); `out/paper-cache` is only a legacy
  fallback. Both candidate PDFs are present in `docs/pdf/`.
- Q: (Lead decision) What does "closure" count? → A: Only reviewed (matrix-counted) links; merged links end
  "awaiting re-review" and do not raise the counted total.
- Q: Does implement edit the reason's `revised_text` ("unconstrained generators tend to lack"), which the reviewer
  flagged in the note? → A: Yes (lead decision 2026-12-03, Phase B): narrow `revised_text` so it names the generator
  family the round-2 review found (the Jazz Transformer study) instead of "unconstrained generators tend to lack",
  and add a dated `wording_log` entry "2026-12-03 RP-096 (lead decision): narrowed to the studied generator family
  per round-2 review".
- Q: Which directness labels do the merged links get? → A: Both indirect, as the scout proposed: Richards is an
  analyst-labelled film-theme corpus with no computed similarity; van Balen uses audio features, not symbolic
  input. Both get `"music_domain": true`.
- Q: Van Balen finds repetition the stronger chorus cue and acoustic features weaker; is it support or contrary? →
  A: Support for measurability of section-level structure (its own repetition-versus-feature comparison), with its
  audio-only and correlational limits stated; it is not used for the "generators lack" clause.
- Q: Does this task run new searches? → A: No; C15-R3 already meets 3 counted / 3 direct. Only verification queries
  are logged, unless verification drops a counted link.
- Q: How does the argument note mark a merged item that awaits re-review? → A: With "(pending re-review)"; the
  entailment rests on the counted links (Dai, Jazz Transformer, MeloForm).
- Q: (Closing checklist pass) Outcome of re-review? → A: The round-3 independent re-review
  (`lit/review-round3-C15.json`) accepted Richards on C15-R3 (supports, indirect) and kept van Balen partial and
  uncounted; later review and red-team rounds (RP-132, RP-152) rewrote the note and narrowing under their own
  specs, so "(pending re-review)" no longer applies.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The scout candidates are verified and merged or dropped (Priority: P1)

The integration lead needs both candidates checked (identity, cached full text, locator) and merged as supporting
links with all fields, so that the re-reviewer sees complete, traceable items.

**Why this priority**: They add repertoire evidence (outside generation papers) that phrase- and section-level
repetition structure is a countable property.

**Independent Test**: The screening file has one decision row per candidate; merged items appear under C15-R3 links
with `revision: 3`, `merged_from: "scout-theory"` and `music_domain: true`.

**Acceptance Scenarios**:

1. **Given** a candidate whose identity, cached PDF hash and locator check out, **When** verified, **Then** it is
   merged as an indirect link.
2. **Given** a candidate failing any check, **When** verified, **Then** it is dropped and the reason logged.
3. **Given** a work already under C15-R3, **When** merging, **Then** it is skipped.

### User Story 2 - The argument note follows the reviewer caveat (Priority: P1)

**Independent Test**: The note has 4 or fewer sentences, names only counted or merged items, says that one
unconstrained generator fell short (not that generators in general lack structure), and keeps the concession that
structure tokens did not guarantee realised structure. If van Balen is merged, its audio (not symbolic) features are
stated as a limit.

### User Story 3 - Searches and decisions are logged (Priority: P2)

**Independent Test**: `lit/search-log-C15.jsonl` holds the verification queries tagged RP-096 and
`lit/screening-C15.csv` one row per candidate under C15-R3.

### Edge Cases

- Hash mismatch or a locator that does not support the finding: correct from the text read, or drop and log.
- Locator unreadable (no text layer or missing section): the candidate is not merged and "locator unreadable" is
  logged in `lit/screening-C15.csv`.
- A figure in the finding (e.g., F = 0.52 vs 0.36, 7,762 sections) differs from the text read: the finding is
  corrected to the text before merging and the correction is noted in the screening row.
- The Richards work is also proposed for C15-R2 (RP-095): each reason merges its own entry with its own locator.
- The reason's `revised_text` keeps "tend to lack", which the reviewer flagged: narrowed to the studied generator
  family by lead decision, with a dated `wording_log` entry.
- Concurrent edits to `lit/C15.json`: wait for "proceed" and re-read before writing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C15-R3 MUST keep at least 3 counted full-text links and at least 1 direct link (baseline 3/3).
- **FR-002**: Each candidate MUST be verified before merging: identity via Crossref, DataCite or OpenAlex,
  the cached PDF in `docs/pdf/` with its sha256, and the locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged into `links` keeping all its fields, with `revision: 3`,
  `merged_from: "scout-theory"` and `music_domain: true`.
- **FR-004**: Works already present under C15-R3 MUST be skipped.
- **FR-005**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C15.csv`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, name only counted or newly merged items, explain the
  joint entailment, concede the strongest counterevidence and keep the reviewer's "one unconstrained generator"
  wording.
- **FR-007**: Every verification query MUST be logged in `lit/search-log-C15.jsonl` with the tag RP-096.
- **FR-008**: Writes MUST be limited to `lit/C15.json`, `lit/search-log-C15.jsonl`, `lit/screening-C15.csv` and this
  feature directory; no git writes; `.specify/feature.json` untouched.
- **FR-009**: Merged items MUST stay uncounted until the lead's re-review; the task ends "implemented, awaiting
  re-review".
- **FR-010**: Quotes MUST be under 15 words; open-access full text only.
- **FR-011**: Merged links MUST be labelled indirect with `music_domain: true`; van Balen's audio-only basis MUST be
  stated in its limitations.
- **FR-012**: The reason's `revised_text` MUST be narrowed to the generator family the round-2 review found, and a
  dated `wording_log` entry "2026-12-03 RP-096 (lead decision): narrowed to the studied generator family per
  round-2 review" MUST be added.
- **FR-013**: The argument note's entailment MUST rest on counted links; merged items MAY be named only with
  "(pending re-review)".

### Key Entities

- **Reason C15-R3**: id, text, revised text, status (narrowed), links, contrary, note, argument note.
- **Candidate**: scout source, work key, identity fields, locator, finding, entailment, limitations, cache file and
  sha256, proposed verdict.
- **Verification record**: identity result, hash match, locator read, decision with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 scout candidates for C15-R3 have a logged decision.
- **SC-002**: C15-R3 ends with 3 or more counted full-text links and 1 or more direct links.
- **SC-003**: The argument note has 4 or fewer sentences and 100% of the works it names are counted or merged items
  of C15-R3.
- **SC-004**: 0 files written outside the three permitted lit files and this feature directory.

## Assumptions

- The ledger baseline (3/3) and the matrix agree for C15-R3.
- Existing counted links keep their review verdicts.
- Implementation starts only after the lead's "proceed".
