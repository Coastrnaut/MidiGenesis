# Feature Specification: Evidence C01-R4 (region-scoped regeneration keeps context fixed)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-041, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-041 (`docs/lab/paper/ledger.json`), "Evidence C01-R4", priority P1, ledger
baseline 3 verified / 0 direct (ledger progress and matrix: 4 / 1). Reason C01-R4 (narrowed): "Because region-scoped
regeneration (inpainting/infilling with fixed context) changes a selected span while conditioning on, and leaving in
place, the surrounding material. (Edit-locality mechanism; does not bear on constraint adherence.)"

## Context and baseline

C01-R4 has 4 counted links in `claim-evidence-matrix.csv`: DeepBach (arxiv:1612.01010), the Anticipatory Music
Transformer (arxiv:2306.08620) and MMM (arxiv:2008.06048), all indirect, and Music SketchNet (arxiv:2008.01291,
direct, added in round 2). The round-2 review judged the note "follows; honest": preservation holds by construction
and infilled spans were rated below originals. Remaining gap: preservation of unaffected material is not measured in
any study, and only one direct link exists.

Scout round 3 offered two candidates, both proposed **direct** supporting links (`candidates/scout-music/C01-R4.json`):
- Composer's Assistant (Malandro, ISMIR 2023, doi:10.5281/zenodo.10265291, arXiv 2301.12525): multi-track MIDI
  infilling of user-selected track-measures with the rest as context, beating MMM on 16 of 18 objective comparisons;
- MusIAC (Guo et al., EvoMUSART 2022, doi:10.1007/978-3-031-03789-4_22, arXiv 2202.05528): masked track or bar
  regeneration with control tokens, read in the arXiv version.

Definitions inherited from `specs/rp-001-evidence-round2`. A link beyond the third is allowed only if it adds a
direct study or a different method.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: Composer's Assistant's DOI is a Zenodo (DataCite) DOI that Crossref does not hold; how is identity checked? →
  A: Via OpenAlex (W4318752072) for the DOI and arXiv 2301.12525, plus the ISMIR 2023 proceedings record resolved
  through doi.org; Crossref is not required for DataCite DOIs (umbrella FR-003 allows DataCite).
- Q: The cached PDF is the arXiv copy while the record says "published"; which version was read? → A: The arXiv
  copy. The record keeps the published identity (ISMIR) but the limitation states that the arXiv version was read and
  whether its Sec 6-7 tables match the proceedings version if that is checked; it is not silently relabelled.
- Q: With up to 6 counted links, which ones does the argument note name? → A: The direct ones first (SketchNet plus
  each verified candidate), then at most one indirect link for the mechanism's origin (DeepBach). No counted link is
  removed; the extra links stay as representative breadth. This rule governs the note; where research.md D4's S1
  also lists the Anticipatory Music Transformer and MMM, that draft is superseded (checklist review 2026-12-03).
- Q: Does the expert criticism in Composer's Assistant (melodies lack drive to a cadence) belong in the note? → A:
  Yes, as part of the "locality does not imply seamlessness" concession, alongside SketchNet's below-original
  ratings.
- Q: MusIAC was read only in its arXiv version; which work key is used? → A: The published DOI as work key, with the
  arXiv ID recorded and `version: preprint` (the version read), per the worker brief's one-study-counts-once rule.
- Q: (Lead decision, Phase B) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored; owner instruction);
  `out/paper-cache` is only the legacy fallback named in the umbrella spec.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The edit-locality reason rests on more than one music study (Priority: P1)

The integration lead needs C01-R4 to show region-scoped regeneration on symbolic music in more than one independent
study, so that the reason does not hang on a single direct link.

**Why this priority**: A reviewer can dismiss one study (SketchNet, monophonic, 4 regenerated bars); two further
multi-track MIDI studies make the mechanism representative.

**Independent Test**: In `lit/C01.json`, C01-R4 lists each verified candidate with `directness: direct`, `revision:
3` and `merged_from: scout-music`; failed candidates appear in the screening file with a reason.

**Acceptance Scenarios**:

1. **Given** Composer's Assistant, **When** identity (OpenAlex and doi.org for the Zenodo DOI and arXiv 2301.12525),
   cached PDF hash and the Sec 6-7 locators are verified, **Then** it is merged into `links`.
2. **Given** MusIAC read only in its arXiv version, **When** merged, **Then** `version: preprint` is kept and the
   limitation states that the LNCS version was not read.
3. **Given** a candidate that duplicates a present study or fails a check, **When** verification runs, **Then** it is
   skipped or dropped and logged.

### User Story 2 - The argument note keeps the concession (Priority: P1)

**Independent Test**: The note has at most 4 sentences, names only counted or merged items, states the joint
entailment, and still concedes that preservation is by construction and that infills were rated below originals
(and Composer's Assistant's expert criticism, if merged).

### User Story 3 - Searches and decisions are logged (Priority: P2)

**Independent Test**: The search log and screening file hold one entry per query and per candidate decision.

### Edge Cases

- Composer's Assistant carries two identifiers (Zenodo DOI and arXiv); the published (ISMIR) DOI is the `work_key`
  and both IDs are recorded, counted once. "Preferred" applies to identity only: for both candidates the `version`
  field records the version actually read (`preprint` when the arXiv copy was read) and the limitations say so.
- The arXiv and proceedings tables differ: the figures in `finding` are those of the version read and cached; if the
  open proceedings copy is also read and cached in `docs/pdf/`, its figures are used and `version` becomes
  `published`; any difference found is stated in the limitations, never silently merged.
- Six links would exceed the target of 3; extra links are allowed because they are direct, but the paper may cite
  three (the note picks the most representative).
- Concurrent edits of `lit/C01.json`: implement only after "proceed", re-reading the file first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C01-R4 MUST keep at least 3 verified full-text counted links and at least 1 direct link (baseline 4/1).
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref, cached PDF in
  `docs/pdf/` with matching sha256, locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged with all fields, `revision: 3` and `merged_from: "scout-music"`;
  works already present MUST be skipped; failures MUST be dropped and logged. Each candidate is decided
  independently: if one passes and the other fails, the passing one is merged and the failing one is logged.
- **FR-004**: Directness MUST follow the umbrella definition (mechanism tested on symbolic music).
- **FR-005**: The `argument_note` MUST be at most 4 sentences, name only counted or merged items and concede the
  strongest counterevidence (preservation unmeasured; infills rated below originals).
- **FR-006**: Queries and decisions MUST be logged in `lit/search-log-C01.jsonl` and `lit/screening-C01.csv`.
- **FR-007**: Writes limited to the three permitted lit files; no git writes; `.specify/feature.json` untouched.
- **FR-008**: Merged items stay unreviewed until the lead's re-review; the task ends "implemented, awaiting
  re-review".
- **FR-009**: Quotes under 15 words; open-access full text only; paywalled versions (Springer LNCS) are not
  fetched and no paywall bypass is used; the OpenAlex key is sent only as a bearer header.
- **FR-010**: Identity for DataCite DOIs MUST be checked via OpenAlex and doi.org; the version actually read (arXiv
  or proceedings) MUST be stated in each merged item's limitations.

### Key Entities

- **Reason C01-R4**: id, text, revised text, status (narrowed), links, contrary, argument note.
- **Candidate / verification record**: as in RP-038.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 scout candidates for C01-R4 have a logged decision.
- **SC-002**: C01-R4 direct links equal 1 plus the number of candidates that passed verification (1, 2 or 3), and
  every candidate not counted has an exclude row in `lit/screening-C01.csv`.
- **SC-003**: The note has 4 or fewer sentences; 100% of named works are counted or merged items.
- **SC-004**: 0 files written outside the three permitted lit files.

## Assumptions

- The ledger baseline 3/0 is stale; the matrix count 4/1 is the working baseline.
- No study measures preservation of the unaffected material; this stays a conceded gap, not a search target in this
  task (the no-direct rule is already met).
- Phase B starts only after the lead's "proceed".
