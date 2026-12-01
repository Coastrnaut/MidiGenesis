# Feature Specification: MG-543 Stress fixtures

**Feature Branch**: `worktree-agent-a2e7e24cc65b3bdef` (spec directory `543-mg-543-stress-fixtures`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-543 Stress fixtures: Generate original 160-bar/7-track, 100k-note and 1M-note stress cases. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Bounded creation and known note counts; no copyrighted music. Preserve existing functionality and approved Round 3 decisions."

**Context**: The performance phase measures the studio on large songs (MG-544 frame budget, MG-545 interaction
latency, MG-546 database scale, MG-548 memory budgets). Those measurements need the same, named, reproducible songs
everywhere. MG-430 added a seeded seven-track generator used ad hoc with different seeds and sizes (7,000 notes in the
MG-431 gate, 100,000 in the stress check). This feature turns it into a small catalogue of named stress cases - a
realistic 160-bar seven-track song, a 100,000-note song and a 1,000,000-note song - with exactly known note counts,
bounded creation cost and recorded content fingerprints, so later features can say exactly what they measured.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals.

- Q: How many notes does the "160-bar/7-track" case have? → A: 7,000 notes (the MG-431 gate and MG-542 baseline size; about 6 notes per track per bar), so earlier evidence stays comparable.
- Q: Are the fixtures stored as files in the repository? → A: No. They are generated on demand from a name (seed, size, bars are part of the catalogue); a fingerprint per case is recorded and checked, and a tool can write a Standard MIDI File of any case to a path the user chooses for use outside the tests.
- Q: What does "bounded creation" mean? → A: A case above a hard cap of 2,000,000 notes (or more than 1,000 bars) is refused before any allocation; note storage is reserved exactly (no growth slack), so the note memory equals notes x note size; creation time and peak memory of each case are measured and recorded, and optimized builds assert that the 1M case is created within 10 s on the test host.
- Q: How is "no copyrighted music" demonstrated? → A: Every note is produced from a fixed pseudo-random sequence and per-track ranges in the code; the generator reads no file, corpus or melody table; the provenance statement records this, and a test checks that two different seeds give unrelated content (different fingerprints) while the same seed always gives the same one.
- Q: What exactly is the fingerprint? → A: SHA-256 (content-hash convention) of a compact canonical listing of every track (role, channel, program, note count) and every note (start, duration, pitch, velocity) in order; stable IDs are excluded because they are allocation order only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Named stress cases with known counts (Priority: P1)

A performance feature or the owner asks for "song160", "notes100k" or "notes1m" and gets the same song every time,
with exactly the stated number of notes split over seven tracks in documented proportions.

**Why this priority**: It is the acceptance ("known note counts").

**Independent Test**: Create each case; total and per-track note counts equal the catalogue; the fingerprint equals
the recorded value; creating it twice gives identical content.

**Acceptance Scenarios**:

1. **Given** the case name "notes1m", **When** it is created, **Then** the song has exactly 1,000,000 notes over 7
   tracks and 160 bars, every note inside the song and within MIDI ranges.
2. **Given** an unknown case name, **When** creation is requested, **Then** it is refused with a clear error code.

---

### User Story 2 - Bounded creation (Priority: P1)

Creating a case never grows without bound: requests above the caps are refused before memory is used, note storage
is exactly sized, and the time and peak memory of creating each case are measured on this host.

**Independent Test**: A request for 2,000,001 notes or 1,001 bars is refused; for each case the reserved note storage
equals the note count; the measurement tool reports creation time and peak memory per case.

---

### User Story 3 - Usable outside the tests, and original (Priority: P2)

The owner writes any case to a Standard MIDI File and opens it elsewhere; importing the file back gives the same note
counts per track. The provenance of the content is documented: generated, not copied.

**Independent Test**: Export the 100k case to MIDI bytes and import them: per-track counts match.

### Edge Cases

- Zero notes or zero bars: refused (a stress case must contain notes).
- Notes fewer than tracks: refused (each track gets at least one note).
- Writing a file to a path that exists: refused unless the tool is told to overwrite; the user's files are never
  overwritten silently.
- 1M-note MIDI file exceeds no import limit (2,000,000 events < 4,000,000 event limit); recorded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A catalogue MUST define the cases `song160` (7,000 notes), `notes100k` (100,000) and `notes1m`
  (1,000,000), each with seed, bar count (160), track count (7) and expected per-track counts.
- **FR-002**: Creating a case MUST be deterministic and yield exactly the expected total and per-track note counts.
- **FR-003**: Each case MUST have a recorded fingerprint that a test checks.
- **FR-004**: Creation MUST refuse more than 2,000,000 notes, more than 1,000 bars, zero notes/bars and fewer notes
  than tracks, before allocating note storage.
- **FR-005**: Note storage MUST be reserved exactly (capacity equals count per track).
- **FR-006**: A measurement tool MUST report creation time and peak memory per case and MAY write a case as a Standard
  MIDI File to a new path (never overwriting without an explicit flag).
- **FR-007**: The generator MUST use no external music data; provenance MUST be documented.
- **FR-008**: Existing users of the MG-430 generator (stress check, gate, baseline) MUST keep their exact content.

### Key Entities

- **Stress case**: name, seed, notes, bars, tracks, per-track counts, fingerprint.
- **Creation facts**: total notes, per-track notes, end tick, fingerprint, reserved bytes.

## Success Criteria *(mandatory)*

- **SC-001**: 3/3 cases match their expected counts and recorded fingerprints.
- **SC-002**: 100% of out-of-bound requests in the test set are refused without allocating note storage.
- **SC-003**: The 1M case is created within 10 s in an optimized build on this host (measured, with peak memory).
- **SC-004**: MIDI export and re-import of the 100k case (and of the 1M case in optimized builds) preserve per-track
  counts.
- **SC-005**: Existing pianoroll and baseline tests stay green with unchanged content.

## Assumptions

- Seven tracks in the MG-430 roles and proportions (drums 30%, bass 8%, piano 20%, lead 10%, pad 5%, strings 12%,
  arpeggio 15%), 4/4 at 480 PPQ.
- Non-goals: musical realism or quality claims; storing fixture files in the repository; workspaces with long
  histories (MG-546).
