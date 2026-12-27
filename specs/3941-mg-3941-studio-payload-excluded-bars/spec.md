# Feature Specification: Payload inspector lists the bars left out of the request

**Feature Branch**: `feat/mg-3940-3946-studio-parts`
**Created**: 2026-12-22
**Status**: Draft
**Input**: User description: "MG-3941 Studio: payload inspector lists the excluded bars. The payload inspector dialog
lists the bars left out of the outbound context (core MG-2531: excluded_bars.h, context_scope.h). AC-1: the inspector
lists each excluded bar range with its reason | AC-2: the list matches the core excluded-bar result for the same request |
AC-3: with no excluded bars the dialog says so; offscreen test. Studio only, sends nothing, no core change."

## Clarifications

### Session 2026-12-22

Autonomous run (lead's standing rule: recommended option taken, recorded here, reversible).

- Q: Is the bar list part of the exact payload text that the inspector shows? → A: No; it is a separate section below
  the payload text, which stays the rendering of exactly the bytes that would be sent.
- Q: What happens when the host gives a listing but not the request's context to check it against? → A: The check
  cannot pass, so the list is reported as not matching this request and Send is unavailable (fail closed).
- Q: Where does the person see why Send is unavailable after a failed check? → A: In the section's message, and the
  same text is the Send button's tooltip; the inspector's top line about the destination stays unchanged.

### Session 2026-12-23

Repair of the independent checklist reader (reader ae11, 2026-12-23; decision 446, A3), no questions asked.

- Q: Which scenario checks FR-011 (keyboard, name, description)? → A: User Story 1 scenario 4.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which bars stay on this computer before approving a send (Priority: P1)

A person is about to approve a request that carries only part of the song (a bar selection, private tracks or private
regions). The payload inspector, which already shows the exact bytes that would be sent, also lists every bar range the
request leaves out, each with its reason (outside the selection, private track, private region) and, for private parts,
the track it belongs to, plus the one-line summary the core gives.

**Why this priority**: MG-2531 built the core listing for this preview; without the studio part the person cannot see
what is withheld without reading the raw JSON.

**Independent Test**: Open the inspector offscreen with a planted song and scope (bars outside the selection, one
private track, one private region) and read the listed rows and the summary line.

**Acceptance Scenarios**:

1. **Given** a request that carries bars 5-8 of a 12-bar song, **When** the inspector opens, **Then** it lists
   "bars 1-4: outside the selection" and "bars 9-12: outside the selection".
2. **Given** a selected private track and a private region on another selected track, **When** the inspector opens,
   **Then** it lists one row for the private track and one per merged private region, each naming the track reference
   the request uses and its bars.
3. **Given** any listing, **When** the inspector opens, **Then** its rows are the core listing's rows for the same song,
   scope and privacy choices, in the same order and count, and the summary line is the core's text word for word.
4. **Given** the open inspector, **When** Tab is pressed through it, **Then** the list takes the focus and is
   announced as 'Bars left out of this request' with the summary as its description.

---

### User Story 2 - Told plainly when nothing is left out (Priority: P1)

When the request carries every bar of the selected tracks, the inspector says so instead of showing an empty list.

**Why this priority**: ledger AC-3; an empty list could be read as "not checked".

**Independent Test**: Open the inspector with a scope covering the whole song and no private parts.

**Acceptance Scenarios**:

1. **Given** a request that carries every bar of the selected tracks, **When** the inspector opens, **Then** the section
   reads "No bars are left out of this request." followed by the core's line ("The notes of every bar of the
   selected tracks in bars 1-12 are sent.", MG-2531 FR-004), and the list has no rows.

---

### User Story 3 - A list that does not match the request is never shown as true (Priority: P2)

If the listing cannot be made, or it does not match the bytes of the request (a bar listed as withheld that is in fact
sent, or bars outside the selection missing from the list), the inspector says so and the payload cannot be sent from
this preview.

**Why this priority**: a wrong privacy list is worse than none; the core cross-check exists for this.

**Independent Test**: Give the inspector a listing whose rows disagree with the request's context, and one source that
fails; check the message and that Send is unavailable.

**Acceptance Scenarios**:

1. **Given** a listing that names a sent bar as withheld, **When** the inspector opens, **Then** it shows
   "The list of bars left out does not match this request (excluded.sent_bar): nothing can be sent from this preview."
   and "Send this payload" is unavailable.
2. **Given** a listing that cannot be made (for example the selection is empty), **When** the inspector opens, **Then**
   it shows "The bars left out could not be listed: <reason>" and "Send this payload" is unavailable.

### Edge Cases

- A request with no bar scope (the existing whole-song requests): the section is not shown and the inspector is unchanged.
- Changing a sharing toggle re-reads the listing with the new choices, because track references can follow the
  track-name choice.
- A single bar is written "bar 6", a range "bars 5-8".
- Many rows (for example 40 private regions): the list scrolls; every row stays listed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the host gives the inspector a bar listing for the request, the inspector MUST show a section
  "Bars left out of this request" with one row per listed range, in the core listing's order.
- **FR-002**: Each row MUST read "<bars>: outside the selection" for bars outside the selection,
  "<track>, <bars>: private track" for a private track and "<track>, <bars>: private region" for a private region, where
  <bars> is "bar N" or "bars N-M" (1-based, inclusive) and <track> is the track reference the request itself uses.
- **FR-003**: Below the rows the inspector MUST show the core listing's summary line unchanged.
- **FR-004**: With no rows the section MUST read "No bars are left out of this request." followed by the core line.
- **FR-005**: The listing MUST be read again whenever the payload is re-rendered (each sharing toggle), with the same
  sharing choices as the payload.
- **FR-006**: Before showing a listing the inspector MUST cross-check it against the request's context with the core
  check; on a mismatch it MUST show "The list of bars left out does not match this request (<code>): nothing can be sent
  from this preview." and make "Send this payload" unavailable, with that message as its tooltip, and list no rows. A listing given
  without the request's context counts as a mismatch (the check cannot pass).
- **FR-007**: When the listing cannot be made the inspector MUST show "The bars left out could not be listed: <reason>"
  and make "Send this payload" unavailable, with that message as its tooltip, and list no rows.
- **FR-008**: Without a listing source the inspector MUST look and behave exactly as before (no section).
- **FR-009**: The section MUST NOT contain notes, song or track names beyond the track references the request itself
  carries; it shows bar numbers, reasons and references only, and it is not written to any log or transcript.
- **FR-010**: The inspector MUST still send nothing itself; the listing, the check and a refresh make no outbound
  connection and change no byte of the payload.
- **FR-011**: The section MUST be reachable by keyboard and named for assistive technology ("Bars left out of this
  request"), with the summary as its description.
- **FR-012**: The section MUST be separate from the payload text; the payload text MUST stay exactly the rendering of
  the bytes that would be sent.

### Key Entities

- **Bar listing**: the core result for one request: rows (reason, track reference, first and last bar) and one summary
  line.
- **Request context**: the scoped context the request carries; the listing is checked against it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 3 planted scopes (selection only, private track, private regions) the rows shown equal the core rows
  one for one (count, order, reason, track, bars) and the summary equals the core text: 3 of 3.
- **SC-002**: A whole-song scope with nothing private shows the "No bars are left out" line and zero rows.
- **SC-003**: 2 planted faults (a sent bar listed as withheld; a failing listing) each disable Send and show their message.
- **SC-004**: The existing payload inspector checks pass unchanged (no source set).
- **SC-006**: A planted listing of 40 private regions shows all 40 rows (none dropped) and the section appears without a
  visible delay (under 100 ms in the offscreen test).
- **SC-005**: No outbound connection is opened by opening the inspector, toggling sharing or re-reading the listing
  (the offscreen test uses no server).

## Assumptions

- The host that builds a scoped request gives the inspector the listing source (song, scope and privacy choices) and the
  request's context; today no studio flow sends a scoped context through this inspector, so the source is the dialog's
  interface and its offscreen test, ready for the scoped request flows.
- Bar numbers and track references come from the core unchanged; the studio adds wording only.
- No core change: the core listing and check (MG-2531) are used as they are.
