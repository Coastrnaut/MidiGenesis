# Feature Specification: The section filter finds tempo, key and sustained changes

**Feature Branch**: `feat/spec-ahead-4` | **Created**: 2026-12-22 | **Status**: Draft
**Input**: MG-1619 (CAP-0225 AC-1): filtering takes by what changes in the chorus finds tempo, key and sustained entrances, not only notes
that start in the chorus. Test `backlog.cap_0225.ac01_take_filter_finds_sustained_changes` [fail: the filter finds only notes that start in
the chorus].
**Source**: ledger MG-1619 (CAP-0225). Related: MG-387 (history search and its section filter).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Does a note count for a section on both sides of an edit when it was moved? → A: Yes: the older note's sounding span and the newer
  note's sounding span both count (FR-001 "on either side")
- Q: Do controller changes (sustain pedal, expression) count as sustained entrances? → A: No: "sustained" means a note that sounds into the
  section; controllers stay out of scope
- Q: Does the studio or CLI change? → A: No: they call the same section filter and get the wider result

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find every take that changed the chorus (Priority: P1)

A musician has several takes (versions and branches) of a song and asks for the ones that changed the chorus. Today only versions whose
changed notes or chords start inside the chorus are found. A take that slows the tempo at the chorus, changes key there, or changes a pad
note that starts before the chorus and sounds through it is missed, so the person cannot find the take they remember.

**Why this priority**: the filter is how a person finds takes; a missed take looks lost.

**Independent Test**: a planted history with one version per kind of change (tempo change in the chorus, key change at the chorus, a
sustained note that starts before the chorus and sounds into it, a note that starts in the chorus, a changed opening key, and a control
version that changes only the intro) is filtered by the chorus; exactly the five chorus versions come back.

**Acceptance Scenarios**:

1. **Given** a version that adds or changes a tempo change inside the chorus, **When** the person filters by the chorus, **Then** that
   version is listed.
2. **Given** a version that adds or changes a key change at or inside the chorus, **When** the person filters by the chorus, **Then** it
   is listed.
3. **Given** a version that changes a note starting before the chorus whose length reaches into the chorus, **When** the person filters by
   the chorus, **Then** it is listed (and also under the section where the note starts).
4. **Given** a version that changes only an intro note that ends before the chorus, **When** the person filters by the chorus, **Then** it
   is not listed.
5. **Given** a version that changes the song's opening key, **When** the person filters by the chorus, **Then** it is listed when the
   chorus is played in that key (no key change before the chorus).

### Edge Cases

- A note that ends exactly where the chorus starts does not sound in the chorus and is not counted for it.
- A tempo or key change removed from the chorus counts, like one added.
- A changed tempo change before the chorus that still governs the chorus's first beat (no later tempo change before it) counts for the
  chorus, because the chorus sounds at that tempo.
- Filtering by `bar:<n>` (a section's start bar) follows the same rule as filtering by label.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A version MUST count as touching a section when a changed note sounds in that section: it starts before the section's end
  and ends after the section's start, on either the older or the newer side.
- **FR-002**: A version MUST count as touching a section when a tempo change that was added, removed or changed lies in the section, or is
  the tempo in force at the section's first beat.
- **FR-003**: A version MUST count as touching a section when a key change that was added, removed or changed lies in the section, or is the
  key in force at the section's first bar; a changed opening key counts for every section that starts before the first key change (every section when there is none).
- **FR-004**: Chord, section and note-start rules of today MUST keep working: every version found today is still found.
- **FR-005**: Nothing is stored: the touched sections are derived when the history is read, so stored projects are unchanged and replay
  the same.

### Key Entities

- **Touched section**: a section (label, start bar) a version's change sounds in, derived from the version and its first parent.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted history, filtering by the chorus returns exactly the 5 chorus versions (tempo change, key change, opening key,
  sustained note, note start) among the versions after the one that created the song, and not the intro-only version; 0 misses, 0 extra.
- **SC-002**: Every query result of the existing history-search check is unchanged or gains only versions that sound in the section.
- **SC-003**: Each planted fault (sustained rule removed, tempo rule removed, key rule removed) has its own version in the test
  history that only this rule finds. The faults are patches outside the repository, run only with the owner's yes (decision 484).

## Assumptions

- "Takes" are the song's versions and branches as listed by history search; the section filter is the MG-387 one, used by the studio's
  history view and the CLI.
- Meter changes are out of scope (the ledger names tempo, key and sustained entrances).
- Offline; no provider calls or spend; no metric registry rows; Qt-free. Every song kind that history search reads (workspace songs) is
  covered; classic .mgproj files have no version history and are not searched.
