# Feature Specification: MG-3349 A variant's difference shows timing, contour and accompaniment changes apart

**Feature Branch**: `spec/mg-3349-difference-apart` (spec ahead; built later)
**Created**: 2026-12-23
**Status**: Draft
**Input**: Ledger MG-3349 (wrong-target asks near MG-1073, kept by the full review). AC-1: timing, contour and accompaniment changes shown apart [pending_amend CX012-0242]. The source unit CX012-0242 is not in the repository; the reading below is ours (a reversible default), confirmed by the lead on 2026-12-23.

## What is there at 5a4c65af3e

- MG-1073's variant generation panel has a Difference column per stored variant: "+A -R ~M notes, bars F-T", with the spoken form "A notes added, R removed, M changed, bars F to T" (src/gui/variant_generation_panel.cpp:463-479).
- The numbers come from the stored candidate only (VariantJobService::difference, src/orchestration/variants/variant_jobs.cpp:781-814): the stored evaluation's added, removed and modified counts and the bars the stored patch touches.
- The stored patch names, for each changed note, which of pitch, start, length and velocity changed (include/midigenesis/orchestration/result_ingestion.h:68-74). Tracks carry a role, one of which is Lead (include/midigenesis/core/score.h:43-45).
- Nothing splits the changed count, so a person cannot tell a variant that moved the rhythm from one that changed the melody line or one that only changed the backing. The ask is open.

## Clarifications

### Session 2026-12-23

- Q: What are melody and accompaniment? → A: Our reading (reversible default, confirmed by the lead 2026-12-23; CX012-0242 is not in the repository): the melody is every track whose role is Lead; the accompaniment is every other track (drums included).
- Q: What are timing and contour changes? → A: Among changed melody notes, a timing change is one whose start or length changed, a contour change one whose pitch changed. A note with both counts in both, and the text says "a note can count in both". A velocity-only change of a melody note is in neither and stays only in the changed total (on an accompaniment track it counts in the accompaniment number, like any changed note).
- Q: What does the accompaniment count hold? → A: Every added, removed or changed note on an accompaniment track, as one number.
- Q: What does a song without a Lead track show? → A: "no melody track" in place of the timing and contour numbers; the accompaniment number covers every track.
- Q: Which views show the split? → A: The variant generation panel's Difference column only (the view MG-1073 owns). The candidate decisions panel and the compare dock keep their texts; a later id may reuse the numbers.
- Q: Does the existing text change? → A: No. "+A -R ~M notes, bars F-T" stays first, word for word; the split is added after it. Stored records are not changed; the split is read from the stored candidate and base, like the existing numbers.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what kind of change a variant made (Priority: P1)

A musician compares stored variants and sees, per row, whether the melody's timing, the melody's line or the backing changed.

**Independent Test**: the studio's variant generation panel offscreen with stored variants planted to change only timing, only pitch, only accompaniment, and both pitch and timing of one melody note.

**Acceptance Scenarios**:

1. **Given** a stored variant that moves three melody notes later and changes nothing else, **When** its row is shown, **Then** the Difference cell reads the existing text followed by "; melody: timing 3, contour 0; accompaniment 0", and its spoken description says "melody: 3 timing changes, 0 contour changes; accompaniment: 0 notes".
2. **Given** a stored variant that changes the pitch of two melody notes, **Then** the split reads "melody: timing 0, contour 2; accompaniment 0".
3. **Given** a stored variant that adds four bass notes and changes one drum note, **Then** the split reads "melody: timing 0, contour 0; accompaniment 5".
4. **Given** a stored variant that changes both the pitch and the start of one melody note, **Then** the split reads "melody: timing 1, contour 1 (a note can count in both); accompaniment 0".
5. **Given** a song with no Lead track and a stored variant that changes two notes, **Then** the split reads "no melody track; accompaniment 2".
6. **Given** a planted copy where the split is computed from the changed total only (all counted as timing), **When** the test runs, **Then** scenarios 2 and 3 fail.

### Edge Cases

- A note added or removed on a melody track counts in the existing added or removed total only, not in timing or contour (it has no earlier value to compare).
- A variant whose patch is empty shows "+0 -0 ~0 notes" as today and the split "melody: timing 0, contour 0; accompaniment 0".
- A stored candidate or base that cannot be read shows today's "difference unavailable (<code>)" and no split.
- A note whose track changed role between base and candidate is classed by its role in the candidate.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For each stored variant the difference MUST also report, from stored data only: melody timing changes, melody contour changes and accompaniment notes, with the definitions of the Clarifications.
- **FR-002**: The Difference cell MUST keep its existing text unchanged at its start and add the split after it in the form of US1; the spoken description MUST add the same in words.
- **FR-003**: A song without a Lead track MUST show "no melody track" in place of the melody numbers.
- **FR-004**: A test on the user's way (studio offscreen) MUST cover US1 scenarios 1-5 and fail on the planted copy of scenario 6.
- **FR-005**: No stored record, evaluation count or existing difference number MAY change.

### Key Entities

- **Variant difference**: the existing added, removed, changed counts and bar range, plus melody timing, melody contour and accompaniment counts.

## Success Criteria *(mandatory)*

- **SC-001**: 5 of 5 planted variants show the expected split; the existing text is byte-identical in all 5.
- **SC-002**: the planted copy fails at least scenarios 2 and 3.

## Assumptions

- The reading of melody and accompaniment is ours, not the source's (CX012-0242 is not in the repository); it is a reversible default confirmed by the lead on 2026-12-23; if the lead rules otherwise (for example melody = the tracks the task varies), only FR-001's definitions and the test's expectations change.
- No provider, no network, no holdout path, no Music folder. Size: about 2 h.
