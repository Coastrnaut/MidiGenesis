# Feature Specification: Evidence C09-R2, revision history supports reconstruction (RP-071)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-071, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-071 Evidence C09-R2. Reason: Because revision history supports reconstruction.
Ledger baseline 2 verified/0 direct; current progress 5 counted/3 direct (MOODS, SHARP, IteraSong). No scout
candidates exist for C09-R2; confirm none, apply the round-2 reviewer note fix (SHARP did not keep trees between
sessions; IteraSong restart unknown), keep the note to counted links. Writes only in lit/C09.json,
lit/search-log-C09.jsonl, lit/screening-C09.csv."

## Context and baseline

Claim C09 (revised): transactional, versioned workspace persistence can improve crash recoverability and the
reconstruction of prior states, provided the storage stack honours its assumptions; music-domain support for
reconstruction comes only from design reports and small qualitative studies.

Reason C09-R2 (status supported). Matrix 2026-12-03, counted links (5, of which 3 direct):

| Work | Directness | Verdict |
|---|---|---|
| Gray 1981, The Transaction Concept (TR pp. 7-8, time-domain addressing) | indirect | supports |
| Maddox et al. 2016, Decibel (doi:10.14778/2947618.2947619), Sec 2.2.2 | indirect | supports |
| Bellini, Nesi, Spinu 2002, MOODS (doi:10.1145/568513.568515), Sec 5 | direct | supports |
| Manesh, Bowman, Lee 2024, SHARP (doi:10.1145/3635636.3656195), Sec 4.1-4.3, 6.2 | direct | supports |
| Lu et al. 2026, IteraSong (arxiv:2611.29225), p. 2, App. A Table 3 | direct | supports |

Not counted: Simmhan et al. 2005, provenance survey (doi:10.1145/1084805.1084812), verdict partial.

The ledger baseline (2 verified, 0 direct) predates the round-2 merge; the current state already meets the acceptance
target (>= 3 verified, >= 1 direct).

Contrary items recorded: Gray 1981 (dependency bookkeeping for compensation), Pillai et al. 2014 (Git and Mercurial
crash vulnerabilities, sent to C09-R1).

Round-2 review verdict on the R2 argument note: minor revision. Add that SHARP did not keep version trees between
sessions (Sec 6.3.2) and that IteraSong does not say whether its history survives a restart. The current note (after
review-fix pass f274dff4) contains both points on a first reading; implement confirms this against the live file.

Scout candidates: none. `lit/candidates/scout-*/` holds only `scout-repro/C09-R1.json`, `scout-repro/C09-R4.json` and
`scout-contra/C09.json` (items targeting R1 and R4).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Which counts does the feature report, the ledger baseline (2/0) or the current matrix (5/3)? → A: The current
  matrix counts (5 counted, 3 direct); the ledger baseline is reported to the lead as stale, not edited (the ledger is
  the lead's file).
- Q: Should new literature searches be run for C09-R2? → A: No. The acceptance target is already met with 3 direct
  links and there are no candidates; no search-log rows are added unless a note edit needs a new source (it should
  not: the note may cite only counted links).
- Q: What happens to the partial provenance survey (Simmhan et al.) in `links`? → A: It stays as recorded (not counted,
  verdict partial); it is simply not cited for support in the note. No link is removed by this feature.
- Q: Does the current note already satisfy the round-2 review? → A: Default reading yes: it has 4 sentences and states
  SHARP's between-session limit and IteraSong's unknown restart behaviour. Implement re-reads the live file, checks
  each point and the 4-sentence rule, and edits only if a point is missing.
- Q: Which counterevidence must the note concede? → A: Pillai et al. (version stores fail under crashes), conceded and
  routed to C09-R1, plus the absence of measured reconstruction fidelity in the music studies.
- Q (checklist review 2026-12-03): How are sentences counted for SC-003? → A: A sentence ends at ".", "?" or "!"
  followed by whitespace and a capital letter, or at the end of the note; periods inside abbreviations ("et al.",
  "e.g.", "Sec.", "pp.") and numbers do not end a sentence, and semicolons or colons do not split one.
- Q (checklist review 2026-12-03): What does a "minimal edit" (research D3) allow? → A: Only the C09-R2
  `argument_note` text may change, and only to add a missing FR-003 point or remove support resting on a non-counted
  link; sentences that already meet FR-003 keep their wording. `links`, `contrary`, `text`, `revised_text`, `status`
  and directness fields are not touched; the edit is logged with tag `RP-071 note-edit` (FR-004).
- Q (checklist review 2026-12-03): What if the sweep finds an unexpected C09-R2 candidate? → A: It is not merged by
  this feature; it is reported to the lead in the converge note with its file and target, and handled as an RP-070
  style merge (identity, cached PDF hash, own-read locator, screening row) in a later step. The sweep found none.
- Q (checklist review 2026-12-03): What if a required note point cannot fit within 4 sentences? → A: The FR-003
  points take priority: other wording is compressed (clauses joined with semicolons) until all points fit; if they
  still do not, the note keeps the 4-sentence limit with the required points and the dropped detail is reported to the
  lead in the converge note. The limit applies to the note as first written by this feature.
- Q (checklist review 2026-12-03): Do later review rounds change this feature's targets? → A: No. Counts, FR-003 and
  SC-003 describe RP-071 as implemented. Review rounds 3-5 (`lit/review-round3-C09.json`..`review-round5-C09.json`)
  and the RP-146 red-team merges (`merged_from: "redteam-RP-146"`) later added R2 contrary entries (Maes-Bermejo et al.
  2022 and 2024, Samuel and Mietchen, Wu et al.) and rewrote the note; those changes are governed by their review
  files, the latest review round's labels supersede the round-2 files, and no R2 link was removed (5 counted, 3 direct
  in `review-round5-C09.json`).
- Q (checklist review 2026-12-03): Is OpenAlex used? → A: No new search is run. Any later identity lookup uses
  OpenAlex only with the key file as a bearer header (never printed or logged); on HTTP 429 no keyless call is made and
  Crossref, DataCite, the arXiv API or Europe PMC are used instead, with the 429 logged in `lit/search-log-C09.jsonl`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Absence of candidates confirmed and logged (Priority: P1)

The integration lead needs to know that no scout candidate for C09-R2 was missed, so the reason's evidence set is
final for this round.

**Why this priority**: A silent "nothing to merge" would be indistinguishable from an overlooked file.

**Independent Test**: The feature's converge note lists every `scout-*` directory checked and states that none holds an
item targeting C09-R2; the screening file needs no new row.

**Acceptance Scenarios**:

1. **Given** the eight scout directories, **When** each is searched for C09-R2 targets (file name and
   `target_reason`), **Then** the result (none) is recorded with the list of directories checked.
2. **Given** a C09 contrary item whose bearing mentions reconstruction, **When** found, **Then** it is noted for the
   lead, not merged, if it targets another reason.

### User Story 2 - Argument note matches the round-2 review (Priority: P1)

The lead needs the C09-R2 `argument_note` to follow only from the 5 counted links, to state the persistence limits the
reviewer asked for, and to concede the strongest counterevidence.

**Why this priority**: The claim is about persistence; a note that hides that the music systems did not persist or
test their histories would overstate the reason.

**Independent Test**: The note has at most 4 sentences; supporting statements cite only counted links (not the partial
provenance survey); it states SHARP's between-session limit and IteraSong's unknown restart behaviour; it names a
counterevidence item with a concession.

**Acceptance Scenarios**:

1. **Given** the current note, **When** checked against the reviewer comment, **Then** each requested point is present,
   or the note is edited to add it within 4 sentences.

### User Story 3 - Directness recorded honestly (Priority: P2)

**Independent Test**: The reason has at least 1 link whose review-file directness is "direct" (MOODS, SHARP,
IteraSong); no `no_direct_search` is needed.

### Edge Cases

- The note already satisfies the review: no edit to `lit/C09.json`; the feature records "no change needed".
- The other agent changed C09-R2 links since the matrix: re-read and re-derive counts before judging.
- The partial provenance survey is cited for support in the note: remove it from supporting statements.
- Review-file directness differs from the worker's field: the review file wins.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C09-R2 MUST keep at least 3 verified full-text links and at least 1 direct link (currently 5 and 3).
- **FR-002**: All eight `lit/candidates/scout-*` directories MUST be checked for items targeting C09-R2 and the result
  recorded.
- **FR-003**: The `argument_note` MUST have at most 4 sentences, follow only from counted links, state SHARP's
  between-session limit and IteraSong's unknown restart behaviour, and concede the strongest counterevidence.
- **FR-004**: Any edit or new query MUST be logged (`lit/search-log-C09.jsonl`, notes tag RP-071); no edit is made when
  none is needed.
- **FR-005**: Writes MUST be limited to `lit/C09.json`, `lit/search-log-C09.jsonl`, `lit/screening-C09.csv` and this
  feature directory; no git writes, no `.specify/feature.json` edits.
- **FR-006**: Directness MUST follow the round-2 review files over worker fields (later review rounds supersede
  them; see Clarifications).
- **FR-007**: The feature ends "implemented, awaiting re-review" if the note was edited, otherwise "implemented, no
  change".
- **FR-008**: Links MUST NOT be removed from C09-R2; no new search is run; the stale ledger baseline is reported to the
  lead, not edited.

### Key Entities

- **Reason C09-R2**: id, text, status, links, contrary, argument_note.
- **Scout directory**: name, files, items with `target_reason`.
- **Review entry**: reason, work key, verdict, directness, notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 8 of 8 scout directories checked, 0 C09-R2 candidates missed.
- **SC-002**: C09-R2 still has at least 3 counted links and at least 1 direct after the feature.
- **SC-003**: 2 of 2 reviewer points present in the note; note at most 4 sentences.
- **SC-004**: 0 supporting statements in the note rest on a non-counted link.

## Assumptions

- Umbrella definitions of `specs/rp-001-evidence-round2` apply unchanged.
- The matrix and round-2 review file are the authority for counted status and directness.
- Implementation waits for the lead's "proceed"; another agent is editing `lit/C09.json` now.
- RP-070..RP-073 edit `lit/C09.json` serially in ID order (single writer).
