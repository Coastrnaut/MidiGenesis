# Feature Specification: Looking for a local model obeys Offline (MG-5361)

**Feature Branch**: `feat/mg-5361-local-detect-offline`
**Created**: 2026-12-30
**Status**: Draft
**Input**: Ledger MG-5361: "Look for a local model asks 127.0.0.1 while Offline, also when AI settings opens (older; MG-589 allows loopback
detection)". AC-1: "while Offline the page makes no connection, not even to this computer, and says why; Online and Local only unchanged".

Context: the AI settings page looks for a model server on this computer, once when the page is first shown and each time the person presses
**Detect** (MG-589). That look has its own fixed rule and never reads the person's network mode. So it contacts the server on this computer
also after the person has chosen Offline. Other requests, such as Retry of the local connection (MG-2335), are refused then.

## Clarifications

### Session 2026-12-30

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: MG-4227 decided that looking for a model on this computer may go on in Offline, and MG-4438 put that into the tooltip. Which holds? → A: the
  ledger's MG-5361 is newer and changes it for the AI settings page. Those two folders aren't edited. The tooltip and the guide must follow.
- Q: Does "no network mode was ever chosen" count as Offline here? → A: no. A first look before any choice is what MG-589 gives a new user, and the
  studio calls this state "no network mode was chosen yet", not Offline. The Claude key check of MG-4227 makes the same difference.
- Q: Does the page look again by itself once Offline is left? → A: no. The page says that Detect does it.
- Q: What about Connect AI and Compose with AI? → A: unchanged. They ask first, and the answer covers that one look (MG-2576).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Offline means no connection at all (Priority: P1)

A person has chosen Offline. They open the AI settings or press Detect. Nothing is contacted, not even this computer, and the page says that
Offline is the reason and what to do.

**Why this priority**: Offline is a promise about connections, and here it was not kept.

**Independent Test**: choose Offline, open the AI settings, press Detect, and count the connections at a stand-in server.

**Acceptance Scenarios**:

1. **Given** Offline is chosen, **When** the AI settings page opens, **Then** no connection is made and the page names Offline as the reason.
2. **Given** Offline is chosen, **When** the person presses Detect, **Then** the same holds.
3. **Given** a look found a server that needs its key, and Offline is chosen after that, **When** the person picks that server, **Then** no
   connection is made and the key isn't read.
4. **Given** a look is running, **When** the person chooses Offline, **Then** no further request is made and the page says that the look was
   stopped.

### User Story 2 - The other modes stay as they are (Priority: P1)

**Independent Test**: the same steps with Local only and with online mode.

**Acceptance Scenarios**:

1. **Given** Local only or online mode is chosen, **When** the page opens or the person presses Detect, **Then** the look runs as before.
2. **Given** the look was refused in Offline, **When** the person chooses Local only and presses Detect, **Then** the look runs.

### Edge Cases

- No network mode was ever chosen: the look runs as before (see Clarifications).
- The stored mode is lost or damaged: it counts as Offline, as everywhere else (MG-4379), and the page says so.
- The mode was changed in another window or program: the mode that is stored at the moment of the look counts.
- "Ask before contacting model servers on this computer" is on and Offline is chosen: the page names Offline.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While the person's chosen network mode is Offline, a look for a local model from the AI settings page MUST make no connection,
  whether it starts because the page opens, by Detect, or by picking a server that needs its key.
- **FR-002**: The mode MUST be read when the look starts and before every request of it, so that choosing Offline stops a running look.
- **FR-003**: The page MUST name Offline as the reason; for a refused look it MUST also say how to go on. A look that was stopped after a request
  MUST NOT claim that nothing was contacted.
- **FR-004**: A stored key of a local server MUST NOT be read for a refused look.
- **FR-005**: With Local only, with online mode, and with no mode chosen, the look MUST stay as it was: the same addresses, order and results.
- **FR-006**: A network mode that is lost or can't be read MUST count as Offline.
- **FR-007**: The tooltip of the Offline choice MUST NOT promise any more that a model on this computer can be found by looking for it; it MUST name
  the two ways that still can, after the person allows it. The guide must say the same.
- **FR-008**: Tests MUST use stand-in servers only: no live model, no key store.

### Key Entities

- **Look**: one search for a model server on this computer: up to three requests for each port.
- **Network mode**: the person's stored choice: Offline, Local only, or online; or none yet.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In Offline, opening the page and pressing Detect make 0 connections to a stand-in server that is ready to answer.
- **SC-002**: When Offline is chosen after the first request of a look, that look makes 0 further requests.
- **SC-003**: In Local only and in online mode a look makes the same requests as before, and the existing tests of the look pass unchanged.
- **SC-004**: In Offline, picking a server that needs its key reads 0 keys.

## Assumptions

- The start screen's "Compose with AI" and Connect AI are out of scope: there the person is asked first whether this computer may be searched,
  and answers for that one look (MG-2576).
- No request is repeated by itself after the mode changes; the person presses Detect.
- The sentences for the person are new words and wait for the owner's yes.
