# Feature Specification: Consent records the rights confirmation for imported material (MG-2530)

**Feature Branch**: `feat/r7-g003-privacy`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2530 (R8-257), extends the passed MG-486 consent gate. Part 1: AC-1 ("Consent records that the person
confirmed rights to send imported or third-party tracks").

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing rule, not owner approvals.

- Q: Does a grant with the rights statement also cover the person's own material? → A: Yes; it is a superset of a plain grant for the same destination, provider and model.
- Q: When the person later grants the same destination without a rights confirmation, does the earlier statement survive? → A: No (fail closed): a new grant replaces the stored grant whole, so a plain grant drops the statement.
- Q: How is a refused imported request reported? → A: As consent required (failure kind unchanged) with its own code `consent.rights_required` and a message saying the person has not confirmed they may send the imported material; nothing was sent.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A consent grant says the person confirmed rights for imported material (Priority: P1)

A person imported a MIDI file (or a song text) and asks Claude to work on it. Before anything leaves the computer they
allow network use for that destination and model and confirm that they may send the imported material. The consent
record they leave behind says so: it carries the rights statement they confirmed (`send-rights-v1`), next to the
destination, provider and model it already names. A grant given without that confirmation stays exactly as it is
today, byte for byte.

**Why this priority**: AC-1; the consent record is the place the person and an auditor look to see what was allowed.

**Independent Test**: Record a grant with the rights statement and one without; read the store back and compare the
file of the plain grant with one written before this feature.

**Acceptance Scenarios**:

1. **Given** a request carrying imported material and the person's rights confirmation, **When** a persistent grant is
   recorded, **Then** the stored grant names the rights statement `send-rights-v1` and reading it back returns it.
2. **Given** the same request with a session grant, **When** it is granted, **Then** the session grant (memory only)
   carries the confirmation and nothing is written to the store.
3. **Given** a grant recorded without a rights confirmation, **When** the store file is written, **Then** it is
   byte-identical to the file this build's predecessor writes for the same grant.

---

### User Story 2 - The consent gate does not let a plain grant cover imported material (Priority: P1)

The person allowed Claude once, for their own songs, without any rights confirmation. Later they import a file and
compose with it. The consent gate does not treat the old grant as covering the imported material: the request is
refused as needing consent, and the destination receives nothing. Their own songs keep working under the old grant.

**Why this priority**: AC-1 is only meaningful if a grant without the confirmation cannot send imported material.

**Independent Test**: With a loopback fake server counting requests, send a request carrying imported material under a
plain grant (0 requests, consent required), under a grant with the confirmation (1 request), and own material under the
plain grant (1 request).

**Acceptance Scenarios**:

1. **Given** a plain grant (no rights statement), **When** a request carrying imported material is sent through the
   consent gate, **Then** it is refused as consent required and the destination receives 0 requests.
2. **Given** a grant with the rights statement, **When** the same request is sent, **Then** it reaches the destination.
3. **Given** a plain grant, **When** a request carrying the person's own material is sent, **Then** it reaches the
   destination as before (MG-486 unchanged).
4. **Given** the planted MG-486 rule (a plain grant covers imported material), **When** the check runs, **Then** it
   fails.

### Edge Cases

- A grant carrying an unknown or older rights statement does not cover imported material (fail closed).
- Revoking a grant removes the rights confirmation with it; a later grant without confirmation does not bring it back, and replaces a confirmed grant whole.
- A damaged store is still no consent (MG-896 unchanged).
- Mock and offline providers need no consent and are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A provider consent grant MUST be able to carry the rights statement the person confirmed; the stored grant
  names it as `rights` only when set.
- **FR-002**: A grant without a rights statement MUST be stored byte-identically to the predecessor's format.
- **FR-003**: A consent request MUST name whether it carries imported material (its origin, e.g. `smf-import`,
  `song-text-import`) and whether the person confirmed rights for it.
- **FR-004**: Granting a request that carries imported material with the person's confirmation MUST record the
  statement with the grant (persistent: in the store; session: in memory).
- **FR-005**: For a request carrying imported material, a grant without the current rights statement MUST count as no
  consent: refused as consent required with code `consent.rights_required`, 0 requests to the destination.
- **FR-006**: A request carrying the person's own material MUST be covered by a plain grant as before.
- **FR-007**: The record MUST hold no notes, no prompt text, no file paths and no credentials.
- **FR-008**: Every test MUST use fake transports only: zero outbound connections, no provider call, no spend.

## Success Criteria *(mandatory)*

- **SC-001**: A grant recorded with the confirmation reads back with statement `send-rights-v1` (1 of 1).
- **SC-002**: A plain grant's store file is byte-identical to the predecessor's (1 of 1).
- **SC-003**: Imported material under a plain grant: 0 requests reach the destination; under a confirmed grant: 1; own
  material under a plain grant: 1.
- **SC-004**: The planted MG-486 rule fails the check (1 of 1).

## Key Entities

- **Provider consent grant**: provider, destination, model, consent text version, actor, time, source; new optional
  rights statement.
- **Consent request**: what the person is asked to allow; new: the imported-material origin and the rights confirmation.

## Assumptions

- The rights statement is the one MG-3449 asks for per request (`send-rights-v1`); MG-3449's own record lines are
  unchanged.
- Out of scope (proposed split part): AC-2 offline continuation after a decline, AC-3 reopening a project with queued
  background tasks after a revocation (shown waiting, none started), AC-4 every grant path and byte identity, and a
  confirmation control in the consent dialog. Until that dialog control exists, a request carrying imported material
  without a confirmation is refused, which is the safe direction.
- Callers that know the song's provenance (`source` metadata) set the imported origin; this part adds the field and
  the rule.
