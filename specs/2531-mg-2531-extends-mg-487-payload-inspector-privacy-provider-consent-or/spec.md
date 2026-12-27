# Feature Specification: MG-2531 Excluded-bar listing for the payload preview

**Feature Branch**: `feat/r7-g009-privacy` (spec folder `2531-mg-2531-extends-mg-487-payload-inspector-privacy-provider-consent-or`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2531 (extends passed MG-487 Payload inspector). Residual AC-1: the hash-bound, redacted preview covers payload binding, but there is no explicit listing of the bars left out of a scoped payload. Build an excluded-bar listing for the scoped context, cross-checked against the context bytes. Test backlog.mg2531.ac01 with planted faults. AC-2..AC-7 are covered by earlier reviews. Showing the listing in the payload inspector dialog belongs to another slot: proposed split."

**Dependency**: MG-487 (payload inspector, passed), MG-488 (context minimisation: the scoped context), MG-2480 (shared-field rows of the consent preview).

## Clarifications

### Session 2026-12-22

Each answer is a reversible default resolved without input (autonomous agent rule); none is an owner approval.

- Q: What does the cross-check read, given that the context bytes state the selected range but not the song length? → A: The
  listing, the context and the song's bar count (the same count the context builder clips to); outside-selection rows must
  equal exactly the bars of the song outside the context's stated range, and no listed bar may hold a note of the listed track
  (any track for outside-selection rows) in the context.
- Q: In which bar does a note count? → A: The bar where it starts, as the scoped context already decides what to share.
- Q: How is a private region that applies to every track (track 0) listed? → A: As one row per selected, non-private track,
  merged with that track's own regions.
- Q: Is the listing added to the MG-2480 shared-field rows? → A: No; it is a separate listing, so the existing shared-field
  rows, their text and every golden stay unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The musician sees which bars are not sent (Priority: P1)

Before a scoped request (for example "rework the bass in bars 5-12"), the musician looks at what will leave the computer. Next
to what is shared, the preview lists what is not: the bars outside the selection ("bars 1-4 and 13-20 are not sent") and the
private regions of the selected tracks ("bars 7-8 of Bass are private: not sent, counted only").

**Why this priority**: the preview shows what is shared, but a musician who wants to be sure a passage stays private must
otherwise work out the excluded bars alone.

**Independent Test**: Build a scoped context for a 20-bar song, selection bars 5-12, with one private region; build the listing.
It names bars 1-4 and 13-20 as outside the selection and the private region by track and bars, and no listed bar carries a
note in the context.

**Acceptance Scenarios**:

1. **Given** a 20-bar song and a selection of bars 5-12, **When** the listing is built, **Then** it has exactly two
   outside-selection rows, bars 1-4 and 13-20, and its text line says so.
2. **Given** a private region of bars 7-8 on a selected track, **When** the listing is built, **Then** it has a private row for
   that track's bars 7-8 and the context carries none of that track's notes in those bars.
3. **Given** a selection that covers the whole song and no private region, **When** the listing is built, **Then** it is
   empty and the text line says that every bar of the selected tracks is sent.

---

### User Story 2 - The listing cannot drift from what is sent (Priority: P1)

A listing that differed from the payload would mislead the musician. The listing is checked against the context bytes: every
bar the listing names as not sent has no note of the named track (or of any track, for outside-selection rows) in the
context, and every bar outside the context's own stated range is listed.

**Why this priority**: the preview is only trustworthy when it is read from the request content itself (MG-2480 rule).

**Independent Test**: Plant a listing that omits an excluded range and one that names a sent bar as excluded; the cross-check
rejects both.

**Acceptance Scenarios**:

1. **Given** a listing with one outside-selection range removed, **When** it is cross-checked against the context, **Then** it is
   rejected.
2. **Given** a listing that names a bar whose notes the context carries, **When** it is cross-checked, **Then** it is rejected.

### Edge Cases

- A selection that starts at bar 1 or ends at the last bar gives one outside-selection row, not two.
- A context cut at its note limit (for example 2,400 notes over a limit of 2,000) never reads as "every bar is sent": the
  `note_limit` row names the bar from which notes were cut and the counts.
- A selection running past the song's end is clipped to the song (as the scoped context already does).
- A private region on a track that is not selected is not listed (that track is not sent at all; the existing withheld count
  covers private tracks).
- A private region with bars 0 ("to the end of the song") lists its bars up to the song's last bar, clipped to the selection.
- Overlapping or adjacent private regions on one track are merged into one row; a region for every track (track 0) is listed
  once per selected, non-private track.
- Private tracks of the selection are listed as a whole-track row (all their bars withheld).
- Bars are shown 1-based to the musician; the listing never contains note content, names beyond the track reference the
  context already uses, or any text of the song's metadata.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST list, for a scoped context, every bar range of the song outside the selected bars, as rows with a
  1-based first and last bar and the reason `outside_selection`.
- **FR-002**: The system MUST list every private region of a selected, non-private track that overlaps the selection, clipped
  to the selection and merged per track, as rows with the track reference used in the context and the reason `private_region`;
  a selected private track is one row with the reason `private_track` covering the selection. When the context was cut
  at its note limit (`truncated`), the listing MUST also carry one row with the reason `note_limit`, from the bar of the
  first note that was cut to the end of the selection, with the number of notes sent and the number there were
  (amendment after review, 2026-12-22).
- **FR-003**: The rows MUST be in a fixed order: outside-selection rows by first bar, then private-track rows, then
  private-region rows by track order in the song and first bar, then the `note_limit` row.
- **FR-004**: The system MUST give one plain text line for the preview about notes, since chord symbols and sections can
  still be sent: e.g. "Notes not sent: bars 1-4, 13-20 (outside the selection); bass 1 bars 7-8 (private)." (track
  references as the context writes them, FR-002; a private track reads "<reference> (private track, bars 5-12)"; a cut
  context adds "from bar 15, notes over the limit of 2000 (2000 of 2400 notes sent)"), or "The notes of every bar of the
  selected tracks in bars 1-20 are sent." when nothing is excluded.
- **FR-005**: The system MUST cross-check a listing against the context bytes and the song's bar count and refuse it when an outside-selection range is
  missing or wrong, or when a listed bar carries a note of the listed track (any track for outside-selection rows) in the
  context, or when a row is out of the song's bounds or has an unknown reason, or when the context is cut at its note limit
  and the listing has no `note_limit` row (or has one for a context that was not cut, or a sent note lies after its first
  bar).
- **FR-006**: Building the listing MUST NOT change the context bytes, the payload digest or any stored output; it sends nothing.
- **FR-007**: CTest `backlog.mg2531.ac01` MUST prove FR-001..FR-005 on synthetic songs with no provider, no key and no network,
  and MUST reject three planted listings (an omitted excluded range; a sent bar named as excluded; a cut context listed
  without its `note_limit` row, the behaviour before the review), printing
  `planted fault (...): caught` for each.

### Key Entities

- **Excluded-bar row**: reason (`outside_selection`, `private_track`, `private_region`, `note_limit`), track reference
  (empty for outside-selection and note-limit rows), first bar and last bar (1-based, inclusive).
- **Excluded-bar listing**: the ordered rows plus the plain text line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the fixture songs, 100% of the bars not carried by the context are covered by a listing row, and 0 listed bars
  carry a note of the listed track.
- **SC-002**: Both planted listings are rejected (2 of 2).
- **SC-003**: The context bytes before and after building the listing are identical (byte-equal digest).
- **SC-004**: The check opens 0 network connections and reads 0 keys.

## Assumptions

- AC-2..AC-7 of the ledger row are recorded as covered by earlier reviews (RR04-0004, codex-wave-009:201, codex-wave-009:219,
  CX013-0236, CX013-0237, R-IDEA-6263); nothing is built for them in this id.
- Showing the listing inside the payload inspector dialog is studio window work owned by another slot; it is proposed as a
  split. This id delivers the listing and its text line for that dialog to show.
- Synthetic fixtures are not evidence of any real run.
