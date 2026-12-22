# Feature Specification: The run record names the local model instance that received the brief (extends MG-589)

**Feature Branch**: `feat/r7-g006-privacy` (spec folder `specs/2579-mg-2579-extends-mg-589-local-model-auto-detect-privacy-provider-cons`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2579 (extends passed MG-589 Local model auto-detect; rule-8, source R8-306). AC-1:
identifying which local model instance receives the brief (residual after MG-589); drafted: show local model instance
receiving brief @ run-record (backlog.r8_306.ac01); record returned model id request @ run-record (backlog.r8_306.ac02)."
Started under owner decisions 311 and 323 (group R7-G006).

## Clarifications

### Session 2026-12-22

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: Is the named server the one the person chose (the profile's address) or one learned from the connection? → A: The
  profile's canonical origin, the address the person accepted; MidiGenesis cannot verify which program answers on it
  (as the privacy notice says), and nothing extra is asked of the server.
- Q: Is the server also named for Claude and approved remote profiles? → A: Yes, for every record whose profile was
  found (for example "https://api.anthropic.com"); the rule is the same for every kind, and offline routes name none.

## Context

MG-589 detects a running LM Studio on this computer and offers its loaded model; once accepted, the model becomes a
provider profile (server address plus the loaded instance id) and role requests are routed to it. Each routed request
leaves a run record: role, task, profile id, provider kind, the requested model and the model the answer reported. The
record does not name the server that received the request, so two local servers on different ports serving the same
instance id leave identical records, and a reader cannot tell which instance got the brief.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The record names the instance that received the brief (Priority: P1)

A musician accepted the detected local model (LM Studio on 127.0.0.1:1234, loaded instance "qwen/qwen3.8-27b:2"). A role
request is sent. The run record names the receiving server ("http://127.0.0.1:1234") and the instance id that was
requested, so the instance can be identified afterwards.

**Why this priority**: AC-1, the residual after MG-589.

**Independent Test**: route one request through a scripted local provider (no network) for a profile at
http://127.0.0.1:1234/v1 and check the record and its saved form name that server and the instance id; a second
profile on port 1235 with the same instance id leaves a record with a different server.

**Acceptance Scenarios**:

1. **Given** a local profile at http://127.0.0.1:1234/v1 with the instance id, **When** a request is routed, **Then** the
   record names "http://127.0.0.1:1234" and the instance id, in memory and in its saved form.
2. **Given** two local profiles on ports 1234 and 1235 with the same instance id, **When** one request is routed to each,
   **Then** the two records differ in the named server.
3. **Given** the record form of the passed MG-589 state (no server named), **When** the same check runs, **Then** it fails
   (planted fault).

---

### User Story 2 - The record keeps the model id the answer returned (Priority: P1)

The answer of a local server reports the model that served it, which may differ from the requested instance id (for
example the plain key "qwen/qwen3.8-27b" for the instance "qwen/qwen3.8-27b:2"). The run record keeps that returned id as
reported, separate from the requested one; when the answer names no model, the returned id stays empty.

**Independent Test**: one scripted answer reporting a different id, one reporting none; check the record's returned id is
the reported one and empty respectively, and never a copy of the requested id.

**Acceptance Scenarios**:

1. **Given** an answer reporting "qwen/qwen3.8-27b" for a request to "qwen/qwen3.8-27b:2", **When** recorded, **Then** the
   returned id is "qwen/qwen3.8-27b" and the requested id is "qwen/qwen3.8-27b:2".
2. **Given** an answer naming no model, **When** recorded, **Then** the returned id is empty.
3. **Given** a planted record that copies the requested id into the returned id, **When** the check runs, **Then** it fails.

### Edge Cases

- A request refused before sending (offline route, missing or unavailable profile, no provider): the server is named only
  when a profile was found; nothing was sent, so the returned id is empty.
- Offline routes name no server.
- The server text holds only the canonical origin (scheme, host, port): no path, user name, token or key.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every routed run record whose profile was found MUST name the receiving server as the profile's canonical
  origin (for example "http://127.0.0.1:1234"), beside the requested instance id, for every provider kind; it is the
  address the person accepted, not one learned from the connection.
- **FR-002**: The saved form of the record MUST carry the server under the key `origin`; all existing keys keep their names
  and values.
- **FR-003**: The record MUST keep the returned model id exactly as the answer reported it, and empty when the answer named
  none; it MUST NOT be filled from the requested id.
- **FR-004**: The record MUST hold no secret: the origin carries no path, user information, query or key.
- **FR-005**: The feature MUST make no network connection: tests use scripted providers only, and nothing contacts a real
  local server.
- **FR-006**: CTest `backlog.r8_306.ac01` MUST check FR-001, FR-002 and FR-004 (two ports) and catch a planted record without
  a server; `backlog.r8_306.ac02` MUST check FR-003 and catch a planted copy of the requested id.

### Key Entities

- **Run record (routed dispatch record)**: one per routed request: role, task, source, profile id, kind, server origin
  (new), requested model, returned model, provider name, mock, sent, ok, failure.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 local servers on different ports with the same instance id are told apart by their records.
- **SC-002**: Returned ids: 1 of 1 differing id kept as reported, 1 of 1 missing id left empty.
- **SC-003**: Both planted faults caught (2 of 2); zero outbound connections.

## Scope notes

- Ledger AC-2 (an unloaded entry is never advertised with its full capacity) is already proven by the passed MG-589
  detection checks (an unloaded model is not offered; a list without loaded state reports the context as unknown); this
  feature cites them and adds nothing there.
- Ledger AC-3 (LM Studio preset, context fit, toggles, reasoning tokens, bearer token storage) is outside MG-589 and is
  allocated elsewhere (review R-IDEA-6260); not built here.

## Assumptions

- "Run record" is the routed dispatch record written for each routed role request, the path by which an accepted
  detected local model receives a brief.
- The loaded instance id is the profile's model id (MG-589 uses the v1 loaded instance id for chat requests).
