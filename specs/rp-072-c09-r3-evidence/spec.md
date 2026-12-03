# Feature Specification: Evidence C09-R3, branches isolate alternative states (RP-072)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-072, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-072 Evidence C09-R3. Reason: Because branches isolate alternative states. Ledger
baseline 2/0; current 4 counted/2 direct (MOODS, SHARP). No scout candidates for C09-R3; confirm none, apply the
round-2 reviewer note ('accept with note': MOODS supports R2 and R3 from one Sec 5 design, so not independent).
Writes only in lit/C09.json, lit/search-log-C09.jsonl, lit/screening-C09.csv."

## Context and baseline

Reason C09-R3 (status supported). Matrix 2026-12-03, counted links (4, of which 2 direct):

| Work | Directness | Verdict |
|---|---|---|
| Maddox et al. 2016, Decibel (doi:10.14778/2947618.2947619), Sec 2.2.2, 3.2 | indirect | supports |
| Huang et al. 2017, OrpheusDB (doi:10.14778/3115404.3115417), Sec 2.2 | indirect | supports |
| Bellini, Nesi, Spinu 2002, MOODS (doi:10.1145/568513.568515), Sec 5, Fig. 11 | direct | supports |
| Manesh, Bowman, Lee 2024, SHARP (doi:10.1145/3635636.3656195), Sec 4.3.1, 4.4.2, 6.2.3-6.2.4 | direct | supports |

The ledger baseline (2 verified, 0 direct) predates the round-2 merge; the current state meets the acceptance target
(>= 3 verified, >= 1 direct).

Contrary item recorded: Kleppmann et al. 2019, "Local-first software" (doi:10.1145/3359591.3359737), Sec 3.1.4:
non-text formats cannot be meaningfully merged.

Round-2 review verdict on the R3 argument note: accept with note. MOODS supports R2 and R3 from the same Sec 5 design,
so those two links do not confirm each other independently. The current note (after f274dff4) contains this point
on a first reading; implement confirms it against the live file. SHARP likewise supports both R2 and R3 (different sections), which the review did not flag.

Scout candidates: none. `lit/candidates/scout-*/` holds only `scout-repro/C09-R1.json`, `scout-repro/C09-R4.json` and
`scout-contra/C09.json` (items targeting R1 and R4).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Which counts does the feature report, the ledger baseline (2/0) or the current matrix (4/2)? → A: The current
  matrix (4 counted, 2 direct); the stale ledger baseline is reported to the lead, not edited.
- Q: Should new literature searches be run for C09-R3? → A: No. The target is met with 2 direct links and there are no
  candidates; no search-log rows unless a note edit needs one (it should not).
- Q: Is SHARP's dual use (R2 and R3) to be added to the note alongside the MOODS point? → A: Only if it fits within 4
  sentences without dropping a required point; otherwise it is recorded in the converge note for the lead. SHARP
  supports R3 from different sections (4.3.1, 6.2.3) than R2 (4.1-4.3, 6.2.1), so it is less of a double count than
  MOODS.
- Q: Does the current note already satisfy the round-2 review? → A: Default reading yes (4 sentences; MOODS
  non-independence stated; local-first concession and per-pattern / per-operator scope present). Implement confirms
  against the live file and edits only if a point is missing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Absence of candidates confirmed and logged (Priority: P1)

The integration lead needs to know that no scout candidate for C09-R3 was missed.

**Why this priority**: An overlooked candidate would leave the reason's evidence set incomplete without notice.

**Independent Test**: The converge note lists every `scout-*` directory checked and states that none holds an item
targeting C09-R3.

**Acceptance Scenarios**:

1. **Given** the eight scout directories, **When** each is searched for C09-R3 targets, **Then** the result is
   recorded with the list of directories checked.

### User Story 2 - Argument note matches the round-2 review (Priority: P1)

The lead needs the C09-R3 `argument_note` to follow only from the 4 counted links, to state that MOODS supports R2 and
R3 from one design (not independent confirmation), and to concede the merge-difficulty counterevidence.

**Why this priority**: The owner's rules require representative evidence; double-counting one design across reasons
would overstate the support.

**Independent Test**: The note has at most 4 sentences; supporting statements cite only counted links; the MOODS
non-independence point is present; the local-first concession and the per-pattern / per-operator scope are present.

**Acceptance Scenarios**:

1. **Given** the current note, **When** checked against the reviewer comment, **Then** the requested point is present,
   or the note is edited to add it within 4 sentences.

### User Story 3 - Directness recorded honestly (Priority: P2)

**Independent Test**: At least 1 link with review-file directness "direct" (MOODS, SHARP); no `no_direct_search` needed.

### Edge Cases

- The note already satisfies the review: no edit; the feature records "no change needed".
- Adding the SHARP shared-source remark would exceed 4 sentences: it is recorded in the converge note for the lead
  instead.
- The other agent changed C09-R3 since the matrix: re-read and re-derive counts first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C09-R3 MUST keep at least 3 verified full-text links and at least 1 direct link (currently 4 and 2).
- **FR-002**: All eight `lit/candidates/scout-*` directories MUST be checked for items targeting C09-R3 and the result
  recorded.
- **FR-003**: The `argument_note` MUST have at most 4 sentences, follow only from counted links, state the MOODS
  non-independence point, and concede the merge-difficulty counterevidence.
- **FR-004**: Any edit or query MUST be logged (notes tag RP-072); no edit when none is needed.
- **FR-005**: Writes MUST be limited to `lit/C09.json`, `lit/search-log-C09.jsonl`, `lit/screening-C09.csv` and this
  feature directory; no git writes, no `.specify/feature.json` edits.
- **FR-006**: Directness MUST follow the round-2 review files over worker fields.
- **FR-007**: The feature ends "implemented, awaiting re-review" if the note was edited, otherwise "implemented, no
  change".
- **FR-008**: SHARP's dual use (R2 and R3) MUST be added to the note only if the note stays at most 4 sentences with
  all required points; otherwise it MUST be recorded in the converge note for the lead.

### Key Entities

- **Reason C09-R3**: id, text, status, links, contrary, argument_note.
- **Scout directory**: name, files, items with `target_reason`.
- **Review entry**: reason, work key, verdict, directness, notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 8 of 8 scout directories checked, 0 C09-R3 candidates missed.
- **SC-002**: C09-R3 still has at least 3 counted links and at least 1 direct.
- **SC-003**: 1 of 1 reviewer point present in the note; note at most 4 sentences.
- **SC-004**: 0 supporting statements rest on a non-counted link.

## Assumptions

- Umbrella definitions of `specs/rp-001-evidence-round2` apply unchanged.
- The matrix and round-2 review file are the authority for counted status and directness.
- Implementation waits for the lead's "proceed"; RP-070..RP-073 edit `lit/C09.json` serially in ID order.
