# Feature Specification: Three alternatives for chosen bars

**Feature Branch**: `feat/b1000-album-app`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1663: a person chooses bars of one part and gets several different versions of them to compare. The rest of the song stays the same, and the same seeds give the same versions again. A part that
ends early can be carried on in the same way.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: How many? → A: Three; from 1 to 5 can be chosen.
- Q: Library, command or window? → A: Library and command first (`studio part alternatives`), as the plan of the round says. The window already lists and compares candidates.
- Q: What if two seeds give the same notes, or the notes that are in the bars already? → A: The next seed is tried, up to 20 times. If fewer different versions than asked for come out, the answer says so.
- Q: What is an extension? → A: Chosen bars of the song in which the part has no notes yet. The new notes go into the same part, after its last note.
- Q: Bars beyond the end of the song? → A: Refused with the number of bars the song has.
- Q: Which engine? → A: The one the part was made with; another can be named.

### Session 2026-12-13

Found with `/speckit-clarify`; answered with documented, reversible defaults (no owner question needed).

- Q: Which notes belong to the chosen bars? → A: Those that start in them. A note that starts before and rings on stays. New notes end at the end of the chosen bars at the latest.
- Q: How are the bars given on the command line? → A: As in the other commands: `--start-bar 4 --end-bar 8` are the bars 5 to 8 of the app (from 0, the end bar is not included). Names and messages count from 1.
- Q: In what order do the versions come? → A: In the order of their seeds. None is called the best one.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compare three versions of some bars (Priority: P1)

The musician is not happy with four bars of the lead and wants to choose between three others.

**Why this priority**: choosing between versions is how most people find the one they want.

**Independent Test**: ask for three versions of bars 5 to 8 of the lead.

**Acceptance Scenarios**:

1. **Given** a song, **When** three alternatives for bars 5 to 8 of the lead are asked for, **Then** three proposals exist, each differs from the others inside these bars, and everything outside is
   identical to the song.
2. **Given** the seeds in the answer, **When** the request is made again, **Then** the same notes come out.

### User Story 2 - Carry a part on (Priority: P2)

The lead stops after four bars, and the musician wants to hear how it could go on.

**Why this priority**: an idea often stops after a few bars.

**Independent Test**: a lead that ends after bar 4 of 8.

**Acceptance Scenarios**:

1. **Given** a lead without notes in bars 5 to 8, **When** alternatives for these bars are asked for, **Then** the new notes are in that part, the number of parts stays the same, and bars 1 to 4 are
   unchanged.

### Edge Cases

- Locked bars or a locked part: the refusals of a regeneration (MG-3472).
- An engine without any chance in it: one version, and the answer says that the others would be the same.
- A stale version of the song: refused as every other change.
- Storing the second or third version fails: the message says how many versions were stored before and are kept.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The app MUST write N versions (1 to 5, normally 3) of the chosen bars of one part, or as many as its engine can make (FR-005); each MUST differ from every other one, and from the song, inside the bars.
- **FR-002**: Notes outside the bars and all other parts MUST be unchanged in every version.
- **FR-003**: Each version MUST carry its seed; the same seed MUST give the same version.
- **FR-004**: Bars in which the part has no notes MUST be filled in the same part.
- **FR-005**: Each version MUST be stored as its own proposal; the song MUST stay unchanged. If fewer versions than asked for exist, the answer MUST say so.

## Success Criteria *(mandatory)*

- **SC-001**: 3 of 3 versions differ from one another; 0 differences outside the bars.
- **SC-002**: A second run gives 3 of 3 identical note hashes.
- **SC-003**: After an extension the number of parts is the same and the old notes are unchanged.

## Assumptions

- Evidence: `core.part_proposals`; written and compiled, not run. The run is deferred to the final test run.
- The overview of commands (parity map, generated catalogs) is kept by the lead.
