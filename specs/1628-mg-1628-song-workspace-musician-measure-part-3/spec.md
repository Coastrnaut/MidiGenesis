# Feature Specification: Each phrase names the roles that produced it

**Feature Branch**: `feat/spec-ahead-4`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1628 (CAP-0227 AC-3): each phrase links to the roles that produced it. Test
backlog.cap_0227.ac03_phrase_links_source_roles.

**On main today (mostly met)**: MG-3048's phrase lineage (one track, some bars) lists every earlier version in which the
phrase's notes changed, with who made it (person, import, assistant role or system), the role and model of an assistant,
the operation and the reason (include/midigenesis/workspace/phrase_lineage.h, src/workspace/phrase_lineage.cpp:60-87;
tests backlog.mg_3048.ac01_phrase_lineage and backlog.mg_3048.ac01_lineage_in_export,
tests/cli/studio/reports/reports.cmake:27-28). What is missing is a short answer to the AC's question: which roles
produced this phrase, without reading every step, and the AC's own test.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Is the role list stored? â†’ A: No: it is worked out from the steps each time the record is made, like the rest of
  the record; nothing new is written to the workspace
- Q: Does the role list count in the record check? â†’ A: Yes: checking a record also checks that its role list matches
  its steps, so a record with a planted role is refused (code lineage.roles)
- Q: How are the other authors named? â†’ A: "person", "import" and "system", from the steps' author type, each at most once

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which roles made a phrase (Priority: P1)

A musician selects bars 3-4 of the lead part, which the melody role wrote, the arranger role changed and the musician
then edited by hand. The phrase's record names the roles "melody" and "arranger" (in the order they first touched the
phrase) and says a person also edited it.

**Independent Test**: planted workspace history with commits by two assistant roles and one person on one phrase; the
record lists both roles once each, in first-touch order, and marks the person's edit.

**Acceptance Scenarios**:
1. **Given** a phrase written by role A, then changed by role B, then by a person, **When** its record is made, **Then**
   it names roles A and B in that order and that a person edited it.
2. **Given** a phrase that only a person ever wrote, **When** its record is made, **Then** it names no role and says the
   person wrote it.
3. **Given** a version on the way back cannot be read, **When** the record is made, **Then** the roles found so far are
   named and the record stays marked open (as today), so no role is claimed beyond what was read.

### Edge Cases

- The same role touching the phrase several times: named once.
- An imported phrase (from a MIDI or project file): no role; "import" is named as the source.
- Versions that changed other bars only: not counted (as in today's lineage).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A phrase's record MUST name every assistant role whose versions changed the phrase's notes, once each, in
  the order they first changed it.
- **FR-002**: The record MUST also say whether a person, an import or the system changed the phrase.
- **FR-003**: The roles MUST come only from the steps the record already lists; an open record names only what was read.
- **FR-004**: Existing fields of the record and its existing checks (MG-3048) MUST stay as they are; one check is added,
  for the new role summary. Stored versions keep their meaning and nothing new is stored.

### Key Entities

- **Phrase roles**: the ordered assistant roles and the other kinds of author (person, import, system) of a phrase.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted history, the record names 2 of 2 roles in first-touch order and the person's edit.
- **SC-002**: A person-only phrase names 0 roles.
- **SC-003**: A record made from a history with one unreadable version names only roles from readable versions and stays
  open.

## Assumptions

- Song kinds: workspace songs (only they keep versions); a classic `.mgproj` song has no history and no record.
- Offline; no provider calls or spend; no prompt or transcript is read; no metric registry rows.
- The studio's lineage view and the album export show the record; showing the new short list there is a small studio
  window slot change if the view lists fields by hand.
- No real artist or song names in fixtures.
