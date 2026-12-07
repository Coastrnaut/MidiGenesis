# Feature Specification: Evidence C18-R4 (diversity screening detects duplication)

**Feature Branch**: none (research ledger task RP-109; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-109 "Evidence C18-R4" (kind evidence, priority P1) from
`docs/lab/paper/ledger.json`, under the umbrella work package `specs/rp-001-evidence-round2` (RP-WP1). Claim C18:
"A shared album plan can coordinate measurable cross-track constraints while retaining diversity." Reason C18-R4
(supported, text unchanged): "Because diversity screening detects duplication."

## Context and baseline

- Ledger baseline: 2 verified links, 2 direct. Progress after round 2 (`lit/C18.json`, `claim-evidence-matrix.csv`):
  3 counted links, all direct: Yin et al. 2022 (originality vs corpus, symbolic), Ji et al. 2025 SSIMuse (symbolic data
  replication), Batlle-Roca et al. 2024 (audio replication metrics with forced-copy experiment). Argument note present.
- Round-2 review (`lit/review-round2-C15-C16-C18-C19.json`): C18-R4 argument note "sound"; floor statement accurate;
  transfer to within-album duplication conceded.
- Contrary already recorded, both internal limitations of linked works: SSIMuse (a baseline detector beat it on one
  set) and Batlle-Roca et al. (FAD-CLAP failed to detect replication; KL detects without grading).
- Gap: all three counted links concern corpus-to-output copying, not duplication within a generated collection.
- Unreviewed scout candidates (revision 3): `lit/candidates/scout-music/C18-R4.json` with two works: Choi et al. 2025
  (arXiv preprint, de-duplication of the Lakh MIDI Dataset; a possible ISMIR 2025 Zenodo version not verified),
  offered as direct; Sturm and Maruri-Aguilar 2021 (Journal of Creative Music Systems, expert plagiarism screening in
  the AI Music Generation Challenge 2020), offered as indirect.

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

- Q: What does "direct" mean for C18-R4, and how are the two candidates labelled? → A: Lead decision for C18:
  measured on music, symbolic preferred (audio noted). Choi et al. 2025 is direct (automatic duplicate screening
  measured on a symbolic MIDI collection); Sturm and Maruri-Aguilar 2021 is indirect (human expert screening, not a
  measure); both get `music_domain: true`; the lead's re-review label wins.
- Q: Which version of Choi et al. is recorded? → A: The arXiv preprint 2509.16662 (identity via OpenAlex
  W4415251942, PDF `docs/pdf/arxiv-2509.16662.pdf`). The Zenodo record 10.5281/zenodo.17706328 is resolved once; only
  if its title and authors match and it is an ISMIR 2025 paper is it recorded as the published version (both IDs, one
  study); otherwise the venue field says "arXiv preprint" with no published claim.
- Q: Does Sturm and Maruri-Aguilar go into `links` or `contrary`? → A: `links` (indirect): screening caught copies
  (seven transcriptions rejected for plagiarism); the judges' disagreement on every case stays in `counterevidence`
  and motivates reporting a measured, explicit threshold rather than relying on judgement.
- Q: How does the note treat the within-collection transfer gap? → A: Narrow it, not close it: if Choi et al. is
  merged, the note says duplicate screening has been measured inside one symbolic collection (versions of the same
  song, with low recall at high precision), while within-album duplication among generated tracks remains untested;
  the SSIMuse and FAD limits stay conceded; at most 4 sentences.
- Q: How is identity checked for Sturm and Maruri-Aguilar? → A: Crossref for 10.5920/jcms.950 (title, authors, year,
  Journal of Creative Music Systems); the open-access galley PDF `docs/pdf/jcms2021-sturm-ai-challenge.pdf` is hashed.

Checklist review 2026-12-03 (before closing):

- Q: Do the later rounds change what this feature is judged on? → A: This spec governs the RP-109 snapshot. Later
  rounds rewrote the reason and note and relabelled links (Batlle-Roca et al. is now indirect; red team RP-155 in
  `redteam-C18.json` added inter-rater and diversity-metric entries to `contrary`); `review-round3..6-C18.json` govern
  the current reason and note and win over this spec, including which contrary result the note names.
- Q: What if one or both candidates fail verification? → A: Each is decided on its own; nothing is removed, so
  C18-R4 stays at its 3 counted links (3 direct) and the closure reports "counted 3 + merged pending M" (M = 0, 1 or
  2).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason's evidence is complete and verified (Priority: P1)

The paper's integration lead needs C18-R4 to rest on at least 3 verified full-text links, with each scout candidate
merged after verification or dropped with a logged reason, so that a reviewer asking "why do you say screening
detects duplication, and how well?" gets checkable evidence with measured detection limits, including evidence on
duplication within one symbolic collection.

**Why this priority**: P1; Choi et al. is the first candidate measuring duplicate detection inside a symbolic
collection, which narrows the transfer gap the round-2 review conceded.

**Independent Test**: Read reason C18-R4 in `lit/C18.json`: every new entry has identity fields, access full_text,
locator, paraphrase, directness, `music_domain`, cache sha256 and source URL; both candidates appear as merged
entries or logged drops in `screening-C18.csv`.

**Acceptance Scenarios**:

1. **Given** Choi et al. verifies, **When** its finding shows that similarity screens find duplicates in a symbolic
   collection with measured recall at fixed precision, **Then** it is merged into `links` with `revision: 3`,
   `merged_from: "scout-music"`, `music_domain: true`, and its low recall kept in `counterevidence`.
2. **Given** Sturm and Maruri-Aguilar verifies, **When** its finding shows that human screening catches copies but
   judges disagree, **Then** it is merged into `links` as indirect, with the disagreement recorded in `counterevidence`.
3. **Given** a candidate fails any verification (including an unverified published version), **When** screened,
   **Then** it is dropped or recorded as the verified preprint only, with the reason logged, and C18-R4 keeps its 3
   counted links (3 direct).

### User Story 2 - The argument note follows only from counted and newly merged evidence (Priority: P1)

The integration lead needs the C18-R4 note to explain how the links jointly entail the reason, keep the measured
detection floors, and concede that detection is method-dependent and incomplete.

**Why this priority**: A duplication screen without its measured error would overstate what the plan can check.

**Independent Test**: The note has at most 4 sentences, names only counted or newly merged links, and concedes
method dependence (SSIMuse baseline, FAD failure, low recall at high precision if Choi et al. is merged).

**Acceptance Scenarios**:

1. **Given** the merged evidence, **When** the note is revised, **Then** it passes the "why?" and "because" tests and
   states the within-collection transfer honestly (narrowed if Choi et al. is merged, still conceded otherwise).

### Edge Cases

- Choi et al. is a preprint with an unverified published version: identity is checked for the arXiv record; the
  Zenodo record is recorded only if verified, and the preprint and published forms count once.
- Choi et al. reports low recall (about a third of known duplicates at precision 0.9): kept as `counterevidence` of
  the link, not as a separate contrary entry for the same work.
- Sturm and Maruri-Aguilar screen generated tunes against existing tunes by human judgement: "indirect"; it bears on
  screening practice, not on an automatic measure.
- Batlle-Roca et al. is audio; Choi, Yin and SSIMuse are symbolic: the note states the symbolic links first.
- The cached PDF is missing or its hash differs: no merge until a lawful open-access copy is cached and hashed.
- Another agent edits `lit/C18.json` concurrently: implementation waits for the lead's "proceed", re-reads the file
  immediately before each write and changes only C18-R4 keys; the duplicate check is repeated if the file changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C18-R4 MUST end with at least 3 verified full-text links (currently 3 counted); 3 is a target, not a
  cap.
- **FR-002**: C18-R4 MUST keep at least 1 direct link (currently 3 counted direct); otherwise a `no_direct_search`
  one-line string with at least 6 logged queries over 2 or more sources is required.
- **FR-003**: Each scout candidate MUST be verified by the worker before merging: identity via OpenAlex or Crossref
  (arXiv ID through OpenAlex), the cached PDF in `docs/pdf/` with its sha256 recomputed and compared, and the locator
  read in the full text.
- **FR-004**: A verified candidate MUST be merged into `links` or `contrary` by its bearing, keeping all its fields,
  with `revision: 3`, `merged_from: "scout-music"`, `music_domain` and a `verified` record (identity, hash_match,
  locator_read, by, date; data-model.md), and published identifiers for Choi et al. only if verified (research.md
  D4); works already present under C18-R4 MUST be
  skipped; no newly merged work may appear in both lists.
- **FR-005**: Each candidate MUST get one row in `screening-C18.csv` (include, or exclude with the failed check), so a
  dropped candidate is logged as well as a merged one; every
  verification query MUST be logged in `search-log-C18.jsonl`, tagged with "RP-109".
- **FR-006**: The `argument_note` MUST be at most 4 sentences, follow only from counted or newly merged links, keep
  the measured detection floors as figures (Batlle-Roca et al.'s about 5-10% exact-copying floor in audio and, if Choi
  et al. is merged, its recall at about 0.9 precision), and concede method dependence and incomplete recall.
- **FR-007**: Merged entries MUST stay unreviewed; closure reports "counted N + merged pending M" and the feature
  ends "implemented, awaiting re-review". Two lead gates apply: no write to `lit/C18.json` before the lead's
  "proceed" message, and a merged entry counts only after the lead's independent re-review
  (`review-round3-C18.json` or later).
- **FR-008**: Writes MUST be limited to `docs/lab/paper/evidence/literature/C18.json` (reason C18-R4 only),
  `lit/search-log-C18.jsonl`, `lit/screening-C18.csv`, new PDFs in gitignored `docs/pdf/`, and this feature
  directory; no git writes; no ledger edits.
- **FR-009**: Quotes MUST be under 15 words; open access only; no provider spend; the OpenAlex key only as a bearer
  header, never printed or written.

### Key Entities

- **Reason C18-R4**: text, status (supported), links, contrary, argument note.
- **Scout candidate**: work key, identity fields, locator, finding, directness, scout name; outcome.
- **Verification record**: identity source and result, PDF path and sha256, locator checked; logged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of C18-R4 scout candidates (2 entries, 2 works) end as merged link, merged contrary or logged drop.
- **SC-002**: C18-R4 has at least 3 verified full-text links and at least 1 direct link, reported as "counted 3 +
  merged pending M".
- **SC-003**: 0 merged entries lack identity fields, locator, sha256, source URL or `music_domain`.
- **SC-004**: The argument note has at most 4 sentences and names the strongest contrary result (Batlle-Roca et al.:
  FAD-CLAP failed to detect replication), plus Choi et al.'s low recall at high precision if merged.
- **SC-005**: 0 writes outside the allowed files.

## Assumptions

- The lead's "proceed" message gates implementation; another agent edits `lit/C18.json` in Phase A.
- Scout candidates are unreviewed leads until the worker verifies them and the lead re-reviews them.
- Directness labels in the round-2 review files win over worker fields for existing links.
- Ledger baselines are lead-owned; this feature reports counts and does not edit the ledger (the ledger baseline 2/2
  is below the current counted 3/3).
- `tools/integrate.py` is rerun by the lead.
