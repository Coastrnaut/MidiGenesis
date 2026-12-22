# Feature Specification: Take history of a factory song (MG-3031)

**Feature Branch**: `feat/r7-g029-song`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3031, new capability provenance-audit: take-history. Sources CX015-0317, CX015-0319, CX015-0330,
CX016-0226, CX016-0255, CX016-0281. Acceptance: each attempt links its take or states its no-output reason; a planted run
where it does not is rejected.

## Clarifications

### Session 2026-12-22

- Q: Is a history clean when some attempts honestly have no take (not posted, not built)? → A: Yes; only an attempt whose recorded take is missing, differs or is unreadable makes it not clean (exit 5).
- Q: Should the take history also re-check the song's event log (the record that factory state checks)? → A: No; factory state keeps that check; the take history reads the attempt folders only and says so in its output.
- Q: Does a built attempt that the judge held still link its take? → A: Yes; its held reasons are listed beside the link, and it stays clean.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See every attempt's take or why there is none (Priority: P1)

A composer opens the take history of a factory song folder. Every attempt is listed in order. An attempt that produced
MIDI links to that take (its file and fingerprint). An attempt that produced none says why, with one explicit reason.

**Why this priority**: it is the whole acceptance: a composer must never meet an attempt with neither a take nor a reason.

**Independent Test**: a song folder with one built attempt and one whose chart did not build gives one take link and
one "not built" reason with the chart's check codes.

**Acceptance Scenarios**:

1. **Given** a song folder whose attempt 1 built MIDI, **When** the take history is read, **Then** attempt 1 links
   `attempt-1/song.mid` and its fingerprint, equal to the one in that attempt's post record.
2. **Given** an attempt whose chart did not build, **When** the history is read, **Then** that attempt has no take and
   the reason "not built" with the chart check's error codes.
3. **Given** an attempt folder with no post record (the post step never finished), **When** the history is read,
   **Then** that attempt has the reason "not posted".

---

### User Story 2 - Damaged takes are reported, never linked (Priority: P2)

A take that the record says was built but whose file is missing, or whose bytes no longer match the recorded
fingerprint, is reported as a problem, and the history is not clean.

**Why this priority**: a link to the wrong bytes is worse than no link.

**Independent Test**: delete one take file and change a byte of another; the history names both attempts with
"take missing" and "take differs" and reports failure.

**Acceptance Scenarios**:

1. **Given** a built attempt whose MIDI file was removed, **When** the history is read, **Then** that attempt has the
   reason "take missing" and the history is reported as not clean.
2. **Given** a built attempt whose MIDI bytes were changed, **When** the history is read, **Then** that attempt has the
   reason "take differs" and no link.

### Edge Cases

- An empty song folder (no attempts) gives an empty history, which is clean.
- A path that is not a folder is refused with the existing factory I/O code.
- Folder names that are not `attempt-<positive number>` are ignored, as the post step already ignores them.
- An attempt held by the judge (for example likeness) but built still links its take; its held reasons are shown
  beside the link, not instead of it.
- A post record that is not readable as a record gives the reason "record unreadable" for that attempt.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The take history MUST list every attempt of the song folder in ascending attempt order.
- **FR-002**: Every listed attempt MUST have exactly one of: a take link (relative file path and fingerprint) or one
  no-output reason code. Never both, never neither.
- **FR-003**: The no-output reason codes MUST be: `factory.take.not_posted`, `factory.take.not_built` (with the reason
  codes of the attempt's post record, for example the chart check's codes or the reply having no chart), `factory.take.missing`, `factory.take.differs`, `factory.take.unreadable`.
- **FR-004**: A take link MUST be given only when the take file exists and its fingerprint equals the one in the
  attempt's post record.
- **FR-005**: The history MUST write nothing and change nothing in the folder; existing song folders read as they are.
- **FR-006**: The history MUST be offered as the command `factory takes` (`midigenesis factory takes SONG [--json]`), exit 0 when clean (attempts with `not_posted` or `not_built`
  reasons, and built attempts held by the judge, are clean), 5 when any attempt is `missing`, `differs` or `unreadable`, and the usage and I/O exits of the other factory commands otherwise.
- **FR-007**: Test `backlog.mg3031.ac01_attempt_take_links` MUST pass and MUST fail under a planted fault (an attempt
  given neither a link nor a reason).
- **FR-008**: The history MUST state that it reads attempt folders only and does not check the song's event log (that is factory state).

### Key Entities

- **Attempt entry**: attempt number, kind (first, join, repair, hand, rebuild), state from its post record, either a
  take link or a reason, plus held reasons when built.
- **Take link**: the take's path relative to the song folder and its fingerprint.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test folder of 5 attempts (built, not built, not posted, missing, differs), 5 of 5 entries carry
  exactly one of link or reason, with the expected one.
- **SC-002**: The planted fault (an entry with neither) is caught by the test.
- **SC-003**: Reading the history leaves every file of the folder byte-identical.

## Assumptions

- The song folder is the factory song folder that factory post writes (attempt-N folders with post.json and, when
  built, song.mid).
- Runner-side dispatch decisions (zero-request refusals, cutoff versus timeout versus exhausted repair) are recorded by
  the runner outside the song folder; classifying them is a follow-up split, not this feature.
- No provider call, no network, no metric registry rows; Qt-free core.
