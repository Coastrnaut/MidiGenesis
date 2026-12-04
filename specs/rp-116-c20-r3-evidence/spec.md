# Feature Specification: Evidence C20-R3 (negative findings delimit hypotheses)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-116, P2)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-116 Evidence C20-R3 (negative findings delimit hypotheses). Merge the scout-repro
candidate for C20-R3 (Sturm 2013, The GTZAN dataset: its contents, its faults, their effects on evaluation, arXiv
1306.1461) after own verification; set revision 3, merged_from, music_domain; update argument note; writes only
lit/C20.json (C20-R3), search-log-C20.jsonl, screening-C20.csv; ends implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C20 (pillar P4): an openly documented platform can
serve as a reproducible computational research instrument, limited to the deterministic offline path. R3 is why a
research instrument should report negative results (for example X7's composite score not beating a random ranking).

Reason C20-R3 (status `supported`; `revised_text: "same"`): "Because negative findings delimit hypotheses."

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C07-C08-C09-C20.json`):

- Counted links: 3, all direct (re-evaluations whose negative results narrowed what the field could claim).
  - Ferrari Dacrema et al. 2019, neural recommendation progress (doi:10.1145/3298689.3347058).
  - Melis et al. 2018, evaluation of neural language models (arXiv 1707.05589).
  - Musgrave et al. 2020, a metric learning reality check (doi:10.1007/978-3-030-58595-2_41).
- Contrary: none. The note says "No contrary study was found"; the search log holds no query tagged for an R3 contrary
  search. Screened out earlier: Lipton and Steinhardt 2018 (position piece).
- Ledger baseline 3 verified, 3 direct; target met. Round-2 review: "accept".
- None of the counted links concerns music.

Scout candidate (revision 3, unreviewed; cached in `docs/pdf/`):

| Candidate | Source file | Scout verdict | Scout directness |
|---|---|---|---|
| Sturm 2013, The GTZAN dataset: its contents, its faults, their effects on evaluation, and its future use (arXiv 1306.1461, preprint) | `scout-repro/C20-R3.json` | include | direct |

No `scout-contra/C20.json` candidate targets C20-R3.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` and the lead's standing decisions reused).

- Q: How is Sturm 2013 labelled? → A: Under the lead's C20 rule (reproducibility or documentation tested on research
  software or music-computing instruments) it is direct: it re-evaluated five music genre-recognition systems on a
  corrected benchmark. `music_domain: true`. Its preprint status and the author's own systems among those tested are
  recorded as limitations; whether it counts is the re-reviewer's decision.
- Q: Is a published version of Sturm 2013 searched for? → A: Yes, once, through OpenAlex (title search). If a
  peer-reviewed version of the same study exists and is open access, it becomes the work key and the read version is
  stated; otherwise the arXiv key stays and the query is logged.
- Q: Is the contrary search run even though the target is met? → A: Yes. The note's "no contrary study was found" is
  currently unbacked by any tagged query, and the RP-157 red team will probe it; at least 6 RP-116-tagged queries over
  at least 2 sources (OpenAlex with the bearer key, per-page at most 10, and Crossref) are run before the sentence is
  kept. If the search is not run, the sentence is removed.
- Q: What counts as contrary evidence for R3? → A: A verified study showing that negative results did not narrow what
  a field held (ignored, not taken up, or later reversed by better-tuned replication). Evidence that negative results
  are published less often (publication bias) is context about frequency, not contrary, and is recorded in the note's
  concession only if read and verified.
- Q: Where is the PDF cache, how are rows tagged, and what note revision is set? → A: `docs/pdf/` (standing lead
  decision; `out/paper-cache` only a legacy fallback). Screening `reason` text starts "RP-116:"; search-log `notes`
  start "RP-116". `argument_note_revision` is created on C20-R3 with value 2 (revision 1 is the worker note accepted in
  round 2). Closure is "counted 3 + merged pending M", "implemented, awaiting re-review".
- Q (checklist review 2026-12-03): What if OpenAlex refuses calls (HTTP 429)? → A: No keyless or anonymous OpenAlex
  fallback (owner rule). Identity then uses the DataCite record of the arXiv DOI (10.48550/arXiv.1306.1461), the
  published-version check uses a Crossref title search, and the contrary search counts Crossref plus Europe PMC as its
  2 sources; the 429 is logged. This is what was delivered (`verification.md`): OpenAlex quota exhausted on
  2026-12-03, 7 contrary queries over Crossref and Europe PMC.
- Q (checklist review 2026-12-03): Where does a contrary-search hit go if it qualifies rather than contradicts? → A:
  Into `links` with `merged_from: "rp-116-search"` and its bearing stated (delivered: Clark, Connor and Isch 2023,
  indirect, about the speed of self-correction); contradicting hits go into `contrary` (Serra-Garcia and Gneezy;
  von Hippel). Every examined hit gets a screening row.
- Q (checklist review 2026-12-03): How do later rounds relate to this spec? → A: This spec governs the snapshot this
  feature delivered (revision-3 merges, note revision 2, `verification.md`). Later independent re-reviews
  (`lit/review-round3-C20.json` to `review-round5-C20.json`) and the RP-157 red-team merges may count, relabel or add
  entries, change the reason's status (now "conceded") and rewrite the note (now revision 4); those changes are
  governed by the review files. The 4-sentence limit and revision number of FR-008 and FR-012 bind the note as this
  feature wrote it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A music-computing negative finding is checked and merged (Priority: P1)

The integration lead needs at least one C20-R3 link from music computing, so that the reason is not supported only by
recommender, language-model and metric-learning studies.

**Why this priority**: the target count is met; the gap is music-domain support, which the red team (RP-157) is
likely to probe.

**Independent Test**: if merged, the Sturm entry in C20-R3 has identity (arXiv record and OpenAlex), a `docs/pdf` cache
path with matching sha256, a locator read by the worker, a paraphrased finding with numbers matching the text,
directness, `music_domain: true`, `revision: 3` and `merged_from: "scout-repro"`.

**Acceptance Scenarios**:

1. **Given** the locator shows that removing faults from the benchmark changed system accuracies and their ranking,
   **When** the checks pass, **Then** Sturm is merged into `links` with its preprint status and the author's own
   systems among those tested recorded as limitations.
2. **Given** a published version of the same study exists, **When** identity is checked, **Then** one link is kept,
   keyed by the published identifier, with the read version stated.
3. **Given** any check fails, **When** screening runs, **Then** it is dropped and the reason logged.

### User Story 2 - "No contrary study" is backed by a search (Priority: P2)

**Independent Test**: if the note keeps "no contrary study was found", `search-log-C20.jsonl` holds at least 6 queries
tagged RP-116 across at least 2 sources looking for evidence that negative results did not delimit hypotheses (for
example, ignored or later reversed negative results); otherwise the sentence is removed.

**Acceptance Scenarios**:

1. **Given** the contrary search finds a verified contrary work, **When** it passes the checks, **Then** it goes into
   `contrary` with revision 3 and `merged_from: "rp-116-search"`, and the note concedes it.

### User Story 3 - The argument note follows from the links (Priority: P1)

**Independent Test**: the note has at most 4 sentences, cites only counted or newly merged works, and concedes the
strongest counterevidence (publication bias limits how often negative results appear; a negative result on one
benchmark delimits that benchmark's hypotheses only).

### Edge Cases

- Sturm is a preprint: it may be merged with the preprint status stated; counting is the re-reviewer's decision.
- Sturm's finding is about benchmark faults rather than a failed method: the entailment must say how the corrected
  result removed a hypothesis (comparability of results on the faulty benchmark).
- A cached PDF is missing or its sha256 differs: re-fetch from arXiv (at least 3 s between fetches); if impossible,
  drop and log.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The candidate's identity MUST be confirmed via OpenAlex, or the DataCite record of its arXiv DOI when
  OpenAlex refuses (HTTP 429, logged), and via Crossref if a published version exists.
- **FR-002**: The candidate MUST have a lawful open-access full text under `docs/pdf` whose recomputed sha256 equals
  the recorded value, with its source URL recorded; on a mismatch it is re-fetched from arXiv (at least 3 s between
  fetches) or dropped and logged (Edge Cases).
- **FR-003**: The locator MUST be read by this feature's worker; finding paraphrased in at most 2 sentences, quotes
  under 15 words, numbers matching the text.
- **FR-004**: A merged entry MUST keep all scout fields and add `"revision": 3`, `"merged_from"` (`"scout-repro"`, or
  `"rp-116-search"` for search hits), `"music_domain"` and a `verification` block (data-model.md); the per-candidate
  audit table is `specs/rp-116-c20-r3-evidence/verification.md`.
- **FR-005**: Directness MUST follow the C20 rule (reproducibility or documentation tested on research software or
  music-computing instruments); counted links keep their round-2 labels.
- **FR-006**: The note's "no contrary study" statement MUST be backed by at least 6 RP-116-tagged queries across at
  least 2 sources (OpenAlex and Crossref; on an OpenAlex 429, Crossref plus Europe PMC), or removed. Top hits are
  screened by title and abstract, plausible contrary works are read in full and verified like the scout candidate, and
  every examined hit gets a screening row (research.md D3).
- **FR-007**: Decisions MUST be logged in `screening-C20.csv` (reason text starting "RP-116:") and
  `search-log-C20.jsonl`.
- **FR-008**: The C20-R3 `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works, and
  concede the strongest counterevidence: publication bias limits how often negative results appear (cited only if
  read and verified, Clarification 4), a negative result on one benchmark delimits only that benchmark's hypotheses,
  and any verified contrary work from the FR-006 search.
- **FR-009**: Writes MUST be limited to the C20-R3 object of `lit/C20.json`, `lit/search-log-C20.jsonl` and
  `lit/screening-C20.csv`; no git writes, no `.specify/feature.json`.
- **FR-010**: Merged entries MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review".
- **FR-011**: The contrary search of FR-006 MUST be run (not skipped) before the note keeps any "no contrary" statement.
- **FR-012**: The C20-R3 object MUST gain `argument_note_revision: 2` with the rewritten note.

### Key Entities

- **Reason C20-R3**: text, status, links, contrary, note, argument note.
- **Link / contrary entry**: identity fields, locator, finding, entailment, limitations, directness, cache file and
  sha256, revision, merged_from, music_domain.
- **Screening row / search-log line**: decision trail.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 scout candidate has a screening decision with reason.
- **SC-002**: C20-R3 keeps at least 3 counted links; if Sturm is merged, at least 1 link is from music computing.
- **SC-003**: 100% of merged entries carry identity, sha256, locator, finding, directness, `music_domain`, revision 3
  and merged_from.
- **SC-004**: The "no contrary" statement has at least 6 logged queries over at least 2 sources, or is gone.
- **SC-005**: No file outside the three permitted lit files changes during implement.

## Assumptions

- The lead commits and re-reviews; no git writes here.
- 3 links is a target, not a cap.
- Phase B starts only after the lead's "proceed".
- Access limits from `lit/WORKER-BRIEF.md` and the RP brief apply (OpenAlex bearer key, per-page at most 10, arXiv
  only through OpenAlex plus direct PDF fetch, open access).
