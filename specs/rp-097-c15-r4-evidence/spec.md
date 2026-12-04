# Feature Specification: Evidence C15-R4 (per-part ranges are enforceable; separation is checkable)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-097, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-097 (`docs/lab/paper/ledger.json`), "Evidence C15-R4", priority P2, baseline
3 verified / 1 direct. Reason C15-R4 (narrowed): "Because explicit per-part pitch ranges are an enforceable
constraint, and pitch separation and part crossing between parts are score-computable quantities that perceived
segregation of parts depends on; no cited work shows that enforcing ranges reduces collisions in generated music."
Original text: "Because register constraints mitigate collisions."

## Context and baseline

C15-R4 has 3 counted links in `claim-evidence-matrix.csv`: DeepBach (Hadjeres et al. 2017, arxiv:1612.01010,
indirect: per-voice range constraints enforced during sampling), Fischer et al. 2021 (doi:10.1525/mp.2021.38.5.473,
direct: score-computed average interval and crossing proportion bear on perceived segregation) and McAdams et al.
2022 (doi:10.30535/mto.28.3.6, indirect: orchestral grouping taxonomy). It has no contrary item; the counterevidence
is an absence (no study shows range bounds reduce collisions in generated music; perceptual support is orchestral and
from one lab), recorded in `gaps` (Huron 2001 paywalled; Temperley 2007 not read). The round-2 review judged the
argument note "sound".

Scout round 3 offered two candidates (`candidates/scout-theory/C15-R4.json`; `scout-contra/C15.json` is empty):
- Scientific Reports 2025, harmonicity and hearing out voices in polyphonic music
  (doi:10.1038/s41598-025-16404-8), proposed include, direct: 52 listeners followed cued outer voices better than
  inner voices (exploratory analysis) in MIDI-rendered excerpts of 1-5 voices;
- Ragert et al. 2014, PLoS ONE (doi:10.1371/journal.pone.0084085), proposed include_weak, indirect: an fMRI piano
  duet study manipulating timing asynchrony; its pitch-separation statement is from the introduction's literature
  summary.

Definitions are inherited from `specs/rp-001-evidence-round2`: direct = mechanism tested on symbolic music or LLM
music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note at
most 4 sentences; 3 links is a target, not a cap.

## Clarifications

### Session 2026-12-03

- Q: (Lead decision) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored); `out/paper-cache` is only a legacy
  fallback. Both candidate PDFs are present in `docs/pdf/`.
- Q: (Lead decision) What does "closure" count? → A: Only reviewed (matrix-counted) links; merged links end
  "awaiting re-review" and do not raise the counted total.
- Q: Is the Sci Rep 2025 harmonicity study direct, as the scout proposed? → A: Proposed direct, following the
  reviewer precedent for Fischer et al. on C15-R4 (a perception study on score-defined part relations counts as
  direct); the re-reviewer decides. Its `limitations` must say the edge-voice effect is exploratory and pitch
  separation was not manipulated. `"music_domain": true`.
- Q: Ragert et al. is proposed "include_weak" and its pitch-separation statement is in the introduction; what is
  the default? → A: Drop unless its own Results bear on part relations as the reason states. The default
  expectation is a drop logged as "support rests on the introduction's literature summary; own results manipulate
  timing asynchrony, not pitch separation"; if implement finds a bearing result, it is merged as indirect with that
  locator.
- Q: Does a merged perceptual link change the reason's concession about collisions? → A: No. No candidate tests
  range bounds in generated music; the note keeps "no cited work shows that enforcing ranges reduces collisions in
  generated music" and the `gaps` entry stays.
- Q: Does this task run new searches (for example for the missing collision evidence)? → A: No; C15-R4 meets
  3 counted / 1 direct and the absence is already recorded in `gaps`. Only verification queries are logged.
- Q: How does the argument note mark a merged item that awaits re-review? → A: With "(pending re-review)"; the
  entailment rests on the counted links (DeepBach, Fischer, McAdams).
- Q: (Closing checklist pass) Is the one-lab concession dropped if the Sci Rep study is merged? → A: No. It is kept
  until re-review (User Story 2 and research.md D5 agree); only the re-reviewer may lift it.
- Q: (Closing checklist pass) Outcome? → A: Ragert et al. was dropped and logged as expected; the Sci Rep study
  (Bogaard et al.) was merged, and the round-3 independent re-review (`lit/review-round3-C15.json`) kept it partial
  and uncounted (register position, exploratory), so the one-lab concession stands.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The scout candidates are verified and merged or dropped (Priority: P1)

The integration lead needs both candidates checked (identity, cached full text, locator, and the "why" test on the
study's own finding) and merged with all fields, or dropped with a logged reason.

**Why this priority**: C15-R4 has only 1 direct link, and its perceptual support comes from one lab; a second
independent perceptual study would reduce that dependence.

**Independent Test**: The screening file has one decision row per candidate; merged items appear under C15-R4 links
with `revision: 3`, `merged_from: "scout-theory"` and `music_domain: true`.

**Acceptance Scenarios**:

1. **Given** the Sci Rep candidate's identity, hash and locator (Results Exp. 2, Discussion) check out, **When**
   verified, **Then** it is merged with its exploratory status stated in `limitations`.
2. **Given** Ragert et al., **When** its own results (not its introduction) are read, **Then** it is merged only if
   its own finding bears on part relations as the reason states; otherwise it is dropped with the reason logged.
3. **Given** a work already under C15-R4, **When** merging, **Then** it is skipped.

### User Story 2 - The argument note follows from counted or merged items and keeps the concession (Priority: P1)

**Independent Test**: The note has 4 or fewer sentences, names only counted or merged items, and keeps the
concession that no work shows range bounds reduce collisions in generated music; the one-lab concession on
perceptual support is kept until re-review even if the Sci Rep study is merged (named only "(pending re-review)").

### User Story 3 - Searches and decisions are logged (Priority: P2)

**Independent Test**: `lit/search-log-C15.jsonl` holds the verification queries tagged RP-097 and
`lit/screening-C15.csv` one row per candidate under C15-R4.

### Edge Cases

- Hash mismatch or a locator that does not support the finding: correct from the text read, or drop and log.
- Locator unreadable (no text layer or missing section): the candidate is not merged and "locator unreadable" is
  logged in `lit/screening-C15.csv`.
- A figure in the finding (e.g., N = 52 participants, 1-5 voices) differs from the text read: the finding is
  corrected to the text before merging and the correction is noted in the screening row.
- A candidate's supporting statement is only a literature summary in its introduction: fails the "why" test for
  that work's own finding.
- The edge-voice effect is exploratory: it must not be stated as a confirmed effect.
- Concurrent edits to `lit/C15.json`: wait for "proceed" and re-read before writing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C15-R4 MUST keep at least 3 counted full-text links and at least 1 direct link (baseline 3/1).
- **FR-002**: Each candidate MUST be verified before merging: identity via Crossref (and OpenAlex where available),
  the cached PDF in `docs/pdf/` with its sha256, and the locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged into `links` keeping all its fields, with `revision: 3`,
  `merged_from: "scout-theory"` and `music_domain: true`.
- **FR-004**: Works already present under C15-R4 MUST be skipped.
- **FR-005**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C15.csv`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, name only counted or newly merged items, explain the
  joint entailment and concede the absence of collision evidence.
- **FR-007**: Every verification query MUST be logged in `lit/search-log-C15.jsonl` with the tag RP-097.
- **FR-008**: Writes MUST be limited to `lit/C15.json`, `lit/search-log-C15.jsonl`, `lit/screening-C15.csv` and this
  feature directory; no git writes; `.specify/feature.json` untouched.
- **FR-009**: Merged items MUST stay uncounted until the lead's re-review; the task ends "implemented, awaiting
  re-review".
- **FR-010**: Quotes MUST be under 15 words; open-access full text only.
- **FR-011**: A link MUST be supported by the work's own finding (results or analysis), not by its summary of other
  literature; Ragert et al. is dropped unless its own results bear on part relations.
- **FR-012**: The argument note MUST keep the concession that no cited work shows range bounds reduce collisions in
  generated music; its entailment MUST rest on counted links, and merged items MAY be named only with
  "(pending re-review)".

### Key Entities

- **Reason C15-R4**: id, text, revised text, status (narrowed), links, contrary, note, argument note.
- **Candidate**: scout source, work key, identity fields, locator, finding, entailment, limitations, cache file and
  sha256, proposed verdict.
- **Verification record**: identity result, hash match, locator read, decision with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 scout candidates for C15-R4 have a logged decision.
- **SC-002**: C15-R4 ends with 3 or more counted full-text links and 1 or more direct links.
- **SC-003**: The argument note has 4 or fewer sentences and 100% of the works it names are counted or merged items
  of C15-R4.
- **SC-004**: 0 files written outside the three permitted lit files and this feature directory.

## Assumptions

- The ledger baseline (3/1) and the matrix agree for C15-R4.
- Existing counted links keep their review verdicts.
- No new collision search is run; the absence is already recorded in `gaps`.
- Implementation starts only after the lead's "proceed".
