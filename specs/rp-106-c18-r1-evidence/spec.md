# Feature Specification: Evidence C18-R1 (shared sound palette as measurable within-collection consistency)

**Feature Branch**: none (research ledger task RP-106; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-106 "Evidence C18-R1" (kind evidence, priority P1) from
`docs/lab/paper/ledger.json`, under the umbrella work package `specs/rp-001-evidence-round2` (RP-WP1). Claim C18:
"A shared album plan can coordinate measurable cross-track constraints while retaining diversity." Reason C18-R1
(narrowed): "Because a shared sound palette shows up as measurable within-collection timbral consistency in real albums
and artists' catalogues."

## Context and baseline

- Ledger baseline: 2 verified links, 0 direct. Progress after round 2 (`lit/C18.json`, `claim-evidence-matrix.csv`):
  4 counted links (Kell and Tzanetakis 2013, Flexer 2007: indirect; Mandel and Ellis 2005, Nasrullah and Zhao 2019:
  direct), argument note present. All four are audio studies; Mandel and Nasrullah share a data lineage (LabROSA).
- Round-2 review (`lit/review-round2-C15-C16-C18-C19.json`, reviewer independent-rereview-round2-c): note "sound with
  edits" (say classifiers do markedly better when test songs share albums with training songs, which the authors
  attribute largely to production; Kim et al. hypothesise with one example rather than show it). The review-fix pass
  (commit 560379dd) appears to have applied these edits; this feature confirms them against the review text.
- Contrary already recorded: Kim, Williamson and Pilli 2006 ("album effect" may be production and mastering imprint).
- Unreviewed scout candidate (revision 3): `lit/candidates/scout-music/C18-R1.json` with one work, Flexer and Schnitzer
  2009 (SMC, "Album and Artist Effects for Audio Similarity at the Scale of the Web"), offered as a direct link.
- No scout-contra entry bears on R1 (`scout-contra/C18.json` targets C18-R3 only).

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-001-evidence-round2` (not re-asked): a no-direct closure needs at least 6 logged
queries across 2 or more sources; argument note at most 4 sentences; 3 links is a target, not a cap.

Standing lead decisions (2026-12-03, recorded here, not re-asked):

- PDF cache is `docs/pdf/`; `out/paper-cache` (and the research worktree's copy) is only a legacy fallback.
- Directness labels in the round-2 review files and the matrix win over worker fields; every merged link also gets
  `"music_domain": true/false`.
- `no_direct_search`, if ever needed, is a one-line string; the full query trail goes in `lit/search-log-C18.jsonl`,
  tagged with the RP id.
- The reviewer checklist (`checklists/evidence.md`) stays open for the independent reviewer; when implement flags it,
  note it and proceed.
- `lit/C18.json` was updated by the review-fix pass (commit 560379dd); re-read it before any edit.
- Closure counts only reviewed (counted) links: merged links end "implemented, awaiting re-review" and the report
  reads "counted N + merged pending M". Ledger baselines are lead-owned: report, do not edit.

Resolved autonomously with documented defaults (no owner questions asked):

- Q: What does "direct" mean for C18-R1? → A: Lead decision for C18: measured on music, symbolic preferred; an audio
  study is direct but its entry notes "audio" in `limitations`. Flexer and Schnitzer 2009 is therefore a direct
  candidate (audio, `music_domain: true`); the lead's re-review label wins.
- Q: How is identity checked for a Zenodo DOI, which Crossref does not hold? → A: OpenAlex (W2170096380) plus DOI
  resolution of both the concept DOI 10.5281/zenodo.849592 and the version record 849593; title, authors, year and
  venue (SMC 2009) must match the scout entry; the resolved DOI is recorded as found.
- Q: Is Flexer and Schnitzer 2009 a duplicate of the counted Flexer 2007 link? → A: No: a different study, dataset
  (254,398 web-shop previews vs ISMIR genre sets) and question (album vs artist effect); it is merged as a separate
  link, but the note must not present it as confirmation by an independent group.
- Q: Does the round-2 wording fix still need to be applied? → A: Check first: the current note already says
  classifiers do markedly better when test songs share albums with training songs and that Kim et al. hypothesise
  with one example; if the wording matches the review comment it is kept verbatim except for adding the merged
  evidence, and the check is recorded in the feature's audit notes.
- Q: Which counterevidence must the note concede after the merge? → A: Production imprint (Kim et al.), plus Flexer
  and Schnitzer's own result that the rhythm feature showed almost no album effect (consistency is timbral only); the
  MIDI palette analogue stays untested.

Checklist review 2026-12-03 (before closing):

- Q: Do the later rounds change what this feature is judged on? → A: This spec governs the RP-106 snapshot
  (verification, merge and the note as RP-106 wrote it, recorded in `audit.md`). Later rounds rewrote the reason and
  the note: red team RP-155 (`redteam-C18.json`, concede) and `review-round3..6-C18.json` (round 4 why-test moved the
  concession into the note and restricted the reason to the measurable property; round 4 added the symbolic
  `no_direct_search` trail). FR-006's "keep the round-2 reviewer wording" binds the RP-106 note; the current note in
  `lit/C18.json` is governed by those review files, which win.
- Q: What happens to the counts if the candidate fails verification? → A: Nothing is removed: C18-R1 stays at its 4
  counted links (2 direct), the drop is logged, and the closure reports "counted 4 + merged pending 0".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason's evidence is complete and verified (Priority: P1)

The paper's integration lead needs C18-R1 to rest on at least 3 verified full-text links, with the scout candidate
either merged after the worker's own verification or dropped with a logged reason, so that a reviewer asking "why do
you say a shared palette is measurable in real collections?" gets checkable, representative evidence.

**Why this priority**: R1 is the weakest-baselined C18 reason (P1); all its evidence is audio and confounded with
production, so every added link must be verified and its limits stated.

**Independent Test**: Read reason C18-R1 in `lit/C18.json`: every link has identity fields as resolved, access
full_text, locator, paraphrase, directness, `music_domain`, cache sha256 and source URL; the scout candidate appears
as a merged link, a merged contrary entry or a logged drop in `screening-C18.csv`.

**Acceptance Scenarios**:

1. **Given** the scout candidate's identity, cached PDF hash and locator all check out, **When** its finding supports
   measurable within-album timbral consistency, **Then** it is merged into `links` with all its fields kept,
   `revision: 3`, `merged_from: "scout-music"` and `music_domain: true`.
2. **Given** the candidate fails identity, hash or locator verification, **When** screened, **Then** it is not merged,
   the reason is logged in the screening file, and C18-R1 stays at its 4 counted links (2 direct).
3. **Given** the candidate is the same study as a link already under C18-R1 (any version), **When** merging, **Then**
   it is skipped.

### User Story 2 - The argument note follows only from counted and newly merged evidence (Priority: P1)

The integration lead needs the C18-R1 argument note to explain how the links jointly entail the reason, keep the
round-2 reviewer wording, and concede the production-imprint counterevidence.

**Why this priority**: The owner's assertion-outline definition requires argumentation and answered
counterarguments, not a citation list.

**Independent Test**: The note has at most 4 sentences, names only counted or newly merged links, uses the reviewed
"classifiers do markedly better ... album effect" framing, and concedes Kim et al. (production imprint) and the
untested MIDI palette analogue.

**Acceptance Scenarios**:

1. **Given** the merged evidence, **When** the note is revised, **Then** it passes the "why?" and "because" tests for
   the narrowed reason and does not say that a shared palette causes the consistency or that album coherence is
   perceived.

### Edge Cases

- The scout's work key is the Zenodo concept DOI (849592) while its URL is a version record (849593): identity is
  checked on both and the resolved DOI recorded; a mismatch in title, authors or year blocks the merge.
- The candidate shares its first author with an existing link (Flexer 2007): it is a different study and dataset, so
  it is not a duplicate, but the note must not count it as independent confirmation by a different group.
- The candidate is audio, not symbolic: it is "direct" only under this feature's definition (measured on music),
  and its limitations must say that MIDI palette consistency is untested.
- The cached PDF is missing or its hash differs: the candidate is not merged until a lawful open-access copy is cached
  and hashed; no paywall bypass.
- Another agent edits `lit/C18.json` concurrently: implementation waits for the lead's "proceed", re-reads the file
  immediately before each write and changes only C18-R1 keys (research.md D6); if the file changed since
  verification, the C18-R1 duplicate check is repeated before merging.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C18-R1 MUST end with at least 3 verified full-text links (currently 4 counted); 3 is a target, not a
  cap.
- **FR-002**: C18-R1 MUST keep at least 1 direct link (currently 2 counted direct); if none existed, a
  `no_direct_search` one-line string with a trail of at least 6 logged queries over 2 or more sources would be
  required.
- **FR-003**: The scout candidate MUST be verified by the worker before merging: identity via OpenAlex or a DOI
  registry, the cached PDF in `docs/pdf/` with its sha256 recomputed and compared, and the locator read in the full
  text.
- **FR-004**: A verified candidate MUST be merged into `links` or `contrary` by its bearing, keeping all its fields,
  with `revision: 3`, `merged_from: "scout-music"`, `music_domain` and a `verified` record (identity, hash_match,
  locator_read, by, date; data-model.md); a work already present under C18-R1 MUST be
  skipped; no work may appear in both lists.
- **FR-005**: A candidate that fails any check MUST be dropped with the reason logged in `screening-C18.csv`; every
  verification query MUST be logged in `search-log-C18.jsonl`, tagged with "RP-106".
- **FR-006**: The `argument_note` MUST be at most 4 sentences, follow only from counted or newly merged links, keep
  the round-2 reviewer wording, and concede the production-imprint counterevidence, the timbre-only scope (no rhythm
  album effect) if Flexer and Schnitzer is merged, and the untested MIDI analogue.
- **FR-007**: Merged links MUST stay unreviewed (no verdict written by the worker); closure reports "counted N +
  merged pending M" and the feature ends "implemented, awaiting re-review". Two lead gates apply: no write to
  `lit/C18.json` before the lead's "proceed" message, and a merged link counts only after the lead's independent
  re-review (`review-round3-C18.json` or later).
- **FR-008**: Writes MUST be limited to `docs/lab/paper/evidence/literature/C18.json` (reason C18-R1 only),
  `lit/search-log-C18.jsonl`, `lit/screening-C18.csv`, new PDFs in gitignored `docs/pdf/`, and this feature
  directory; no git writes; no ledger edits.
- **FR-009**: Quotes MUST be under 15 words; open access only; no provider spend; the OpenAlex key only as a bearer
  header, never printed or written.

### Key Entities

- **Reason C18-R1**: text, revised text, status (narrowed), links, contrary, argument note.
- **Scout candidate**: work key, identity fields, locator, finding, directness, scout name; verification outcome
  (merge to links, merge to contrary, drop with reason).
- **Verification record**: identity source and result, PDF path and sha256, locator checked; logged in the search log
  and screening file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of C18-R1 scout candidates (1 entry, 1 work) end as merged link, merged contrary or logged drop.
- **SC-002**: C18-R1 has at least 3 verified full-text links and at least 1 direct link, reported as "counted 4 +
  merged pending M".
- **SC-003**: 0 merged entries lack identity fields, locator, sha256, source URL or `music_domain`.
- **SC-004**: The argument note has at most 4 sentences and names the strongest contrary result (production imprint).
- **SC-005**: 0 writes outside the allowed files.

## Assumptions

- The lead's "proceed" message gates implementation; another agent edits `lit/C18.json` in Phase A.
- Scout candidates are unreviewed leads, not evidence, until the worker verifies them and the lead re-reviews them.
- Directness labels in the round-2 review files win over worker fields for existing links.
- Ledger baselines and progress fields are lead-owned; this feature reports counts and does not edit the ledger.
- `tools/integrate.py` is rerun by the lead, not by this feature.
