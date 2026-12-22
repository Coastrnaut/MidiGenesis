# Feature Specification: Score export keeps or reports every key change (MG-3920)

**Feature Branch**: `feat/r7-g093-export`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3920, part a of MG-2119 (CAP-0502 AC-1, actor system, artifact exported MIDI or package). The parent spec is
`specs/2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2` (plan section a). The parts MG-3921..3924 keep the other
parent criteria (AC-3..AC-6).

- AC-1: the MusicXML export keeps every tempo change, key change, duplicate note and duration, or lists each one it drops in the
  export report. Test `backlog.cap_0502.ac01_musicxml_keeps_tempo_key_or_reports`.

Context found in the code (2026-12-22):

- Tempo and key changes after the last measure, and tempos that are not whole BPM, are already reported.
- Tempo changes inside the song are written at their position, and doubled notes (same pitch, same onset) get their own voice.
- The silent loss: the score shows only the last key change of a bar, and a change to a key with the same signature as the bar
  before (for example D major to D lydian, both written as D major) writes nothing. Neither is reported.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The score keeps or reports each key change (Priority: P1)

A musician exports a song to a score. Every tempo change, key change, doubled note and note length is either in the score or
listed in the export report, so nothing goes missing without notice.

**Why this priority**: it is the one silent loss left in the score export (a real bug).

**Independent Test**: export the planted song, read the score back, and compare it with the song and the report.

**Acceptance Scenarios**:

1. **Given** a song with two key changes in one bar, **When** it is exported to a score, **Then** the score shows the last one and
   the report lists the first as `key_change` / `dropped` with "replaced by a later key change in bar N".
2. **Given** a key change to a key with the signature of the bar before, **When** it is exported, **Then** the report lists it as
   `key_change` / `changed` with "same signature as before; written as no change".
3. **Given** a song with 3 tempo changes (one inside a bar), a doubled note and a note over 2 bars, **When** the score is read back,
   **Then** every tempo, both copies and the full length are there.
4. **Given** a song whose key changes all show in the score, **When** it is exported, **Then** the report gains no key item and
   the score bytes are those of today.

### Edge Cases

- Key changes after the last measure keep their existing report item and get no second one.
- Three changes in one bar: the first two are each reported dropped.
- A change at bar 1 replaces the song key there and is always written.
- A change that restates the key already in force is reported `changed`, like any same-signature change.
- Percussion parts never show a key; the report items are per song, not per part.
- A song whose parts are all percussion shows no key at all; reporting that is out of scope here (unchanged from today).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Do the new items also go to the score's "unsupported" summary list? → A: No. Only the export report items are added, so
  existing summaries keep their text.
- Q: Which track do the items name? → A: None (track -1), as the existing key items, because a key belongs to the song.
- Q: Is a change that restates the key already in force reported? → A: Yes, as `changed` (same signature), so the song's
  list and the score agree item for item.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The score export MUST list each key change inside the song that a later change in the same bar replaces, as
  `key_change` / `dropped` at the bar's tick, with "replaced by a later key change in bar N".
- **FR-002**: The score export MUST list each key change inside the song whose signature equals the bar before, as `key_change` /
  `changed`, with "same signature as before; written as no change".
- **FR-003**: Tempo changes, doubled notes and note lengths inside the song MUST stay in the score as today.
- **FR-004**: The score bytes MUST NOT change; stored projects replay unchanged, and MIDI exports keep their bytes.
- **FR-005**: The test is offline: no provider call and no spend.

### Key Entities

- **Export report item**: target, kind, disposition, track, tick, pitch and detail (existing).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted song, 100% of tempo changes, key changes, doubled notes and note lengths are in the score or in the
  report.
- **SC-002**: The planted report with its key items removed is refused (planted fault `silent-key`).
- **SC-003**: Existing score pins and export tests pass unchanged.

## Assumptions

- No committed golden holds a score or report of a song with two key changes in one bar or a same-signature change (re-checked
  in tasks T001).
- MG-3916 and MG-3917 touch the same file in other functions and run after this part in the same slot.
