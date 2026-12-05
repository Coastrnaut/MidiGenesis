# Feature Specification: Evidence C15-R1 (chord context defines measurable pitch relations)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-094, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-094 (`docs/lab/paper/ledger.json`), "Evidence C15-R1", priority P2, baseline
3 verified / 2 direct. Reason C15-R1: "Because chord context defines measurable pitch relations." (revised text:
same; status supported).

## Context and baseline

Claim C15: explicit harmonic context and motifs can improve defined melody-structure measures (revised claim in
`lit/C15.json`: the measures become controllable and checkable; higher values are not shown to mean better music).
C15-R1 has 3 counted links in `claim-evidence-matrix.csv`: Yeh et al. 2021 (doi:10.1080/09298215.2021.1873392,
direct), Choi et al. 2021 (doi:10.1109/access.2021.3065831, direct) and Dai et al. 2020 (arxiv:2010.07518,
indirect). Genchel et al. (arxiv:1907.05208) is in the links list but not counted (verdict partial) and is also a
contrary item, with Yeh (Sec 5.2) and MuseGAN (doi:10.1609/aaai.v32i1.11312). The round-2 review
(`lit/review-round2-C15-C16-C18-C19.json`) judged the argument note "sound with edit": fix the Genchel paraphrase to
"conditioning that improved training loss did not necessarily improve the match to data statistics (MGEval)". The
review-fix pass (commit 560379dd) appears to have applied that wording; implement confirms it.

Scout round 3 offered three candidates (`candidates/scout-theory/C15-R1.json`; `scout-contra/C15.json` is empty):
- MPB Corpus (doi:10.5334/tismir.357, TISMIR 2026), proposed include: per-note melody function relative to the chord
  and an anchoring index computed over 500 songs;
- Classical NCT Dataset (doi:10.2197/ipsjjip.34.998, JIP 2026), proposed include: expert chord-tone/non-chord-tone
  annotation of 57 classical works;
- Reed, sub-circle motion (doi:10.30535/mto.28.2.6, MTO 2022), proposed include_as_contrary: melodic-harmonic
  divorce in rock makes chord-fit against the notated chord a misleading target.

Definitions are inherited from `specs/rp-001-evidence-round2`: direct = mechanism tested on symbolic music or LLM
music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note at
most 4 sentences; 3 links is a target, not a cap.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: (Lead decision) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored); `out/paper-cache` is only a legacy
  fallback named in the umbrella spec and the ledger acceptance text. All three candidate PDFs are present in
  `docs/pdf/`.
- Q: What does "closure" count? → A: Only reviewed (matrix-counted) links. Merged links carry `revision: 3` and
  `merged_from: "scout-theory"`, do not raise the counted total and end "awaiting re-review".
- Q: Which directness label does a merged link get? → A: Labels in the round-2 review files win where they exist.
  For new candidates the implementer applies the umbrella definition and the closest reviewer precedent for the same
  reason: corpus analyses of chord-melody relations without a generation test follow Dai et al. on C15-R1
  (reviewer: indirect), so MPB and Classical NCT are proposed as indirect (scout said direct; both labels recorded
  in the link note for the re-reviewer). Every merged item also gets `"music_domain": true`.
- Q: Is Reed merged as a link or a contrary item? → A: Contrary, as the scout proposed: it limits chord-fit as a
  target rather than supporting measurability. The candidate has no `limitations` field; implement adds one, read
  from the text (analytic, example-based, rock idiom only).
- Q: Does this task run new searches? → A: No; C15-R1 already meets 3 counted / 2 direct. Only verification queries
  (identity, hash, locator) are logged; a new search is out of scope unless verification drops a counted link.
- Q: The reviewer's Genchel fix is already in the contrary bearing; is any write needed? → A: Implement checks the
  bearing and the argument note against the reviewer wording and edits only what still differs. (Check at clarify:
  the 2026-12-03 lead pass in `lit/C15.json` history already revised the R1 note and the Genchel bearing, so the
  expected write is none for this item.)
- Q: Genchel et al. sits both in `links` (uncounted, verdict partial) and in `contrary`; should implement move or
  remove one entry? → A: No. The dual entry is the reviewed structure; implement leaves both and never counts the
  `links` entry.
- Q: How does the argument note mark a merged item that awaits re-review? → A: It may name the item with
  "(pending re-review)" and may not rest the entailment on it alone; the entailment sentence rests on the counted
  links (Yeh, Choi, Dai).
- Q: (Closing checklist pass) What if verification of an already counted link fails (hash, identity or locator)?
  → A: Counted links are only re-checked when a review flags them. If one fails, implement does not delete it: it sets
  its verdict note to the failure, logs the reason in `lit/screening-C15.csv`, and runs logged searches (tag RP-094)
  to restore 3 counted / 1 direct; if that is not reached, the reason's status is narrowed and the shortfall is
  reported to the lead for the ledger baseline.
- Q: (Closing checklist pass) Did the re-review keep the proposed labels and the "(pending re-review)" marking? →
  A: The round-3 independent re-review (`lit/review-round3-C15.json`) accepted MPB, Classical NCT and Reed and
  relabelled MPB, Classical NCT and Dai et al. direct; by the precedence rule above (reviewer labels win) those are
  the recorded labels, and once counted the "(pending re-review)" marking no longer applies to them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Verified scout candidates are merged or dropped (Priority: P1)

The paper's integration lead needs each of the three C15-R1 candidates verified (identity, cached full text,
locator) and merged in its proposed role, so that the re-reviewer sees complete, traceable items.

**Why this priority**: Unverified candidates cannot enter the evidence base; this is the feature's core work.

**Independent Test**: Every candidate has a screening row with a decision; merged items appear in the C15-R1 links
or contrary list with all fields, `revision: 3`, `merged_from: "scout-theory"` and `music_domain`.

**Acceptance Scenarios**:

1. **Given** a candidate whose DOI resolves to the recorded title, authors, year and venue, whose cached PDF hash
   matches and whose locator supports the finding, **When** verified, **Then** it is merged in its proposed role.
2. **Given** a candidate failing any check, **When** verified, **Then** it is not merged and the reason is logged in
   the screening file.
3. **Given** a work already present under C15-R1, **When** merging, **Then** it is skipped.

### User Story 2 - The argument note follows from counted or merged items and concedes the counterevidence (Priority: P1)

The lead needs the C15-R1 argument note to show, in at most 4 sentences, how the links jointly entail the reason
and to concede the strongest counterevidence (maximal chord fit is not better: Yeh; MuseGAN overshoot; Genchel;
Reed's melodic-harmonic divorce if merged).

**Independent Test**: Every work named in the note is a counted link or a merged item of C15-R1; the note has 4 or
fewer sentences; the Genchel paraphrase matches the reviewer wording.

**Acceptance Scenarios**:

1. **Given** Reed merged as contrary, **When** the note is updated, **Then** it states that chord-fit measures are
   genre-relative and that melody and chords may be deliberately stratified, so the reason supports checkability,
   not a target to maximise.

### User Story 3 - Searches and decisions are logged (Priority: P2)

**Independent Test**: `lit/search-log-C15.jsonl` has one entry per verification query tagged RP-094, and
`lit/screening-C15.csv` has one row per candidate decision for C15-R1.

### Edge Cases

- A cached PDF hash differs from the recorded sha256: the candidate is dropped and logged (or re-fetched from its
  recorded OA source URL and re-hashed, with both hashes logged).
- The locator does not support the finding as paraphrased: the finding is corrected from the text read, or the
  candidate is dropped.
- The locator cannot be read (no text layer, missing page or section): the candidate is not merged and the reason
  "locator unreadable" is logged in `lit/screening-C15.csv`.
- The candidate year or venue (2026 issues) differs in Crossref: the registry record wins.
- Another agent edits `lit/C15.json`: implement waits for "proceed" and re-reads the file before writing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C15-R1 MUST keep at least 3 counted full-text links and at least 1 direct link (baseline 3/2).
- **FR-002**: Each candidate MUST be verified before merging: identity via Crossref (and OpenAlex where available),
  the cached PDF in `docs/pdf/` with its sha256, and the locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged into `links` or `contrary` by its proposed role, keeping all its
  fields, with `revision: 3`, `merged_from: "scout-theory"` and `music_domain`.
- **FR-004**: Works already present under C15-R1 MUST be skipped.
- **FR-005**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C15.csv`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, name only counted or newly merged items, explain the
  joint entailment and concede the strongest counterevidence.
- **FR-007**: Every verification query MUST be logged in `lit/search-log-C15.jsonl` with the tag RP-094.
- **FR-008**: Writes MUST be limited to `lit/C15.json`, `lit/search-log-C15.jsonl`, `lit/screening-C15.csv` and this
  feature directory; no git writes; `.specify/feature.json` untouched.
- **FR-009**: Merged items MUST stay uncounted until the lead's independent re-review; the task ends "implemented,
  awaiting re-review".
- **FR-010**: Quotes MUST be under 15 words; open-access full text only.
- **FR-011**: The Genchel contrary bearing and the argument note MUST match the round-2 reviewer wording (training
  loss vs MGEval match to data).
- **FR-012**: Each merged link's directness MUST be recorded per the clarified rule, with the scout label kept in a
  note when it differs.
- **FR-013**: The argument note's entailment MUST rest on counted links; merged items MAY be named only with
  "(pending re-review)"; Genchel's dual entry MUST be left as is.

### Key Entities

- **Reason C15-R1**: id, text, revised text, status, links, contrary, note, argument note.
- **Candidate**: scout source, work key, identity fields, locator, finding, entailment or bearing, cache file and
  sha256, proposed verdict.
- **Verification record**: identity result, hash match, locator read, decision with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 scout candidates for C15-R1 have a logged decision.
- **SC-002**: C15-R1 ends with 3 or more counted full-text links and 1 or more direct links.
- **SC-003**: The argument note has 4 or fewer sentences and 100% of the works it names are counted or merged items
  of C15-R1.
- **SC-004**: 0 files written outside the three permitted lit files and this feature directory.

## Assumptions

- The ledger baseline (3/2) and the matrix agree for C15-R1.
- Existing counted links keep their review verdicts; only new or flagged items are re-reviewed.
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C15.json`.
