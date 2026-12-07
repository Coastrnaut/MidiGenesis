# Feature Specification: Evidence C18-R3 (track order regularities as checkable, user-chosen settings)

**Feature Branch**: none (research ledger task RP-108; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-108 "Evidence C18-R3" (kind evidence, priority P2) from
`docs/lab/paper/ledger.json`, under the umbrella work package `specs/rp-001-evidence-round2` (RP-WP1). Claim C18:
"A shared album plan can coordinate measurable cross-track constraints while retaining diversity." Reason C18-R3
(narrowed): "Because track order shows measurable position regularities (and, in one playlist study, transition
regularities that another study did not find for consecutive-track dissimilarity), so order constraints can be stated
and checked as user-chosen settings; the reported arc shapes disagree between studies."

## Context and baseline

- Ledger baseline: 3 verified links, 1 direct. Progress after round 2 (`lit/C18.json`, `claim-evidence-matrix.csv`):
  3 counted links: Neto et al. 2024 (song-sequencing regularities across albums: direct), Bittner et al. 2017
  (playlist sequencing and transitions: indirect in the matrix, "direct" in `lit/C18.json`; the review label wins),
  Neto et al. 2025 ("An album is a story", feature arcs: indirect). Argument note present.
- Round-2 review: C18-R3 argument note "sound", no change requested.
- Contrary already recorded: Neto et al. 2025 (consecutive-track dissimilarity not distinct from random; arc shape
  conflicts with the 2024 study) and Kell and Tzanetakis 2013 (no key ordering effect; similarity ranking not optimal).
- Unreviewed scout candidates (revision 3):
  - `lit/candidates/scout-theory/C18-R3.json`: Schweiger, Parada-Cabaleiro and Schedl 2025 (EPJ Data Science,
    order-sensitive playlist coherence with a shuffle baseline), offered as a link (indirect); Vall et al. 2019
    (IJMIR, order barely matters for next-song prediction), offered as contrary.
  - `lit/candidates/scout-contra/C18.json`: the same Vall et al. 2019 study, offered as contrary for C18-R3.
- Data in all R3 works is audio features or playlist metadata, not symbolic music.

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

- Q: What does "direct" mean for C18-R3, and how is Schweiger et al. labelled? → A: Lead decision for C18: measured on
  music, symbolic preferred (audio noted). Schweiger et al. measure order-sensitive coherence of real music playlists
  with audio features, but in user playlists rather than artist-sequenced albums; it keeps the scout's "indirect"
  (consistent with the reviewer's "indirect" for Bittner et al.'s playlist study), `music_domain: true`; the lead's
  re-review label wins.
- Q: Which scout entry is kept for Vall et al. 2019, offered by both scout-theory and scout-contra? → A: The
  scout-contra entry (it carries `entailment`, `bearing`, `limitations` and a rebuttal hint), with
  `"merged_from": "scout-contra"` and `"also_offered_by": "scout-theory"`; the scout-theory locator with page numbers
  (pp. 108-111) is checked and, if accurate, copied into the kept entry's locator. It goes into `contrary` only, with
  directness "indirect" (playlists, next-song prediction, not perceived order).
- Q: Which cached file is hashed for Vall et al., since the scouts name different files with the same sha256? → A:
  Both `docs/pdf/vall2019-ijmir-order.pdf` and `docs/pdf/ijmir-s13735-019-00169-8.pdf` are hashed; the kept entry
  records the file whose hash matches (the scout-contra name if both match).
- Q: How is identity checked for the two works? → A: Crossref for 10.1140/epjds/s13688-025-00531-3 and
  10.1007/s13735-019-00169-8 (both open access under Springer Open / CC BY); title, authors, year, venue, volume and
  pages must match the scout entries.
- Q: How does the note change? → A: Keep its sentences and concessions; add Schweiger et al. as a further example of a
  checkable order statistic with a shuffle baseline and concede Vall et al. (order carried little next-song
  information in playlists) alongside the arc-shape disagreement, within 4 sentences; the Bittner directness mismatch
  is reported to the lead, not edited.

Checklist review 2026-12-03 (before closing):

- Q: Do the later rounds change what this feature is judged on? → A: This spec governs the RP-108 snapshot. Later
  rounds changed the reason: the round-3 C18 directness rule made every R3 link indirect (audio features), so RP-108
  round 3 added the `no_direct_search` trail FR-002 asks for (6 queries over Crossref and DataCite after OpenAlex 429),
  and red team RP-155 (`redteam-C18.json`) and `review-round3..6-C18.json` rewrote the reason and note and added
  contrary entries. Those review files govern the current reason and note and win over this spec.
- Q: What does "order constraints as user-chosen settings" mean? → A: An order profile (position arc, transition
  rule) that the person picks and the plan checks against a same-length, same-feature shuffle distribution; the paper
  does not present any profile as a validated template that makes an album better or that listeners notice.
- Q: What if one work passes verification and the other fails? → A: Each work is decided on its own: the passing work
  is merged as specified, the failing one dropped with a logged reason; R3 keeps its 3 counted links either way and the
  closure reports "counted 3 + merged pending M" (M = 0, 1 or 2).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason's evidence is complete and verified (Priority: P1)

The paper's integration lead needs C18-R3 to rest on at least 3 verified full-text links, with each scout candidate
merged after verification or dropped with a logged reason, and the strongest evidence that order carries little
information recorded as contrary, so that a reviewer asking "why do you say order constraints can be stated and
checked?" gets checkable, balanced evidence.

**Why this priority**: R3 is where the claim is most exposed to "order does not matter"; the contrary study must be
recorded, not hidden.

**Independent Test**: Read reason C18-R3 in `lit/C18.json`: every new entry has identity fields, access full_text,
locator, paraphrase, directness, `music_domain`, cache sha256 and source URL; Schweiger et al. and Vall et al. each
appear once (links or contrary) or as a logged drop.

**Acceptance Scenarios**:

1. **Given** Schweiger et al. verifies, **When** its finding supports "order-sensitive regularities can be defined and
   checked against a shuffle baseline", **Then** it is merged into `links` with `revision: 3`,
   `merged_from: "scout-theory"` and `music_domain: true`.
2. **Given** Vall et al. is offered by two scouts, **When** it verifies, **Then** it is merged once into `contrary`
   with a `bearing`, recording which scout's entry was kept and that the other scout also offered it.
3. **Given** a candidate fails any verification, **When** screened, **Then** it is dropped with a logged reason, the
   other work is still decided on its own, and C18-R3 keeps its 3 counted links.

### User Story 2 - The argument note follows only from counted and newly merged evidence (Priority: P2)

The integration lead needs the C18-R3 note to explain how the links jointly entail the narrowed reason and to concede
the strongest counterevidence (order barely helps next-song prediction; consecutive-track contrast not found; arc
shapes disagree).

**Why this priority**: The note is already sound; the Vall et al. result strengthens the concession and must be named.

**Independent Test**: The note has at most 4 sentences, names only counted or newly merged links, and states order
constraints as user-chosen settings rather than validated templates.

**Acceptance Scenarios**:

1. **Given** the merged evidence, **When** the note is revised, **Then** it passes the "why?" and "because" tests and
   does not claim that any order improves perceived album quality.

### Edge Cases

- Vall et al. appears in two scout files with different labels (direct vs indirect) and different cache file names
  (same sha256): merged once (scout-contra entry kept); both cached files are hashed (see Clarifications).
- Schweiger et al. and Vall et al. study user playlists, not artist-sequenced albums: limitations must say so.
- Existing state lists Neto et al. 2025 in both `links` and `contrary` (internal limitation): left as reviewed; the
  "not in both lists" rule applies to newly merged works.
- The Bittner directness mismatch (`lit/C18.json` "direct" vs matrix "indirect") is reported to the lead, not
  relabelled by this feature.
- The cached PDF is missing or its hash differs: no merge until a lawful open-access copy is cached and hashed.
- Another agent edits `lit/C18.json` concurrently: implementation waits for the lead's "proceed", re-reads the file
  immediately before each write and changes only C18-R3 keys; the duplicate check is repeated if the file changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C18-R3 MUST end with at least 3 verified full-text links (currently 3 counted); 3 is a target, not a
  cap.
- **FR-002**: C18-R3 MUST keep at least 1 direct link (currently 1 counted direct, Neto et al. 2024); otherwise a
  `no_direct_search` one-line string with at least 6 logged queries over 2 or more sources is required.
- **FR-003**: Each scout candidate MUST be verified by the worker before merging: identity via OpenAlex or Crossref,
  the cached PDF in `docs/pdf/` with its sha256 recomputed and compared, and the locator read in the full text.
- **FR-004**: A verified candidate MUST be merged into `links` or `contrary` by its bearing, keeping all its fields,
  with `revision: 3`, `merged_from`, `music_domain` and a `verified` record (identity, hash_match, locator_read, by,
  date; data-model.md); a work offered by two scouts MUST be merged once, with `also_offered_by` naming the other
  scout; works
  already present under C18-R3 MUST be skipped; no newly merged work may appear in both lists.
- **FR-005**: Each distinct work MUST get one row in `screening-C18.csv` (include or exclude with reason,
  `claim_reason=C18-R3`), so a dropped work is logged as well as a merged one; every
  verification query MUST be logged in `search-log-C18.jsonl`, tagged with "RP-108".
- **FR-006**: The `argument_note` MUST be at most 4 sentences, follow only from counted or newly merged links, and
  concede the strongest counterevidence.
- **FR-007**: Merged entries MUST stay unreviewed; closure reports "counted N + merged pending M" and the feature
  ends "implemented, awaiting re-review". Two lead gates apply: no write to `lit/C18.json` before the lead's
  "proceed" message, and a merged entry counts only after the lead's independent re-review
  (`review-round3-C18.json` or later).
- **FR-008**: Writes MUST be limited to `docs/lab/paper/evidence/literature/C18.json` (reason C18-R3 only),
  `lit/search-log-C18.jsonl`, `lit/screening-C18.csv`, new PDFs in gitignored `docs/pdf/`, and this feature
  directory; no git writes; no ledger edits.
- **FR-009**: Quotes MUST be under 15 words; open access only; no provider spend; the OpenAlex key only as a bearer
  header, never printed or written.

### Key Entities

- **Reason C18-R3**: text, revised text, status (narrowed), links, contrary, argument note.
- **Scout candidate**: work key, identity fields, locator, finding or bearing, directness, scout name; outcome.
- **Verification record**: identity source and result, PDF path and sha256, locator checked; logged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of C18-R3 scout entries (3 entries, 2 distinct works) end as merged link, merged contrary or logged
  drop.
- **SC-002**: C18-R3 has at least 3 verified full-text links and at least 1 direct link, reported as "counted 3 +
  merged pending M".
- **SC-003**: 0 merged entries lack identity fields, locator, sha256, source URL or `music_domain`.
- **SC-004**: The argument note has at most 4 sentences and names the strongest contrary result (Vall et al. 2019 if
  merged; otherwise Neto et al. 2025, consecutive-track dissimilarity not distinct from random).
- **SC-005**: 0 writes outside the allowed files.

## Assumptions

- The lead's "proceed" message gates implementation; another agent edits `lit/C18.json` in Phase A.
- Scout candidates are unreviewed leads until the worker verifies them and the lead re-reviews them.
- Directness labels in the round-2 review files and matrix win over worker fields for existing links.
- Ledger baselines are lead-owned; this feature reports counts and does not edit the ledger.
- `tools/integrate.py` is rerun by the lead.
