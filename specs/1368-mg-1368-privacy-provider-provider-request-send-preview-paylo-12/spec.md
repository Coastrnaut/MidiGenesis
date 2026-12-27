# Feature Specification: Cache the stable song context, never the changing tail (MG-1368, CAP-0082)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1368. AC-1, "mark stable song context prompt caching": cache markers are sent and the cache settings are recorded. The fail mode is a cache marker placed on the changing tail of the prompt. Test `backlog.cap_0082.ac01_mark_stable_song_context_prompt_cach`. The full review says "retain; relate 0044" (MG-1330).

## What already exists on main

- MG-1330 (passed) adds the person's prompt caching setting, which is off by default. With it on, every Claude request marks two things as cache breakpoints: the system text and the last tool. The setting is part of the request hash (only when on), and the usage counts cache writes and reads.
- The song context and the person's request travel in the first user turn. During a tool conversation, the model's answers and the tool results are added after it. Those added turns are the part that changes from call to call. Nothing in that first turn is marked today, so the song context is re-read in full on every call of a tool conversation.
- The audit record has no field that says which parts of a call were marked.

## Clarifications

### Session 2026-12-22

- Q: Who decides which turn is the stable song context outside the tool loop? → A: the request builder, by declaring it; builders that declare nothing keep MG-1330's marking. Only the tool loop declares it in this feature.
- Q: Does the factory batch route (MG-1330 batch) mark the song-context turn too? → A: yes when it sends tool conversations through the same request body; single-turn batch requests already have their one turn as the whole stable prompt and are marked by FR-001 only when declared.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song context is cached across a tool conversation (Priority: P1)

A person has prompt caching on. A role works on the song in a tool conversation of several calls. In every call, the turn holding the song context is marked as a cache breakpoint, together with the system text and the tools (MG-1330). The turns added during the conversation are never marked.

**Independent Test**: a scripted tool conversation of 3 calls runs with caching on, and the request bodies sent are captured on a loopback stand-in or by the body builder. In every body, exactly the system block, the last tool and the last block of the song-context turn carry the marker. No later turn carries one.

**Acceptance Scenarios**:

1. **Given** caching on and a 3-call tool conversation, **When** the bodies are built, **Then** each carries the 3 markers (system, last tool, song-context turn) and 0 markers on the added turns.
2. **Given** caching off, **When** the same conversation runs, **Then** the bodies match the bytes they have today, with no marker.
3. **Given** the planted fault (the marker put on the last turn), **When** the test runs, **Then** it fails and names the turn that carries the marker.

---

### User Story 2 - Each call says what was marked (Priority: P1)

For each call made with caching on, the audit record states the cache settings: caching on, the kind of cache ("ephemeral", which the provider keeps for about 5 minutes), and the list of marked places (system, tools, turn n). A call made with caching off has no such field, as today.

**Independent Test**: from the run above, the audit has one record per call. Each has `cache` with `prefix: true`, `kind: "ephemeral"` and `marked: ["system","tools","turn:0"]`. A run with caching off has no `cache` field. An audit stored before this feature reads unchanged.

**Acceptance Scenarios**:

1. **Given** caching on, **When** a call is recorded, **Then** its record names the marked places.
2. **Given** an old audit, **When** it is read, **Then** it reads as before. The field is optional.

### Edge Cases

- A single call with only one user turn: that turn is the song context and the whole prompt is stable, so it is marked. It is not a changing tail, because nothing has been added after it.
- A request whose builder declares no song-context turn is marked as MG-1330 marks it (system and tools only).
- The provider accepts at most 4 breakpoints. This feature uses at most 3.
- The local route sends no cache marker (MG-1330). It also records no `cache` field, because nothing was marked there.
- A replayed tool conversation (journal) sends nothing, and its stored records are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With caching on, a request whose builder declares its stable song-context turn MUST mark that turn's last block as a cache breakpoint, in addition to the system text and the last tool.
- **FR-002**: No turn after the declared song-context turn may carry a marker.
- **FR-003**: The tool loop MUST declare as the song-context turn the last turn it was given, before the conversation added anything, unless the caller already declared one (the caller's choice is kept). The loop does so only when its caller asks for it; no product caller asks until the owner has agreed the sentence that says the song context is kept too (2026-12-25).
- **FR-004**: With caching on, each audit record MUST carry `cache` {prefix, kind, marked}. With caching off, the field is absent and the request bytes and hashes are unchanged.
- **FR-005**: Stored audits, journals and request hashes of runs with caching off MUST be unchanged. The declared turn counts in the request hash only when caching is on.
- **FR-006**: Tests use scripted providers and a loopback stand-in only, never a real provider, and spend 0 USD.

### Key Entities

- **Cache settings of a call**: prefix (true), kind ("ephemeral"), marked (an ordered list drawn from system, tools and turn:n).

## Success Criteria *(mandatory)*

- **SC-001**: 3 of 3 calls carry exactly 3 markers, with 0 on the added turns.
- **SC-002**: 3 of 3 audit records with caching on name the marked places. 0 records with caching off carry the field.
- **SC-003**: The planted tail marker is caught, 1 of 1.

## Assumptions

- About 1.5 hours, so no split.
- No GUI change: the setting is MG-1330's.
- No metric rows are added.
