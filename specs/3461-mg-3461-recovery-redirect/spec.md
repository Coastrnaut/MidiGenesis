# Feature Specification: Recovery text for a refused redirect (MG-3461)

**Feature Branch**: `feat/mg-3437-3462-cli-messages`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-3461: "src/qt/llm.cpp raises net.redirect, but src/shell/recovery.cpp has no entry for it, so the
person gets the general text." AC-1: the recovery table has an entry for net.redirect that says the address tried to send
the request elsewhere, that the request did not follow, and what to do (check the endpoint address); it does not show the
key or the payload. AC-2: a check lists every net.* code raised in src/qt and fails when one has no recovery entry [fail:
planted code net.planted without an entry].

## Clarifications

### Session 2026-12-18

- Q: Should the check cover only `net.redirect` or every network refusal code of the network layer? → A: Every code except `net.ok_*` (the ledger's AC-2 wording); entries are added for all 18 so the check passes today (autonomous default).
- Q: Should a network message name the endpoint host to help the person? → A: No; fixed text only, so no address, key or payload can leak (conservative security default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A refused redirect explains itself (Priority: P1)

A person has set a model endpoint (Claude or a compatible local server). The endpoint answers with a redirect to another
address. The studio refuses to follow it, as the offline-default rules require. Today the person sees "The action did not
finish." Instead they see why it stopped and what to do.

**Why this priority**: it is the ledger row's core; without it the refusal looks like a random failure.

**Independent Test**: ask the recovery catalogue for the message of the redirect refusal and read the two sentences.

**Acceptance Scenarios**:

1. **Given** the redirect refusal code, **When** the recovery message is asked for, **Then** the cause says the address
   tried to send the request to another address and the request did not follow it, and the action says to check the
   endpoint address in the AI settings.
2. **Given** the same message, **When** it is read, **Then** it holds no key, no request content and no address (it is
   fixed text, with no facts inserted).

---

### User Story 2 - No network refusal falls back to the general text (Priority: P2)

A maintainer adds a new network refusal code to the network layer. A check fails until the code has a recovery entry, so
no network refusal reaches the person as the general text.

**Why this priority**: keeps AC-1 true for every future code.

**Independent Test**: run the check on the real sources (passes) and on the sources plus a planted file that raises
`net.planted` (fails, naming `net.planted`).

**Acceptance Scenarios**:

1. **Given** the network layer's sources, **When** the check runs, **Then** it lists every network refusal code they
   raise and passes because each has an entry.
2. **Given** a planted source that raises `net.planted`, **When** the check runs over it too, **Then** it fails and names
   `net.planted`.

### Edge Cases

- Codes that mean "allowed" (`net.ok_*`) are decisions, not refusals; they never reach the person and need no entry.
- A code that appears more than once is listed once.
- Every new entry follows the catalogue's existing sentence rules (one sentence each, at most 160 characters, no path
  separator, no code-like token).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The recovery catalogue MUST have an entry for `net.redirect` whose cause says the address tried to send the
  request to another address and the request did not follow it, and whose action says to check the endpoint address.
- **FR-002**: The catalogue MUST have an entry for every other network refusal code raised by the network layer
  (`src/qt`), each with a plain cause and action.
- **FR-003**: No network entry inserts facts: the text holds no key, payload, address or host name.
- **FR-004**: A check MUST collect every quoted `net.<name>` code in the network layer's sources, except `net.ok_*`, and
  fail, naming the code, when one has no catalogue entry.
- **FR-005**: The check MUST have a planted case: an extra source raising `net.planted` makes it fail with that name.
- **FR-006**: Messages of the codes that already had entries are unchanged, and the network layer's behaviour is unchanged: a
  redirect is still refused and never followed; only the text the person reads changes.

### Key Entities

- **Recovery entry**: a code with one cause sentence, one action sentence and a focus.
- **Network refusal code**: a `net.<name>` string the network layer returns when it refuses or fails a request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the network refusal codes raised by the network layer (18 today) have a non-general message.
- **SC-002**: The planted code `net.planted` makes the check fail in 1 of 1 runs; the real sources pass.
- **SC-003**: 0 messages contain a key, payload or address (all network messages are fixed text).

## Assumptions

- "Raised in src/qt" means a quoted `net.<name>` literal in `src/qt` sources; `net.ok_*` are allow decisions.
- The network entries focus the brief field like other non-export codes (the catalogue has no settings focus); the
  studio's provider status shows the text.
- The existing recovery test's code count changes from 28 to 46; that is a test expectation, not a product number.
- No score, metric or chart number changes.
