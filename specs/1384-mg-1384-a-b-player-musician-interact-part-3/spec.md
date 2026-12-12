# Feature Specification: A fair pair of candidates from one seed

**Feature Branch**: `feat/b1000-studio-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1384: a fair A/B request locks the seed: both candidates are generated with the same recorded seed, and the
panel shows the seed and the target track for both.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Where does the request live? → A: In the A/B panel itself, not in a new window (FR-001).
- Q: Which seed is offered at first? → A: 1, and the last one used in this window after that; the musician can type another.
- Q: What happens when the two candidates are equal? → A: Both are kept and the panel says that the setting changed nothing
  (Edge Cases).
- Q: Does an earlier pair made elsewhere count as fair? → A: Yes, if its records meet FR-006.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask for a fair pair (Priority: P1)

A musician wants to hear what one setting does to a track. They choose the track, the bars, the seed and the setting, and
get two candidates that differ in that setting and in nothing else that was chosen for them.

**Why this priority**: two candidates with two seeds differ by chance as well, so the musician can't tell what the setting did.

**Independent Test**: ask for one pair and compare the recorded seed and track of the two stored candidates.

**Acceptance Scenarios**:

1. **Given** an open song with an unlocked track, **When** the musician asks for a fair pair with seed 7 for that track,
   **Then** two candidates are stored, each with seed 7 and that track in its own record.
2. **Given** a finished pair, **When** the panel shows it, **Then** side A is the candidate without the setting, side B the one
   with it, and both can be played at once.
3. **Given** the same song, track, bars, seed and setting, **When** the musician asks again, **Then** the new pair holds the
   same notes as the first.

### User Story 2 - See how each side was made (Priority: P1)

For any two sides the A/B panel states the seed and the target track of each, and says whether the comparison is fair.

**Why this priority**: the musician also compares candidates that were made earlier, and must see when the seeds differ.

**Independent Test**: open a fair pair, then two candidates with different seeds, and read the panel's text.

**Acceptance Scenarios**:

1. **Given** a fair pair, **When** it is shown, **Then** the panel gives the seed and the track name for A and for B and says
   that the seeds are the same.
2. **Given** two candidates with different seeds, **When** they are shown, **Then** the panel gives both seeds and says that
   the pair isn't fair because the seeds differ.
3. **Given** a side without a recorded seed (the starting version, or a candidate from another source), **When** it is shown,
   **Then** the panel says "no seed recorded" for that side and never invents one.

### Edge Cases

- No song, no track or only locked tracks: the request isn't available and the panel says why.
- The musician has edits that could not be saved: no pair is made and the panel says why.
- Two tracks of the song have the chosen track's name: the request is refused before anything is stored, and the sentence
  asks for a name of its own, because the stored records name tracks by their name.
- The bars lie outside the song or are in the wrong order: the request is refused with the reason and nothing is stored.
- One of the two can't be generated or is refused by the checks: the panel names it and the reason; a candidate that was
  stored stays, and no pair is announced.
- The setting makes no difference, so both candidates hold the same notes: the panel says that they are the same.
- The request takes noticeable time: the button can't be pressed a second time while it runs, and the panel says when it ends.
- The song changes while the pair is made: both candidates are made from the version at the start of the request.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The musician MUST be able to ask for a fair pair in the A/B panel with a target track, a bar range or the whole
  song, a seed and one setting.
- **FR-002**: Both candidates MUST be generated from the same song version, for the same track and bars, with the same seed.
- **FR-003**: Each candidate's own stored record MUST hold the seed, the track and the way it was made, so the claim can be
  checked later.
- **FR-004**: The two requests MUST differ only in the chosen setting. Side A MUST be the one without it. For "repeats the
  song's motif" both sides fit the other tracks, so only the motif differs.
- **FR-005**: The panel MUST show for both sides the seed, the target track by name and the way it was made, as text that
  assistive technology can read.
- **FR-006**: The panel MUST call a pair fair only when both records hold the same seed, the same track, the same bars and the
  same starting version, and when the recorded ways they were made differ in exactly one known setting: plain generation
  against "fits the other tracks", or "fits the other tracks" against the same with the motif. Otherwise it MUST name what
  differs, that both were made the same way, that two settings differ, or that a side was made in another way.
- **FR-007**: A refusal or a failure MUST be shown with its reason, and MUST NOT change the musician's song.
- **FR-008**: The request MUST work offline, without a provider, and MUST be usable with the keyboard alone.

### Key Entities

- **Fair request**: track, bars, seed, setting, starting version.
- **Origin of a side**: seed, tracks, bars, starting version and the way it was made, as recorded with the candidate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every fair pair the two recorded seeds are equal, and equal to the seed shown for both sides.
- **SC-002**: The same request made twice gives the same notes for A and for B.
- **SC-003**: For a pair with different seeds the panel says so in 100% of the cases.
- **SC-004**: After a request the musician's song has the same version and the same notes as before.

## Assumptions

- The candidates come from the program's own offline generation, which takes a seed. A language model has no seed that
  guarantees a repeat, so it isn't offered here.
- Two settings are enough: "Fits the other tracks", with the plain generation as side A, and "Repeats the song's motif", with
  "fits the other tracks" as side A.
- The second setting needs a plain version first. It is kept as an ordinary candidate, and the panel says so.
- A pair made outside the studio window (on the command line) is a separate piece of work.

## Dependencies

The existing offline generation of candidates and their stored records. Offline; no provider call.
