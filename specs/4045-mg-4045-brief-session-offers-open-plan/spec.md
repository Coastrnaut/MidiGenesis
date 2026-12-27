# Feature Specification: A refused brief session offers the plan of the open song

**Feature Branch**: `feat/locks-follow-up`

**Created**: 2026-12-22

**Status**: Draft

**Input**: ledger entry MG-4045 (found while building MG-3947)

## Context

A composer session that starts from a brief begins with a small plan of its own. Over a song with a locked track it cannot start, because that
plan has none of the locked music (MG-3947). The refusal says "start from a plan of the open song", but not whether there is one or how to get to
it. Often the plan is right there, in the plan panel. This feature makes the refusal name it and puts a button beside it.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Which text counts as the plan of the open song? → A: The text of the plan panel, when it is a plan with exactly the track names of the open song
  and a session over it could start with every lock kept. Anything else is not offered.
- Q: Is the offer a question that has to be answered? → A: No. It is a button beside the message. Doing nothing is the "no".
- Q: What does the button do? → A: The same as "Start from MGL plan" with the settings of the panel, the question for consent included. Genre and
  duration of the brief are not used, and the button's description says so.
- Q: When does the offer end? → A: When a session starts, when a start is tried again, when the song changes in any way, or when another song is
  shown. When only the plan text was changed, the button starts nothing and says so.
- Q: Does the refusal of a plan, or of an interrupted run, offer something too? → A: No. There the plan itself is what the lock refuses.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The refusal shows the way on (Priority: P1)

A person has locked the lead of a song that was made from a plan, and starts a session from a brief. The refusal names the lock, says that the plan
"Night drive" of the open song can be used, and shows a button for it. One click starts the session with the lead locked.

**Why this priority**: it is the whole feature.

**Independent Test**: a song made from the plan in the panel, its lead locked; start from a brief; then use the button.

**Acceptance Scenarios**:

1. **Given** a song with a lock and its plan in the plan panel, **When** a start from a brief is refused for the lock, **Then** the message names the
   lock and the plan by its title, and a button with that title is shown.
2. **Given** scenario 1, **When** the person does nothing, **Then** no session has started, nobody was asked for consent, nothing was sent, and the
   song, the plan text, the brief and a session that was listed before are as they were.
3. **Given** scenario 1, **When** the person uses the button, **Then** a session over that plan starts with every lock of the song, after the usual
   question for consent when an AI is to be used.

---

### User Story 2 - No promise without a plan (Priority: P1)

The person has imported a song from a MIDI file and locked a track. There is no plan of it. The refusal is the one of today.

**Why this priority**: an offer that leads to a second refusal, or to a session over another song's plan, is worse than none.

**Independent Test**: the same start with an empty plan panel, with a text that is no plan, with the plan of another song, and with a plan that
the lock refuses.

**Acceptance Scenarios**:

1. **Given** no plan of the open song, **When** a start from a brief is refused for a lock, **Then** the message is word for word the one of MG-3947
   and no button is shown.
2. **Given** an offer, **When** the song changes, another song is shown, or a session starts, **Then** the button is gone.
3. **Given** an offer, **When** the plan text was changed since and the person uses the button, **Then** nothing starts, and the message says that
   the plan has changed.

### Edge Cases

- The plan has no title: the offer calls it "untitled".
- The title is very long, or has characters with a meaning on a button such as "&": it is shown as text, cut after 40 characters with "...".
- The start from the brief fails for a reason that is not a lock: no offer.
- The stored region locks of the song cannot be read: no plan can keep them, so no offer.
- A track was added to the song by hand after the plan: the track names differ, so no offer. The session would lose that track.
- A saved session with open changes is listed: the button asks before it is replaced, as every start does.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a start from a brief is refused because of a lock, and the open song has a plan by the first answer above, the message MUST name
  that plan by its title, and a button with that title MUST be shown.
- **FR-002**: Showing the offer MUST NOT start a session, ask for consent, send anything, or change the song, the plan text, the brief or a listed
  session.
- **FR-003**: The button MUST start a session over the offered plan by the same way, checks and questions as a start from the plan panel.
- **FR-004**: Without such a plan the message MUST be word for word that of MG-3947, without a button.
- **FR-005**: The offer MUST end when the song changes, another song is shown, a start is tried again or a session starts. When the plan text is
  another one by then, the button MUST start nothing and say so. A message on the screen MUST NOT name a button that is gone.
- **FR-006**: The button MUST work by keyboard, have a spoken name with the title, and be found from the message, which names it.
- **FR-007**: The rules MUST be the same in a classic song and in a song folder.

### Key Entities

- **Offer**: the title and the text of the plan that the refusal names.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: From a refusal with an offer it takes 1 action to a running session (plus the question for consent when an AI is used), and 100 % of
  the locks are kept.
- **SC-002**: With an offer on the screen and no action, 0 requests are sent, 0 questions are asked and the song is byte for byte the same.
- **SC-003**: In 4 of 4 cases without a usable plan (none, no plan text, another song's plan, a plan that the lock refuses) there is no button and
  the text is that of MG-3947.
- **SC-004**: When the offer is left out, the test of SC-001 fails.

## Assumptions

- A song keeps no plan of its own; the text of the plan panel, which a song folder stores as a draft, is the only one there is.
- The session page and the plan panel belong to the same window, so the plan is known where the refusal is made.
- The lead accepted on 2026-12-22 that a brief session over a locked track refuses.

## Out of Scope

- The planning request of the AI song page (MG-4043), which has a message of its own.
- Making a plan from a song that has none.
