# Feature Specification: Evidence C20-R2 (a fixed shared data and evaluation interface isolates a swapped component)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-115, P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-115 Evidence C20-R2 (a fixed shared data and evaluation interface isolates a swapped
component). Merge scout-repro candidates for C20-R2 (mirdata ISMIR 2019 doi:10.5281/zenodo.3527749; Six et al. TISMIR
2018 doi:10.5334/tismir.4) after own verification; set revision 3, merged_from, music_domain; update argument note;
writes only lit/C20.json (C20-R2), search-log-C20.jsonl, screening-C20.csv; ends implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C20 (pillar P4): an openly documented platform can
serve as a reproducible computational research instrument, limited to the deterministic offline path.

Reason C20-R2 (status `narrowed`), original text "Because interfaces allow component substitution."; revised text:
holding a shared, openly implemented data and evaluation interface fixed while swapping one component isolates that
component's effect; otherwise implementation and setup differences confound comparisons.

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C07-C08-C09-C20.json`):

- Counted links: 2, both direct.
  - Raffel et al. 2014, mir_eval: a transparent implementation of common MIR metrics (ISMIR).
  - Musgrave et al. 2020, a metric learning reality check (ECCV; doi:10.1007/978-3-030-58595-2_41).
- Not counted (partial): MusPy (Dong et al. 2020, arXiv 2008.01951) and MARBLE (Yuan et al. 2023, arXiv 2306.10548;
  its example varies model size and architecture as well as method, so it does not isolate one component).
- Contrary: mir_eval Sec 5 (a shared implementation still embeds its own design choices).
- Ledger baseline 2 verified, 2 direct; acceptance needs at least 3 verified links. This is the one C20 reason below
  target. The round-2 argument-note fix (MARBLE only as illustration) is already applied.

Scout candidates (revision 3, unreviewed; both cached in `docs/pdf/`):

| Candidate | Source file | Scout verdict | Scout directness |
|---|---|---|---|
| Bittner et al. 2019, mirdata: software for reproducible usage of datasets, ISMIR (doi:10.5281/zenodo.3527749) | `scout-repro/C20-R2.json` | include | direct |
| Six et al. 2018, a case for reproducibility in MIR (fingerprinter replication), TISMIR (doi:10.5334/tismir.4) | `scout-repro/C20-R2.json` | include | indirect |

No `scout-contra/C20.json` candidate targets C20-R2.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` and the lead's standing decisions reused).

- Q: What does "direct" mean for C20-R2, and how are the two candidates labelled? → A: The lead's C20 rule:
  reproducibility or documentation tested on research software or a music-computing instrument. mirdata measured
  metric differences from loader and dataset-copy variants on MIR tasks: direct. Six et al. measured how a
  replication of an MIR system compared with the original under differing setups: direct under the C20 rule, which
  overrides the scout's "indirect"; the relabel is logged. Both `music_domain: true`.
- Q: The round-2 review labelled MARBLE "indirect" under the older symbolic-only rule; is it relabelled? → A: No.
  Round-2 labels of existing links win; the inconsistency with the C20 rule is reported to the lead, not edited here.
  (Checklist review 2026-12-03: at implement the file actually held "direct" for MARBLE; `verification.md` reports
  the label as found, unchanged, which is what this answer requires. The round-4 re-review later relabelled it.)
- Q: Does a link that shows only the confound (not its removal) count toward the 3-link target? → A: Yes, as support
  for the reason's "otherwise implementation and setup differences confound comparisons" clause, with its entailment
  saying so; the note must name which links carry "isolates" (mir_eval, Musgrave et al.) and which only the confound.
- Q: What if fewer than 3 supporting links remain after screening the two scout candidates? → A: Run at least 6 new
  RP-115-tagged queries over at least 2 sources (OpenAlex with the bearer key, per-page at most 10, and Crossref) for a
  study that held a shared data or evaluation interface fixed and measured the effect of swapping one component; a
  verified hit is merged with `"merged_from": "rp-115-search"`; otherwise the shortfall is reported.
- Q: Where is the PDF cache, how are rows tagged, and what note revision is set? → A: `docs/pdf/` (standing lead
  decision; `out/paper-cache` only a legacy fallback). Screening `reason` text starts "RP-115:"; search-log `notes`
  start "RP-115". `argument_note_revision` is created on C20-R2 with value 3 (worker note, lead pass after round 2,
  this rewrite). Closure is reported as "counted 2 + merged pending M", ending "implemented, awaiting re-review".
- Q (checklist review 2026-12-03): How do later rounds relate to this spec? → A: This spec governs the snapshot this
  feature delivered (revision-3 merges, note revision 3, `verification.md`). Later independent re-reviews
  (`lit/review-round3-C20.json` to `review-round5-C20.json`) and the RP-157 red-team merges (`merged_from:
  "redteam-RP-157"`) may count, relabel or add entries (including MARBLE's label) and rewrite the note; those changes
  are governed by the review files, not by this spec. The note is now at revision 5. The 4-sentence limit and revision
  number of FR-009, FR-014 and SC-004 bind the note as this feature wrote it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - C20-R2 reaches three verified links (Priority: P1)

The integration lead needs C20-R2 to rest on at least three verified works showing that differences in data or
evaluation code confound comparisons and that a shared, fixed interface removes them, so the "isolates a component"
step is measured rather than asserted.

**Why this priority**: C20-R2 is P1 and the only C20 reason below the 3-link target (2 counted).

**Independent Test**: open `lit/C20.json` reason C20-R2; every new link has identity fields, a `docs/pdf` cache path
with matching sha256, a locator, a paraphrased finding, directness, `music_domain`, `revision: 3` and `merged_from`.

**Acceptance Scenarios**:

1. **Given** mirdata's measured result that loader or data-version differences change reported metric values, **When**
   it passes identity, cache and locator checks, **Then** it is merged into `links` with its limitation stated (it does
   not itself run a swap experiment through the shared loader).
2. **Given** Six et al., whose replication could only compare correlations because setups differed, **When** screened,
   **Then** it is merged only if the locator shows setup differences confounding the comparison; otherwise it is
   excluded and logged.
3. **Given** a candidate fails any check, **When** screening runs, **Then** it is not merged and the reason is logged.

### User Story 2 - Directness follows the C20 rule (Priority: P1)

**Independent Test**: each new entry's directness follows the C20 rule; a change from the scout label is logged;
counted and partial links keep their round-2 labels.

**Acceptance Scenarios**:

1. **Given** both counted links are direct, **When** the feature closes, **Then** no `no_direct_search` is added.

### User Story 3 - The argument note keeps the isolation step honest (Priority: P1)

**Independent Test**: the note has at most 4 sentences, cites only counted or newly merged works, separates
"differences confound" evidence from "a fixed interface isolates" evidence, and concedes that a fixed interface fixes
its own design choices and dataset biases.

**Acceptance Scenarios**:

1. **Given** the merged set, **When** the note is rewritten, **Then** it says which links show the confound and which
   show its removal, and keeps the concession.

### Edge Cases

- mirdata and Six et al. are also candidates for C20-R1 and C20-R4: each reason decides on its own locator.
- mirdata is an ISMIR paper with a Zenodo DOI: identity via DataCite/Zenodo and OpenAlex.
- A candidate shows only the confound (not its removal): it may support the "otherwise ... confound" half, stated as
  such; it cannot alone carry "isolates".
- A cached PDF is missing or its sha256 differs: re-fetch into `docs/pdf`; if impossible, drop and log.
- Both candidates fail: the shortfall (2 of 3) is reported as unmet, never padded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every merged candidate MUST have its identity confirmed against OpenAlex plus Crossref (journal DOIs) or
  DataCite (the Zenodo DOI of mirdata).
- **FR-002**: Every merged candidate MUST have a lawful open-access full text under `docs/pdf` whose recomputed sha256
  equals the recorded value, with its source URL recorded; on a mismatch the Edge Case rule applies.
- **FR-003**: Every merged candidate's locator MUST be read by this feature's worker; finding paraphrased in at most 2
  sentences, quotes under 15 words, numbers matching the text.
- **FR-004**: Merged entries MUST keep all scout fields and add `"revision": 3`, `"merged_from"` (`"scout-repro"`, or
  `"rp-115-search"` for FR-013 hits), `"music_domain": true|false` and a `verification` block (data-model.md); the
  per-candidate audit table is `specs/rp-115-c20-r2-evidence/verification.md`.
- **FR-005**: Each merged link's entailment MUST start "confound:" (differences in data, loader or setup changed or
  blocked a comparison) or "isolation:" (a fixed shared interface removed such differences, shown by a measured
  component swap), per research.md D2 and contract item 2.
- **FR-006**: Works already present in C20-R2 MUST be skipped and logged.
- **FR-007**: Failed or excluded candidates MUST be logged in `screening-C20.csv` and `search-log-C20.jsonl`, tagged
  RP-115.
- **FR-008**: Directness MUST follow the C20 rule (reproducibility or documentation tested on research software or
  music-computing instruments); round-2 labels of existing links are not changed.
- **FR-009**: The C20-R2 `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works, and
  concede the strongest counterevidence (a fixed interface fixes its own design choices and dataset biases).
- **FR-010**: Writes MUST be limited to the C20-R2 object of `lit/C20.json`, `lit/search-log-C20.jsonl` and
  `lit/screening-C20.csv`; no git writes, no `.specify/feature.json`, no master artifacts.
- **FR-011**: Merged entries MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review" and
  reports "counted N + merged pending M".
- **FR-012**: MusPy and MARBLE MUST stay partial and unchanged; the note may cite MARBLE only as illustration.
- **FR-013**: If fewer than 3 supporting links remain after scout screening, at least 6 RP-115-tagged queries over at
  least 2 sources (OpenAlex with the bearer key, per-page at most 10, and Crossref) MUST be run for a further
  fixed-interface study; a verified hit gets `"merged_from": "rp-115-search"`. A hit is eligible only if its full text
  is read, it passes FR-001 to FR-003 like a scout candidate, and its locator reports a measured component swap under
  a fixed interface or a measured confound; topical matches without such a measurement are screened out and logged.
- **FR-014**: The C20-R2 object MUST gain `argument_note_revision: 3` with the rewritten note.

### Key Entities

- **Reason C20-R2**: text, revised text, status, links, contrary, note, argument note.
- **Link**: identity fields, access, locator, finding, entailment, limitations, directness, cache file and sha256,
  revision, merged_from, music_domain.
- **Screening row / search-log line**: the decision trail per candidate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 scout candidates for C20-R2 have a screening decision with reason.
- **SC-002**: C20-R2 holds at least 3 counted or newly merged supporting links (baseline 2), or the shortfall is
  reported.
- **SC-003**: 100% of merged entries carry identity, sha256, locator, finding, directness, `music_domain`, revision 3
  and merged_from.
- **SC-004**: The note has at most 4 sentences and names which links carry "isolates" and which only show the confound.
- **SC-005**: No file outside the three permitted lit files changes during implement.

## Assumptions

- The lead commits; no git writes here; re-review and counting are the lead's.
- 3 links is a target, not a cap.
- Both candidates concern music (`music_domain: true`).
- Phase B starts only after the lead's "proceed".
- Access limits from `lit/WORKER-BRIEF.md` and the RP brief apply (OpenAlex bearer key, per-page at most 10, open access).
