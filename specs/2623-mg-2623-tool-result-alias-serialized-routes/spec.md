# Feature Specification: Withheld track names in the serialized next request on every route

**Feature Branch**: `feat/g-privacy`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2623, a rule-8 addition to the passed MG-660 (tool-result redaction and loopback-bind check); source
R8-350. Ledger AC-1: "Inspect serialized next request and role aliases; textual redaction alone cannot prove notes
scope across all routes" (residual after MG-660; the source finding: the song summary and song notes tools returned raw
track names toward the provider). AC-2 (allowlist bypass through an allowed host), AC-3 (cumulative input bound before
each send and the per-model truncation denominator) and AC-4 (separate input redaction, bind check and actual egress
count on all supported routes) are proposed as a split under cycle-time rule 7; they are not delivered by this id.

## Clarifications

### Session 2026-12-20

- Q: Which layers sit between the tool loop and the route in the check: the full studio provider chain or the two privacy layers only? → A: The song-scoped layer and the privacy layer, in the order the studio chain uses (song-scoped outside, privacy inside); the rest of the chain does not rewrite text (FR-001).
- Q: Is a name matched case-insensitively in the bytes? → A: Yes; the search lower-cases the bytes and looks for the distinctive part of each name ("alexandra", "marta"), so a changed case still counts as a leak (SC-001).
- Q: Must the bytes be valid to send, or only searchable? → A: Valid: each body must parse as JSON, so a broken body cannot pass by hiding text (SC-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The bytes that would leave name no withheld track (Priority: P1)

A person keeps track names private (the default). An AI role reads the song with the song summary tool and the song
notes tool, whose real answers name the person's tracks. The next request is built for each route that carries tool
answers to a model (the Claude Messages route and the local model route). In the exact bytes each route would send, no
withheld track name appears anywhere (system text, turns, tool calls, tool answers), and each withheld track appears by
its role alias ("lead 1", "bass 1"). Track names that are plain role words stay as they are.

**Why this priority**: MG-660 checked the request object after the privacy layer; a route's own serialization could
add text the layer never saw. Only the bytes prove what leaves.

**Independent Test**: run the two real song tools in the tool loop with a scripted model, behind the song-scoped and
privacy layers, capture the next request, serialize it with each route's own body builder, and search the bytes.

**Acceptance Scenarios**:

1. **Given** a song with tracks "Alexandra Hook" (lead) and "Marta's Groove" (drums) and the role word "Bass" (bass),
   **When** a scripted model calls song summary and then song notes for "Alexandra Hook" and the tool loop sends the next
   request, **Then** the Claude Messages body and the local model body contain neither "Alexandra" nor "Marta", and
   contain "lead 1" and "drums 1".
2. **Given** the same run, **When** the bodies are read, **Then** each carries both tool answers (the summary's track
   list and the notes' pitches), so the check is not passing on an empty request.
3. **Given** the same tool answers, **When** the person has chosen to share track names, **Then** the bodies carry the
   real names (negative control proving the check can see them).
4. **Given** a request with tool answers, **When** it is sent on the Claude Code program route, **Then** that route
   refuses it before anything starts (it carries no tool turns).

### Edge Cases

- A name that is also a role word ("Bass") is not a private name and stays.
- A name with an apostrophe or other punctuation is still withheld in the bytes.
- The model's tool call names a track by its alias: the tool is run with the real name and the answer is aliased again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With track names withheld, the serialized next request on every route that carries tool answers MUST NOT
  contain any withheld track name, in any part.
- **FR-002**: Each withheld track MUST appear in those bytes by its role alias wherever the tool answers named it.
- **FR-003**: The check MUST use the real song summary and song notes tools on a real song, not planted tool text.
- **FR-004**: The check MUST include a negative control (names shared) showing the bytes would contain the names.
- **FR-005**: The Claude Code program route MUST refuse a request carrying tool turns before starting anything
  (unchanged behaviour, recorded as the reason that route needs no byte check).
- **FR-006**: If any route leaks a withheld name, the privacy layer or the route MUST be fixed so FR-001 holds.

### Key Entities

- **Serialized next request**: the exact body a route would hand to its transport for the request after tool answers.
- **Role alias**: "<role> <n>" naming a withheld track.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 occurrences (case-insensitive) of each withheld name in both route bodies, both bodies valid JSON, and
  at least 1 occurrence of each alias; checked by `backlog.r8_350.ac01`.
- **SC-002**: With names shared, both bodies contain each name at least once (the check would catch a leak).
- **SC-003**: The existing privacy and MG-660 checks stay green.

## Assumptions

- Proposed split (cycle-time rule 7): AC-2 (host allowlist bypass through an allowed host, with the CSP study),
  AC-3 (cumulative input bound before each send and the per-model truncation denominator) and AC-4 (separate counts for
  input redaction, the bind check and actual egress on every route) each need their own design and tests; with AC-1
  they exceed 3 hours. Proposed as new ids extending MG-660 (lead to allocate).
- The scripted model and loopback-free body builders are used; no provider is contacted and no request is sent.
