# Feature Specification: The AI edit summary lists changes outside the requested part (MG-3795)

**Feature Branch**: `feat/g-studio-window-4`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-3795 (split from MG-3781, AC-5). Lead ruling: the change summary is the one shown with an AI edit
proposal, before the person accepts it. Test `backlog.cap_0247.ac05_changes_outside_part_listed` [fail: the summary
shows only the requested part].

## Clarifications

### Session 2026-12-20

- Q: How are both a section and an instrument combined? → A: a change is inside only when its section and its lane both match; several sections or several instruments widen each side.
- Q: What does the summary read? → A: "Requested part: Chorus; bass." then "Outside the requested part:" with one line per range, or "Nothing outside the requested part changes.".
- Q: Which words name a lane? → A: the lane's own number or name words are not used; a fixed table maps words such as "bass", "guitar", "kick", "drums" to lanes by role and by the lane name.
- Q: What if the named instrument has no lane in the song? → A: the word narrows nothing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I see what the AI changed beyond what I asked (Priority: P1)

A musician asks for a change to one part of the song in a sentence ("raise the chorus bass by a whole step") and gets a
proposal for the whole song. Before accepting it, the summary says which changes lie outside the part the sentence
names, so an unasked change to the verses or the guitar is not accepted by accident.

**Why this priority**: today every affected range is in one list; nothing says that some of them were not asked for.

**Independent Test**: check a mock proposal that changes bass and guitar in choruses and verses against a sentence that
names the chorus bass; read the summary.

**Acceptance Scenarios**:

1. **Given** a request that names a section and an instrument, **When** the proposal also changes other sections or
   lanes, **Then** the summary names the requested part and lists each change outside it with section, lane and bars.
2. **Given** a request that names a part, **When** every change lies inside it, **Then** the summary says that nothing
   outside the requested part changes.
3. **Given** a request that names no section and no instrument, **When** the proposal is shown, **Then** the summary
   says nothing about an outside part, because the whole song was asked for.

### Edge Cases

- The sentence names only an instrument: changes to that instrument in any section are inside.
- The sentence names only a section: changes to any lane in every section with that label are inside.
- The sentence says "whole song", "entire song" or "everywhere" and names no instrument: the whole song was asked for.
- A controller change of a lane is not tied to a section: it is inside only when no section was named and its lane was.
- An edit of a selected section: changes outside the selection are refused before a summary exists, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For a change to the whole song, the summary shown before Apply MUST list every changed range outside the
  part the sentence names, with section, lane and bars.
- **FR-002**: The summary MUST name the part it took from the sentence, so the person can see how the sentence was read.
- **FR-003**: When a part was named and nothing outside it changes, the summary MUST say so.
- **FR-004**: When the sentence names no part, the summary MUST NOT claim any change is outside.
- **FR-005**: Listing outside changes MUST NOT refuse or alter the proposal, change what is sent to a provider, or apply
  anything; the person decides.

### Key Entities

- **Requested part**: the section labels and the instruments the sentence names; empty means the whole song.
- **Outside change**: a changed range (section, lane, bars) that is not in the requested part.

## Success Criteria *(mandatory)*

- **SC-001**: In the reference proposal, 100% of the changed ranges outside the named part are listed as outside and no
  range inside it is.
- **SC-002**: The bytes of every request in the stored reference set stay the same.
- **SC-003**: The outside changes can be read before the person can press Apply.

## Assumptions

- Instruments are recognised from a fixed list of English instrument words; a section by the first word of its label,
  singular or plural (the same rule the studio uses to ask "which chorus?"). A word that is not recognised narrows
  nothing. A wrong reading is visible, because the summary names the part it understood.
