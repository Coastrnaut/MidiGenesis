# Feature Specification: A correction and its link are stored together

**Feature Branch**: `platform/macos-arm64` (joins in gate 12)

**Created**: 2026-12-28

**Status**: Draft

**Input**: User description: "MG-5278, item A4 of MG-4691: a correction and its link are stored in two steps. If the second write fails, the child stays unlinked and a repeat is refused as noop, so the correction is lost. Both writes go in one commit; or a stop between the two is made good at the next opening, or a repeat reuses the open request. After a stop between them there is at most one request. Never a noop for a child without its link. Say what happens to corrections that already lie unlinked in a person's song." (lead, docs/lab/macos.md, 2026-12-28 01:52 EST)

## Background

A person picks a candidate and asks for a correction ("raise the passing tone"). Three things are stored: the **request**, the
corrected candidate (the **child**), and the **link** that says "this one was corrected into that one". Today:

- The child and the link are stored one after the other. If the link can't be stored, the child is there without it. The person
  sees an error, tries again, and reads "the corrected music equals an existing candidate of this task". The correction can't
  be finished any more, and its origin isn't shown anywhere.
- Each try stores a new request. After a stop between request and child, a second try leaves two requests for one correction.

## Clarifications

### Session 2026-12-28

Answered by the author with the recommended, reversible default (autonomous run).

- Q: One commit, repair at the next opening, or repair on a repeat? → A: One commit for child and link, so that no new unlinked child can come about. A repeat repairs older ones. Nothing is written just because a song is opened.
- Q: When is an old candidate the unlinked child of a correction, and not one that only has the same notes? → A: When it has no link, the same maker (role, provider profile, model names, mock mark), isn't a person's own edit, and a request on the same original that has no link yet was stored before it or at the same time. Otherwise it stays "equals an existing candidate".
- Q: Which request does the repaired link name? → A: The request of the repeat if it isn't later than the child; otherwise the latest one without a link that isn't later than the child.
- Q: When is a request reused? → A: When it names the same original and the same instruction, has no link yet and doesn't belong to a saved revision. If there are several, the oldest.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A correction is stored whole or not at all (Priority: P1)

**Why this priority**: today the person's correction is lost for good after one failed write.

**Independent Test**: a song whose store fails at a chosen write; correct a candidate, then try again.

**Acceptance Scenarios**:

1. **Given** a saved request, **When** any one write of storing the correction fails, **Then** the song lists no corrected
   candidate without its link.
2. **Given** that failure, **When** the person tries the same correction again, **Then** it succeeds: one corrected candidate,
   one link, one request.
3. **Given** the same song open in two windows, **When** the second one stores the same correction as a whole just before the first
   one stores it, **Then** both report success with the same corrected candidate, and the song holds it once, with one link and one request.

---

### User Story 2 - An older unlinked correction is taken up again (Priority: P1)

**Why this priority**: songs may already hold such corrections.

**Independent Test**: a song with a child stored the old way, without a link; correct the same candidate in the same way.

**Acceptance Scenarios**:

1. **Given** a song with an unlinked child, **When** the person asks for the same correction again, with the same or other
   words, **Then** that child gets its link and is shown as the correction; no second candidate is stored.
2. **Given** a candidate that isn't a correction and has the same notes, **When** a correction leads to these notes, **Then** it
   is refused as today and no link is made.
3. **Given** a song with an unlinked child, open in two windows, **When** the second one links it just before the first one does,
   **Then** both report success with that child, and it has one link.

---

### User Story 3 - A repeat doesn't pile up requests (Priority: P2)

**Why this priority**: the list of requests would tell of two wishes where the person had one.

**Independent Test**: store a request, stop, ask again.

**Acceptance Scenarios**:

1. **Given** a request without a correction, **When** the person asks for the same thing again, **Then** there is still one request.
2. **Given** a finished correction, or another original, or another instruction, **When** the person asks, **Then** a new
   request is stored.
3. **Given** a saved revision, **When** the person saves an equal one, **Then** each keeps a request of its own, as today.

### Edge Cases

- The write succeeds and the store reports a failure: the repeat finds child and link and returns them.
- The new version is stored on its draft branch before child and link (as today, for all candidates). A stop right after it
  leaves a draft that no list shows; the repeat uses it.
- Another window stores the same child between the check and the write: the outcome is looked at again, and no second link is made.
- A song that can only be read: refused as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The corrected candidate's record and its link MUST be stored in one commit.
- **FR-002**: After any single failed write, the same correction MUST succeed on a repeat, with one child, one link and one request.
- **FR-003**: A correction MUST NOT be refused as "noop" because of a child without its link; the child gets its link instead.
- **FR-004**: A candidate that isn't an unlinked correction (Clarifications) MUST be refused as today, and MUST NOT get a link.
- **FR-005**: A repeat MUST reuse the open request (Clarifications). It MUST NOT reuse the request of a saved revision.
- **FR-006**: No child MUST get more than one link, also when two windows store at once.
- **FR-007**: What is stored in the normal case MUST stay the same: the same records with the same content in the same order.
- **FR-008**: No network, no provider, no change to the other items of MG-4691.

### What happens to corrections that already lie unlinked

They stay in the song as they are: listed as candidates, with their notes, and approvable. Opening a song changes nothing. Until a
repeat they don't show from which candidate they came. When the person asks for the same correction again, the child gets its link. If two
requests were stored for it by earlier tries, the link names the one it was made for, and the other stays in the list of requests.

### Limits

- For a correction by a provider, a second try normally brings other notes, so an old unlinked child is seldom met again. It stays
  a normal candidate. A provider is never asked again because of this change.
- A provider's own candidate that was stored after the request, by the same model and with exactly the same notes, can't be told
  from an unlinked correction. It would get the link. The person then gets the notes that they asked for, instead of a refusal.
- An unlinked correction of another original, on the same base, by the same maker and with the same notes, would be linked to the
  original of this request. Its record doesn't say which original it was made from.
- The words of the requests aren't compared for an old child, so its link can name an open request with other words.
- In all three cases nothing is lost: the lineage list shows one line that is wrong.

### Key Entities

- **Request**: the person's wish: the original, bars, tracks, words. **Open**: no link names it and no saved revision owns it.
- **Child**: the corrected candidate. **Link**: original, child and request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a failure at each write in turn, 100% of the repeats succeed with one child, one link, one request. Before the
  repair the test is red.
- **SC-002**: In 0 of these runs the song lists a child without a link.
- **SC-003**: An unlinked child from before gets its link on the first repeat, and a candidate that isn't one never does.
- **SC-004**: The existing tests of corrections and revisions stay green, unchanged.

## Assumptions

- Storing one commit is all or nothing, on every platform (tested elsewhere).
- Storing a finished revision's outcome is a step of its own and isn't changed: its repeat finds the linked child.
