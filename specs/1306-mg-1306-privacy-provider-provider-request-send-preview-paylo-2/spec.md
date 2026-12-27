# Feature Specification: MG-1306 A private harmony track: say harmony is unknown, mark it locally, send nothing of it

**Feature Branch**: `feat/spec-ahead-3` (spec ahead; build branch chosen by the lead)
**Created**: 2026-12-22
**Status**: Draft
**Ledger**: MG-1306 (CAP-0020, musician, R7-G019 privacy/provider). Extends passed MG-488 (scoped context with private
tracks) and MG-2480 (shared-field rows in the consent preview). Input: "Exclude private harmony track then inspect
preview and generated context. Explain insufficient harmony without guessing its contents. Plant truthful omission
count paired with invented harmonic claims. || Mark track private, preview locally and inspect request. Local exclusion
marker appears, remote payload has neither private name nor contents. Plant marker copied to wire."

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Which requests does this cover? → A: Requests built from the scoped context (MG-488) and the requests built on it (the one-bar diff request); the MG-179 musical summary has no private-track choice and is unchanged (recommended default under the autonomy rule).
- Q: What does the fixed statement say? → A: "Harmony of bars <a>-<b> is not shared: the harmony track is private. Do not assume chords for these bars." with the 1-based bar runs (contiguous runs joined by ", ", for example "2-4, 7"), and the count of chord entries withheld.
- Q: Does the song key stay shared? → A: Yes. Tempo, metre and key are song-level and stay; no chord, numeral or progression may be derived from them for the withheld bars.
- Q: Where is the local marker made? → A: By a separate local-only step that reads the song and the private choices and returns marker lines for the preview; it never writes into the request context.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Harmony is said to be unknown, not guessed (Priority: P1)

The musician keeps their harmony part (chords, pad, piano or strings) private and asks the AI for help on another part.
The preview and the context the AI receives say plainly that the harmony of these bars is not shared, so the AI is
told it does not know the chords. Nothing in the request states, hints at or guesses chords for those bars.

**Why this priority**: a count of withheld tracks next to guessed chords tells the provider the private content anyway
and misleads the AI into working against chords that are not there.

**Independent Test**: build a request for a song whose only harmony track is private; the request carries the
fixed harmony-not-shared statement and the withheld count, and no chord symbol, numeral, pitch class or key-derived
chord claim for the bars concerned.

**Acceptance Scenarios**:

1. **Given** the only harmony track in the selected bars is private, **When** the request is built, **Then** the
   context says harmony is not shared for those bars and carries no chord symbols, numerals or pitch classes there.
2. **Given** the same, **When** the preview is shown, **Then** it has a row saying harmony is not shared because the
   harmony track is private, with the number of chord entries withheld.
3. **Given** another harmony track in the same bars is shared, **When** the request is built, **Then** the chords are
   shared as today and only the private track is withheld.
4. **Given** a build that pairs the true withheld count with invented harmony claims, **When** the check runs, **Then**
   it fails.

---

### User Story 2 - A local marker for a private track that never reaches the wire (Priority: P1)

In the local preview, each private track appears as a marker such as "Private track 'Warm Pads': not sent (120 notes)",
so the musician sees what is kept back. The bytes sent carry neither the track's name, nor its notes, nor the marker.

**Why this priority**: the musician needs to see the exclusion; the provider must not learn the name, which can itself
be private.

**Independent Test**: mark a track named with a unique word private; the local preview shows the marker with that name;
the request bytes contain neither the word nor the marker text nor any of the track's notes.

**Acceptance Scenarios**:

1. **Given** a private track with a unique name, **When** the local preview is shown, **Then** it shows the marker with
   that name and its note count.
2. **Given** the same, **When** the request bytes are inspected, **Then** neither the name, the marker text nor any note of
   that track appears.
3. **Given** a build that copies the marker into the request, **When** the check runs, **Then** it fails.
4. **Given** no private track, **When** the local preview is shown, **Then** no marker appears and the request is
   byte-identical to today's.

### Edge Cases

- Every selected track private: the existing refusal (nothing shared) stays; no marker leaks.
- A private region (part of a track) on a harmony track counts as withholding harmony for those bars only.
- The song's title or another track's name containing the private track's name: the name is still not sent where it
  comes from the private track; other fields follow the existing sharing toggles.
- A private harmony track that is not among the selected tracks still counts: its bars are withheld the same way.
- Bars with no harmony track at all keep their chords as today (nothing private covers them).
- Chords marked estimated (guessed from notes on import) follow the same rule.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A harmony track covers a bar when it has a note sounding in it. When at least one private harmony track
  (or private region of one) covers a bar of the request and no shared harmony track does, the request MUST NOT carry chord
  symbols, numerals, pitch classes or other harmony claims for that bar.
- **FR-002**: The request MUST then carry one fixed statement, "Harmony of bars <a>-<b> is not shared: the harmony track
  is private. Do not assume chords for these bars.", and the count of chord entries withheld. Tempo, metre and key stay.
- **FR-003**: The preview MUST show a row for that statement and count, derived from the request content.
- **FR-004**: A chord entry that lies only in bars covered by a shared harmony track (or in bars with no harmony track)
  MUST be shared as today. A chord entry that overlaps any withheld bar is withheld whole (privacy wins over a partly
  shared span).
- **FR-005**: The local preview MUST show one marker per private track with its name and note count, made by a
  local-only step that never writes into the request.
- **FR-006**: The marker MUST be produced only for the local preview and MUST NOT appear in the request bytes; the
  private track's name and notes MUST NOT appear either.
- **FR-007**: Requests without private tracks MUST be byte-identical to today's; stored projects and songs replay
  unchanged.
- **FR-008**: Tests MUST use built songs and recording stand-ins only; no provider call; stand-ins never count as real
  models.
- **FR-009**: This covers requests built from the scoped context and those built on it; the musical summary path is
  unchanged.

### Key Entities

- **Harmony track**: a track whose role is pad, piano, chords or strings (the existing harmony-role rule).
- **Harmony withheld statement**: the fixed sentence and the count of chord entries withheld, with the bars it covers.
- **Local exclusion marker**: private track name and note count, shown only on this computer.

## Success Criteria *(mandatory)*

- **SC-001**: For a song whose only harmony track is private, 0 chord symbols, numerals or pitch classes are sent for its
  bars, and the statement and count are present (1 of 1).
- **SC-002**: A planted invented harmony claim beside the true count is detected (the check fails).
- **SC-003**: On a song whose title and other track names do not contain it, the private track's unique name appears 0
  times in the sent bytes and 1 time per private track in the local
  preview.
- **SC-004**: A planted copy of the marker into the request is detected.
- **SC-005**: Requests without private tracks are byte-identical to the current ones (0 changed bytes on the fixtures).

## Assumptions

- "Private" is the MG-488 private-track and private-region choice; how the musician sets it in a window is outside this
  feature.
- The song-level chord list is treated as harmony content for bars where all harmony tracks are private (the safer
  reading; it can carry what the private part plays).
- Everything here is in the Qt-free core; no window part.
