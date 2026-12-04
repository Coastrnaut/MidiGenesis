# Feature Specification: Evidence C16-R4 (genre-conditioned ranges avoid universal thresholds)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-101, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-101 (`docs/lab/paper/ledger.json`), "Evidence C16-R4", priority P2, baseline
3 verified / 1 direct. Reason C16-R4: "Because genre-conditioned ranges avoid universal thresholds." (revised text:
same; status supported).

## Context and baseline

Claim C16: explicit rhythmic and expressive parameters can improve control of measurable performance attributes
(revised claim in `lit/C16.json`: targets for these attributes must be style-relative, human-referenced ranges, not
maxima).

C16-R4 has 3 counted links in `claim-evidence-matrix.csv`: Gouyon and Dixon 2004 (ismir:2004-151, indirect), Dixon
et al. 2004 (ismir:2004-165, indirect) and Yang and Lerch 2020 (doi:10.1007/s00521-018-3849-7, direct). The two
ballroom papers share one corpus and count as one line of evidence (argument note). Contrary items: Witek et al. 2014,
Syncopation creates the sensation of groove (doi:10.3389/fpsyg.2014.01036, moderate rather than maximal syncopation
maximises groove) and Gouyon and Dixon Sec 5 (54 of 698 excerpts outside their style's tempo range). The round-2
review judged the argument note "sound with edit" (the 79% tempo-independent figure is cited from another paper);
the review-fix pass (commit f274dff4) appears to have applied it.

Scout round 3 offered three candidates (`candidates/scout-theory/C16-R4.json`), all proposed include with scout
label direct:
- Nelias et al. 2022 (doi:10.1038/s42005-022-00995-z, Communications Physics): across 456 jazz solos, downbeat delay
  and swing ratio vary with tempo (nonlinear trend). Cached `docs/pdf/nelias2022-commphys-swing.pdf`. Also offered for
  C16-R3 with a different finding.
- Srinivasamurthy et al. 2017, Aspects of Tempo and Rhythmic Elaboration in Hindustani Music: A Corpus Study
  (doi:10.3389/fdigh.2017.00020, Frontiers in Digital Humanities): tempo classes per lay and cycle durations spanning
  about five tempo octaves with tal-specific distributions. Cached `docs/pdf/srinivasamurthy2017-fdigh-hindustani.pdf`.
- Polak et al. 2016/2017, Rhythm histograms and musical meter: A corpus study of Malian percussion music
  (doi:10.3758/s13423-016-1093-7, Psychonomic Bulletin and Review): onset frequency per metrical position did not
  mirror metrical accent, unlike Western corpora. Cached `docs/pdf/polak2016-pbr-malian.pdf`.

The candidates add non-ballroom, non-Western lines of evidence, which addresses the stated gap "genre-dependence
evidence is mostly audio (ballroom, one corpus)".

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
  `merged_from: "scout-theory"`, do not raise the counted total, and the reason reports "counted 3 + merged pending
  M"; the task ends "implemented, awaiting re-review".
- Q: Which directness labels do the candidates get (scout said direct for all three)? → A: No round-2 reviewer
  labels exist, so the umbrella definition applies, with the reviewer's precedent on this reason (the audio ballroom
  studies are indirect): Nelias measures tempo dependence on symbolic transcriptions and is proposed direct (narrowed:
  within one style, by tempo); Srinivasamurthy (audio annotations, Hindustani) and Polak (onsets annotated from audio,
  Malian jembe) are proposed indirect. Scout labels are kept in a note; every merged link gets `music_domain: true`.
- Q: Does Nelias's within-style tempo dependence entail a genre-conditioned range? → A: Only partly: it shows that a
  single fixed value misfits even inside one style, which supports "avoid universal thresholds" but not "condition
  on genre". The entailment says so; the verdict stays "supports" for the threshold half and the note states the
  limit.
- Q: Does the 4-sentence argument-note limit bind the note after later review rounds? → A: It binds the note this
  task writes (checked at this task's closure, SC-003). Later red-team (RP-153) and independent re-review rounds may
  lengthen the note to answer their findings; those changes are governed by the review files
  (`lit/review-round*-C16.json`, `lit/redteam-C16*.json`) and by the node's word budget in RP-133, not by this task.
- Q: What is the difference between "answered" and "conceded" counterevidence in FR-006? → A: Answered: the note
  states why the counterevidence does not defeat the reason as worded (overlapping style ranges and outliers are an
  argument for ranges with tolerance, not for one universal threshold; Witek's moderate optimum is an argument for
  ranges rather than maxima). Conceded: the note states that the counterevidence holds and narrows the reason to
  exclude it. Either is acceptable; the note must say which applies to each item it names.
- Q: Where do the per-candidate audit trace tables go? → A: Inside this feature directory (the plan's research and
  data-model files), not in `lit/`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates are verified and merged or dropped (Priority: P1)

The paper's integration lead needs each of the three candidates verified (identity, cached full text, locator) and
merged in its proposed role, so that the re-reviewer sees complete, traceable items.

**Why this priority**: Unverified candidates cannot enter the evidence base; this is the feature's core work.

**Independent Test**: Each candidate has a screening row with a decision; merged items appear in the C16-R4 links
with all fields, `revision: 3`, `merged_from: "scout-theory"` and `music_domain: true`.

**Acceptance Scenarios**:

1. **Given** a candidate whose DOI resolves to the recorded metadata, whose cached PDF hash matches and whose locator
   supports the finding, **When** verified, **Then** it is merged as a link.
2. **Given** a candidate failing any check, **When** verified, **Then** it is not merged and the reason is logged.
3. **Given** a finding that shows within-style (tempo) dependence rather than between-genre dependence (Nelias),
   **When** merged, **Then** its entailment and limitations say so.

### User Story 2 - The argument note follows from counted or merged items and concedes the counterevidence (Priority: P1)

The lead needs the C16-R4 argument note to show, in at most 4 sentences, how the links jointly entail the reason and
to answer the strongest counterevidence (style ranges overlap and have outliers; moderate, not maximal, values are
optimal, so even within a style the target is not monotone).

**Independent Test**: Every work named in the note is a counted link or a merged item of C16-R4; the note has 4 or
fewer sentences; the ballroom pair is still described as one line of evidence and the 79% caveat is kept.

**Acceptance Scenarios**:

1. **Given** Srinivasamurthy and Polak merged, **When** the note is updated, **Then** it says the new lines are
   audio or annotated-corpus analyses of non-Western traditions, pending re-review, and that none tests generated
   MIDI; Nelias (symbolic transcriptions of human solos) does not test generated MIDI either, so transfer of any
   range to MidiGenesis defaults is an inference, stated as such.

### User Story 3 - Verification queries and decisions are logged (Priority: P2)

**Independent Test**: `lit/search-log-C16.jsonl` has one entry per verification query tagged RP-101, and
`lit/screening-C16.csv` has one row per candidate decision for C16-R4.

### Edge Cases

- A cached PDF hash differs from the recorded sha256: re-fetch from the recorded open-access URL and re-hash, or drop;
  both hashes are logged.
- A finding's numbers (456 solos, about five tempo octaves, onset proportions per metrical position) differ from the
  text read at the locator: the finding is corrected from the text, or the candidate is dropped; the mismatch is
  logged in the screening row.
- Polak's year differs between online (2016) and issue (2017): the Crossref record wins and both are noted.
- Nelias is merged under C16-R3 too: the two entries carry different findings and locators; neither blocks the other.
- Another agent edits `lit/C16.json`: implement waits for "proceed" and re-reads the file before writing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C16-R4 MUST keep at least 3 counted full-text links and at least 1 direct link (baseline 3/1).
- **FR-002**: Each candidate MUST be verified before merging: identity via Crossref (and OpenAlex where available),
  the cached PDF in `docs/pdf/` with its sha256, and the locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged into `links` keeping all its fields, with `revision: 3`,
  `merged_from: "scout-theory"` and `music_domain: true`.
- **FR-004**: Works already present under C16-R4 MUST be skipped.
- **FR-005**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C16.csv`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, name only counted or newly merged items, explain the
  joint entailment and answer or concede the strongest counterevidence.
- **FR-007**: Every verification query MUST be logged in `lit/search-log-C16.jsonl` with the tag RP-101.
- **FR-008**: Writes MUST be limited to `lit/C16.json`, `lit/search-log-C16.jsonl`, `lit/screening-C16.csv` and this
  feature directory; no git writes; `.specify/feature.json` untouched.
- **FR-009**: Merged items MUST stay uncounted until the lead's independent re-review; closure reports "counted N +
  merged pending M" and the task ends "implemented, awaiting re-review".
- **FR-010**: Each merged item's directness MUST follow the umbrella definition and any round-2 reviewer label; the
  scout label is kept in a note when it differs.
- **FR-011**: Quotes MUST be under 15 words; open-access full text only.
- **FR-012**: Nelias's entailment MUST state that it shows within-style (tempo) dependence, not between-genre
  dependence.
- **FR-013**: The audit trace (identity, hash, locator, decision per candidate) MUST be kept inside this feature
  directory.

### Key Entities

- **Reason C16-R4**: id, text, revised text, status, links, contrary, note, argument note.
- **Candidate**: scout source, work key, identity fields, locator, finding, entailment, cache file and sha256,
  proposed verdict.
- **Verification record**: identity result, hash match, locator read, decision with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 scout candidates for C16-R4 have a logged decision.
- **SC-002**: C16-R4 ends with 3 or more counted full-text links and 1 or more direct links.
- **SC-003**: The argument note has 4 or fewer sentences and 100% of the works it names are counted or merged items of
  C16-R4.
- **SC-004**: 0 files written outside the three permitted lit files and this feature directory.

## Assumptions

- The ledger baseline (3/1) and the matrix agree for C16-R4.
- Existing counted links keep their review verdicts.
- No new literature search is needed (the reason already meets its target, 3 counted / 1 direct, and the scout
  round 3 searches already supplied non-ballroom candidates for the stated gap); only verification queries are logged.
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C16.json`.
