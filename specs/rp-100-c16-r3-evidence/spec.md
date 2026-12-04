# Feature Specification: Evidence C16-R3 (velocity and timing encode performance variation)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-100, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-100 (`docs/lab/paper/ledger.json`), "Evidence C16-R3", priority P2, baseline
3 verified / 2 direct. Reason C16-R3: "Because velocity and timing encode performance variation." (revised text:
same; status supported).

## Context and baseline

Claim C16: explicit rhythmic and expressive parameters can improve control of measurable performance attributes
(revised claim in `lit/C16.json`: velocity/timing parameters make dynamics and timing controllable and measurable;
listening results in cited works do not show perceived quality for MidiGenesis output).

C16-R3 has 3 counted links in `claim-evidence-matrix.csv`: Gillick et al. 2019, GrooVAE (arxiv:1905.06118, direct),
Cancino-Chacón et al. 2018 (doi:10.3389/fdigh.2018.00025, direct) and Oore et al. 2020, This time with feeling
(doi:10.1007/s00521-018-3758-9, indirect). One contrary item: Cancino-Chacón Sec 3.1.1 (small performance datasets
may not generalise). The round-2 review judged the argument note "sound" (no change).

Scout round 3 offered three distinct works (`candidates/scout-theory/C16-R3.json`; `scout-contra/C16.json` repeats
Senn et al. with the same cached PDF hash):
- Nelias et al. 2022, Downbeat delays are a key component of swing in jazz (doi:10.1038/s42005-022-00995-z,
  Communications Physics), proposed include, scout label direct: systematic soloist downbeat delays raised expert
  swing ratings, and many of 456 transcribed jazz solos show such delays. Cached `docs/pdf/nelias2022-commphys-swing.pdf`.
- Datseris et al. 2019, Microtiming Deviations and Swing Feel in Jazz (doi:10.1038/s41598-019-55981-3, Scientific
  Reports), proposed contrary: quantized versions were rated slightly more swinging than the originals. Cached
  `docs/pdf/datseris2019-scirep-swing.pdf`.
- Senn et al. 2016, The Effect of Expert Performance Microtiming on Listeners' Experience of Groove in Swing or Funk
  Music (doi:10.3389/fpsyg.2016.01487, Frontiers in Psychology), proposed contrary by both scouts: quantized and
  original microtiming were rated equally grooving; exaggerated deviations lowered ratings. Cached
  `docs/pdf/senn2016-fpsyg-microtiming.pdf` and `docs/pdf/fpsyg-2016.01487.pdf` (identical sha256).

Two candidate items (Datseris, Senn from scout-theory) have empty entailment and limitations fields; the merge must
fill limitations from the text read.

Definitions are inherited from `specs/rp-001-evidence-round2`: direct = mechanism tested on symbolic music or LLM
music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note at
most 4 sentences; 3 links is a target, not a cap.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: (Lead decision) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored); `out/paper-cache` is only a legacy
  fallback named in the umbrella spec and the ledger acceptance text. All candidate PDFs are present in `docs/pdf/`.
- Q: What does "closure" count? → A: Only reviewed (matrix-counted) links. Merged items carry `revision: 3`, do not
  raise the counted total, and the reason reports "counted 3 + merged pending M"; the task ends "implemented,
  awaiting re-review".
- Q: Which directness label does Nelias get? → A: No round-2 reviewer label exists, so the umbrella definition
  applies ("tests the reason's mechanism on symbolic music"): the timing-deviation measurements are made on 456
  transcribed solos (symbolic onsets), so the link is proposed direct, with the note that the listening part used
  manipulated recordings and that no generator is tested. Contrary items keep their scout label in a note only.
  Every merged item gets `music_domain: true`.
- Q: Senn is offered by scout-theory and scout-contra; how is it merged? → A: Once, into `contrary`, with
  `merged_from: "scout-contra"` (the fuller record, with entailment, limitations and rebuttal hint) and a note
  naming scout-theory as a duplicate source; both cache files are logged with their shared sha256.
- Q: Does Nelias's claim of a perceived effect ("swing") enter the argument note as support for quality? → A: No.
  It supports only that systematic timing deviations carry a measurable, perceptually relevant performance
  property; the claim's scope stays control and measurability, and the note concedes that quantized timing was
  rated as well (Senn) or slightly better (Datseris).
- Q: Does the 4-sentence argument-note limit bind the note after later review rounds? → A: It binds the note this
  task writes (checked at this task's closure, SC-003). Later red-team (RP-153) and independent re-review rounds may
  lengthen the note to answer their findings; those changes are governed by the review files
  (`lit/review-round*-C16.json`, `lit/redteam-C16*.json`) and by the node's word budget in RP-133, not by this task.
- Q: Where do the per-candidate audit trace tables go? → A: Inside this feature directory (the plan's research and
  data-model files), not in `lit/`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates are verified and merged or dropped (Priority: P1)

The paper's integration lead needs each of the three works verified (identity, cached full text, locator) and merged
in its proposed role, so that the re-reviewer sees complete, traceable items.

**Why this priority**: Unverified candidates cannot enter the evidence base, and two of them are the strongest known
counterevidence to a quality reading of the claim.

**Independent Test**: Each work has one screening row with a decision; merged items appear in the C16-R3 links or
contrary list with all fields, `revision: 3`, `merged_from` and `music_domain: true`; Senn appears once.

**Acceptance Scenarios**:

1. **Given** a candidate whose DOI resolves to the recorded metadata, whose cached PDF hash matches and whose locator
   supports the finding, **When** verified, **Then** it is merged in its proposed role.
2. **Given** a candidate failing any check, **When** verified, **Then** it is not merged and the reason is logged.
3. **Given** the same work offered by two scouts, **When** merging, **Then** it is merged once, with one
   `merged_from` value and a note naming the other scout.

### User Story 2 - The argument note follows from counted or merged items and concedes the counterevidence (Priority: P1)

The lead needs the C16-R3 argument note to show, in at most 4 sentences, how the links jointly entail the reason and
to concede the strongest counterevidence: natural microtiming did not beat a quantized grid for groove or swing
(Senn, Datseris), and small datasets may not generalise (Cancino-Chacón).

**Independent Test**: Every work named in the note is a counted link or a merged item of C16-R3; the note has 4 or
fewer sentences; it separates "encodes variation" (the reason) from "improves quality" (not claimed).

**Acceptance Scenarios**:

1. **Given** Senn and Datseris merged as contrary, **When** the note is updated, **Then** it concedes that timing
   deviations are measurable and controllable but are not a quality lever, and that only systematic deviations
   (Nelias, if merged) were linked to a perceived property.

### User Story 3 - Verification queries and decisions are logged (Priority: P2)

**Independent Test**: `lit/search-log-C16.jsonl` has one entry per verification query tagged RP-100, and
`lit/screening-C16.csv` has one row per work decision for C16-R3.

### Edge Cases

- A cached PDF hash differs from the recorded sha256: re-fetch from the recorded open-access URL and re-hash, or drop;
  both hashes are logged.
- A finding's numbers (456 solos, 160 listeners, 79/81 split) differ from the text read: the finding is corrected from
  the text, or the candidate is dropped.
- Nelias is also offered for C16-R4: it is handled separately there; merging under one reason does not count as
  "already present" under the other.
- The two Senn cache files (`senn2016-fpsyg-microtiming.pdf`, `fpsyg-2016.01487.pdf`) hash differently: the file whose
  sha256 matches the recorded value is the read version; the other is logged with its own hash and not used; if
  neither matches, the re-fetch-or-drop rule above applies.
- Another agent edits `lit/C16.json`: implement waits for "proceed" and re-reads the file before writing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C16-R3 MUST keep at least 3 counted full-text links and at least 1 direct link (baseline 3/2).
- **FR-002**: Each candidate MUST be verified before merging: identity via Crossref (and OpenAlex where available),
  the cached PDF in `docs/pdf/` with its sha256, and the locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged into `links` or `contrary` by its proposed role, keeping all its
  fields, with `revision: 3`, `merged_from` naming its scout source and `music_domain: true`.
- **FR-004**: Works already present under C16-R3 MUST be skipped; a work offered by two scouts MUST be merged once.
- **FR-005**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C16.csv`.
- **FR-006**: Empty `entailment`/`limitations` fields of merged contrary items MUST be filled from the text read.
- **FR-007**: The `argument_note` MUST have at most 4 sentences, name only counted or newly merged items, explain the
  joint entailment and concede the strongest counterevidence.
- **FR-008**: Every verification query MUST be logged in `lit/search-log-C16.jsonl` with the tag RP-100.
- **FR-009**: Writes MUST be limited to `lit/C16.json`, `lit/search-log-C16.jsonl`, `lit/screening-C16.csv` and this
  feature directory; no git writes; `.specify/feature.json` untouched.
- **FR-010**: Merged items MUST stay uncounted until the lead's independent re-review; closure reports "counted N +
  merged pending M" and the task ends "implemented, awaiting re-review".
- **FR-011**: Each merged item's directness MUST follow the umbrella definition and any round-2 reviewer label; the
  scout label is kept in a note when it differs.
- **FR-012**: Quotes MUST be under 15 words; open-access full text only.
- **FR-013**: A work offered by two scouts MUST be merged once with one `merged_from` value and a note naming the
  other source.
- **FR-014**: The audit trace (identity, hash, locator, decision per work) MUST be kept inside this feature
  directory.
- **FR-015**: Listening results of merged works (Nelias, Datseris, Senn) MUST be stated as results for the cited
  stimuli and listeners only; no link, contrary entry or note may present them as a quality claim about MidiGenesis
  output.

### Key Entities

- **Reason C16-R3**: id, text, revised text, status, links, contrary, note, argument note.
- **Candidate**: scout source(s), work key, identity fields, locator, finding, entailment or bearing, cache file and
  sha256, proposed verdict.
- **Verification record**: identity result, hash match, locator read, decision with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 distinct candidate works for C16-R3 have a logged decision (the scouts supplied 4 records:
  Senn twice, merged once per FR-013, so 3 screening rows).
- **SC-002**: C16-R3 ends with 3 or more counted full-text links and 1 or more direct links.
- **SC-003**: The argument note has 4 or fewer sentences and 100% of the works it names are counted or merged items of
  C16-R3.
- **SC-004**: 0 files written outside the three permitted lit files and this feature directory.

## Assumptions

- The ledger baseline (3/2) and the matrix agree for C16-R3.
- Existing counted links keep their review verdicts.
- No new literature search is needed (the reason already meets its target, 3 counted / 2 direct, and the scout
  round 3 searches already supplied the candidates, including the strongest contrary works); only verification
  queries are logged.
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C16.json`.
