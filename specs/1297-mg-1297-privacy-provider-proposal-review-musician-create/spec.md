# Feature Specification: Revise a failed proposal from history without sending anything

**Feature Branch**: `feat/g002-privacy` (group branch; spec folder `1297-mg-1297-privacy-provider-proposal-review-musician-create`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-1297 Privacy/provider: proposal review, musician: create. Open failed proposal from
history, revise, check original revision unchanged and zero added dispatches with independent request counter. Plant
reuse wiring that dispatches."

## Context

A musician's revision request (MG-505) that went to a provider can end as failed (the provider call failed) or refused
(the reply broke the region or a lock). Today the only way forward is a new request typed from scratch. The musician
wants to open the failed request from the history, change the words and keep everything else (the candidate, the
region, the provider profile, what was included). Creating that revision is an edit of the musician's own request, not a
send: it must record nothing as dispatched, contact no provider and leave the failed request and the song exactly as
they were. Sending the revised request later goes through the ordinary consent-gated dispatch.

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: documented defaults, no owner questions).

- Q: Is the revised request saved through the same path as any new request? → A: Yes: the words are first stored as a
  correction request (MG-456) and then the revision request record, exactly as for a request typed from scratch; only
  the optional link to the revised request is added.
- Q: What is the independent request counter? → A: Two counts outside the feature's own view: the dispatch records
  counted directly in the workspace event log, and the calls received by a counting scripted mock provider owned by the
  check (a mock never counts as a real model).
- Q: Is the saved payload hash of the new request recomputed? → A: Yes, from the new text and the candidate's current
  annotation and choices (the MG-505 preview), so a later dispatch checks the new request's own payload.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Revise a failed request from history (Priority: P1)

The musician lists the revision requests of a task, opens one whose state is failed or refused, edits its text and
saves. A new request appears in the history, saved but not sent, linked to the one it revises.

**Why this priority**: it is the capability itself.

**Independent Test**: in a memory workspace, a provider revision request is dispatched to a scripted mock and its
outcome recorded as failed; the musician revises it with new text.

**Acceptance Scenarios**:

1. **Given** a failed provider request in the history, **When** the musician revises it with new text, **Then** a new
   request is saved with the new text, the same candidate, region, tracks, chosen notes, provider profile, model label
   and inclusions, state "saved", 0 dispatches, and a link naming the failed request.
2. **Given** the revision, **Then** the failed request reads back exactly as before (text, state, code, dispatch count,
   payload hash), the candidate and the song's branch heads are unchanged, and no song version is added.
3. **Given** the revision, **Then** an independent counter shows zero added dispatch records and zero provider calls.
4. **Given** a refused offline request, **When** it is revised, **Then** the new request keeps the offline edit and is
   saved, not applied.

### User Story 2 - A revise path that sends is caught (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a planted revise path that reuses the dispatch wiring (saves the revision and then opens a dispatch and
   calls the provider), **When** the independent counter is read, **Then** it shows one added dispatch and one provider
   call, and the check fails.

### Edge Cases

- A request that is saved, uncertain (dispatched with no outcome) or stored cannot be revised: refused with a code
  naming its state; nothing is written.
- An uncertain request may already have been charged; it is never revised (which would invite a second send). The
  person first resolves it through the MG-505 dispatch with the charge acknowledgement.
- The revised text follows the request text rules (1..2000 bytes, no key-like text); a refusal writes nothing.
- An unknown request id is refused; nothing is written.
- Only the person may revise; an agent caller is refused.
- A read-only workspace refuses; nothing is written.
- Revising the same failed request twice makes two separate new requests, each linked to it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to revise a revision request whose state is failed or refused, giving new text.
- **FR-002**: The revision MUST be saved as a new request that copies every saved field of the original except the
  text and records which request it revises; it is saved, never applied or sent.
- **FR-003**: Revising MUST NOT change the original request's records, the candidate, any branch head or the song.
- **FR-004**: Revising MUST add no dispatch record, start no provider call and reserve no budget; sending the new
  request later needs the ordinary consent-gated dispatch.
- **FR-005**: Requests in any other state MUST be refused (`orch.revision.not_failed`), as must unknown ids, agent
  callers, read-only workspaces and invalid text, with nothing written.
- **FR-006**: The history listing MUST show the link from the new request to the request it revises; older records
  without a link read as before.

### Key Entities

- **Revision request** (MG-505): gains an optional "revises" link to an earlier request of the same task.

## Success Criteria *(mandatory)*

- **SC-001**: After revising a failed request, 0 dispatches and 0 provider calls are added, counted by a counter
  independent of the feature's own view.
- **SC-002**: The original request, the candidate and every branch head are byte-identical before and after.
- **SC-003**: The planted dispatching revise path is detected (1 added dispatch, 1 provider call).

## Assumptions

- "Failed proposal" means a revision request whose recorded outcome is failed or refused (MG-505 states).
- "Original revision unchanged" covers the original request's records and the song's branch heads; the workspace event
  log only grows by the new request's records.
- The text is the one field the musician edits in this item; region or profile changes are a new request (MG-505).
- No carried rows are merged into this item.
