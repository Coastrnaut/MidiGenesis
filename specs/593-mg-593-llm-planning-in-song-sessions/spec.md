# Feature Specification: LLM planning in song sessions

**Feature Branch**: `593-mg-593-llm-planning-in-song-sessions`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-593 LLM planning in song sessions: The song-session planner asks the connected model for the MGL plan, validates and repairs it, and starts tasks from the approved plan. Acceptance: Plan provenance recorded; invalid plans refused with reasons; offline engine used only on visible fallback. Preserve existing functionality and approved Round 3 decisions."

**Sequencing note**: the plan lists MG-592 (AI song creation flow) before MG-593, with MG-593 depending on MG-592. MG-593 is the planning engine MG-592 needs, so it is built first (lead instruction 2026-12-01; recorded divergence, no dependency change). MG-585..MG-591 (policy, start screen, Claude connect, local detect, status and fallback, keys) are built in parallel; this feature uses seams for them.

## Context

At the end of Round 3 the song session (MG-359 durable session, MG-452 plan editor, MG-447 brief, guided / collaborative / autonomous modes) drafted only offline: the MG-466 journey recorded "the full draft is still made by the offline full-song workflow; the plan editor is pre-filled and shown but not started". Only the composer session panel sent a brief to a model. Round 4 makes the studio AI-first (owner amendment 2026-12-01): the connected model proposes the plan, and the offline engine is used only after an announced fallback.

## Clarifications

### Session 2026-12-01

Answered autonomously with documented, reversible defaults (owner rule "work autonomously"); no owner approval is claimed.

- Q: Which song fields does the model decide and which stay the person's? → A: The model supplies the title, tempo, metre and sections, and the key only when the person left it empty (a key the person set wins); prompt, genre, mood, target duration, instruments, constraints and enabled task kinds stay exactly as in the person's brief/plan base. The person's tempo and metre are in the request, and the review step lets the person change any value before approval.
- Q: Where is a plan request recorded before sending, given the request journal needs a task? → A: As an additive append-only workspace event per attempt (subject = the song workspace), payload bounded; the result is a second event; a request event without a result is "uncertain" and is never resent automatically.
- Q: What does an approval do to the session's tasks? → A: It saves the plan as the person, records the adoption, starts one session (mode chosen by the person, default guided), records the guided plan approval (guided sessions only) and moves tasks without prerequisites from queued to ready as the system ("prerequisites met"); nothing is dispatched to a provider.
- Q: What counts as a shown fallback announcement? → A: An announcement object with a non-empty reason and `shown = true`, set by the presentation (MG-590 notice or the MG-592 flow's visible line) only after it was displayed; the reason is stored with the offline proposal.
- Q: Are raw model replies stored? → A: No. Only hashes, the validated MGL text of an accepted reply, and checker reasons (codes, locations, the checker's sanitized messages, each at most 300 bytes, at most 20 reasons).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The connected model proposes the song plan (Priority: P1)

The person has written and saved a brief and has a connected model (Claude or local Qwen, already consented). They ask for a plan. The studio sends one request through the configured provider chain, receives an MGL plan, checks it, and shows the plan (sections, bars, key, tempo, metre, estimated length) with where it came from.

**Why this priority**: this is the core of the feature and closes the MG-466 divergence.

**Independent Test**: with a scripted mock provider (labelled mock) answering a valid MGL plan, ask for a plan over a song workspace; the proposal is stored before it is returned, holds the MGL text and the derived plan, and records provider, model, mock flag, attempts and usage.

**Acceptance Scenarios**:

1. **Given** a saved brief and a connected provider, **When** the person asks for a plan, **Then** one request is recorded as intended before it is sent, exactly one request is sent, and the validated plan is stored as a proposal before it is shown.
2. **Given** a valid reply, **When** the proposal is shown, **Then** it names the provider, model, whether the provider is a mock, the number of attempts and repair turns, token usage when reported, and the brief it answered.

---

### User Story 2 - Invalid plans are repaired once or refused with reasons (Priority: P1)

The model answers something that is not a usable plan (no MGL, MGL errors, sections out of range, tempo outside 20..300). The studio asks once more, naming the problems. If the second answer is still invalid, the plan is refused and the person sees each reason.

**Why this priority**: no invalid plan may ever reach the score or start tasks; the acceptance criterion names it.

**Independent Test**: scripted replies invalid/valid produce a proposal after exactly one repair turn; invalid/invalid produce a refusal with reasons and no proposal, and nothing else is sent.

**Acceptance Scenarios**:

1. **Given** a first reply with MGL errors, **When** it is checked, **Then** one repair request naming the problem codes is recorded and sent; a valid second reply becomes the proposal with repair turns = 1.
2. **Given** two invalid replies, **Then** the attempt ends refused, every reason is stored and shown, and no third request is sent.
3. **Given** a provider failure (refusal, truncation, rate limit, outage, consent missing), **Then** nothing is repaired or resent automatically; the outcome is "provider failed" with the failure kind, and the offline path is offered only through the visible fallback.

---

### User Story 3 - The person approves the plan and tasks start from it (Priority: P1)

The person reviews the proposal (and may edit it in the plan editor), then approves it. The approved plan is saved as the person's plan, linked to the proposal it came from, a song session is started from it, the plan approval is recorded and the first tasks become ready.

**Why this priority**: "starts tasks from the approved plan" is the scope; nothing starts without the person.

**Independent Test**: approving a stored proposal creates exactly one plan, one adoption record, one session whose task graph equals the plan preview, one plan approval decision and root tasks in the ready state; an agent or system actor is refused.

**Acceptance Scenarios**:

1. **Given** a stored proposal, **When** the person approves it unchanged, **Then** the plan provenance reads back as "model" with the proposal's provider, model and hashes and "edited: no".
2. **Given** the person edited the plan before approving, **Then** provenance records "edited: yes" with both the proposed and the approved plan hashes.
3. **Given** an agent or the system tries to approve, **Then** it is refused and nothing is stored.
4. **Given** an approved proposal, **When** approval is attempted again, **Then** it is refused (already adopted).

---

### User Story 4 - Offline plan only on a visible fallback (Priority: P2)

The provider is unavailable or failed. The studio announces the fallback (MG-590 shows it); only after the person sees the announcement and chooses to continue offline does the built-in lead composer produce the plan, recorded with source "offline fallback" and the announced reason.

**Why this priority**: acceptance criterion; offline must remain reachable but never silent.

**Independent Test**: an offline plan request without a shown announcement is refused; with one it stores a proposal whose provenance is "offline_fallback" with the reason text.

**Acceptance Scenarios**:

1. **Given** no announcement was shown, **When** the offline plan is requested, **Then** it is refused with reason "fallback not announced" and nothing is stored.
2. **Given** a shown announcement, **Then** the offline proposal is stored with source "offline_fallback", the reason and no provider request.

---

### User Story 5 - Reopen never resends (Priority: P2)

The studio crashes between recording a plan request and receiving its answer. On reopen the request is listed as of unknown outcome; nothing is sent automatically.

**Independent Test**: a recorded request without a result is listed as uncertain after reopening; no provider call happens.

### Edge Cases

- Reply wrapped in a fenced code block or with prose around it: the MGL text is extracted from the first fenced block or from the line starting with `MGL`.
- Reply larger than 64 KiB: refused (reason `plan.llm.too_large`), counts as an invalid attempt.
- MGL with zero sections or more than 64 sections, or a section above the plan-editor bar limit: refused through the plan-editor validation with field reasons.
- MGL key in an unusual mode: carried as text into the plan's key field.
- The person's brief fields (prompt, instruments, constraints, enabled kinds) are kept from the person's brief; the model supplies structure (title, key, tempo, metre, sections).
- Read-only workspace: asking or approving is refused before anything is sent.
- The stored brief changed after the request: the proposal still names the brief hash it answered.
- Reasons that quote model text: only checker codes, locations and the checker's own sanitized messages are stored, never raw reply text (raw transcripts are opt-in elsewhere).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The planner MUST build the plan request from the person's saved brief (minimized: brief text and structured fields only, no song content beyond the brief) plus the published MGL model reference.
- **FR-002**: Before each send the planner MUST durably record a plan request (attempt number, request digest, brief hash, provider label); if recording fails nothing is sent.
- **FR-003**: Requests MUST go through the provider the studio supplies (the configured provider chain with consent, budget, audit layers); the planner never constructs providers or opens connections.
- **FR-004**: A reply MUST be accepted only when its MGL loads and validates with no errors AND the derived plan passes the plan-editor validation with no errors.
- **FR-005**: At most one repair turn per plan attempt; the repair request MUST name the problem codes; provider failures, refusals and truncations are never repaired or resent.
- **FR-006**: A refused attempt MUST store and return every reason (code, field or location, message) and MUST NOT produce a proposal.
- **FR-007**: A validated plan MUST be stored as a proposal (MGL text, derived plan, provenance) before it is returned for display.
- **FR-008**: Provenance MUST record source (model or offline_fallback), provider name and kind, model, mock flag, attempts, repair turns, token usage when reported (unknown stays unknown), request digests, reply hash, MGL hash, brief hash and, for fallback, the announced reason.
- **FR-009**: Only the person may approve a proposal; approval MUST save the plan as the person's plan, record an adoption linking plan, revision, proposal and edited flag, start one song session from the plan, record the plan approval for guided sessions and move tasks without prerequisites to ready.
- **FR-010**: A proposal MUST be adopted at most once.
- **FR-011**: The offline plan (built-in lead composer) MUST be produced only with a fallback announcement marked as shown, and recorded as such.
- **FR-012**: Reading proposals MUST list pending, refused, uncertain (request without result) and adopted attempts; reading never sends anything.
- **FR-015**: Reason codes are those of the contract (`plan.llm.*`, the MGL checker's `mgl.*`, the plan editor's `plan.*`).
- **FR-016**: No score, branch or lock changes before approval; the started session takes the branch head as base (MG-359), so lock and revision rules apply unchanged to later task results.
- **FR-017**: This feature has no screen; keyboard and screen-reader access to asking, reviewing, fallback and approval belong to MG-592 (flow) and MG-590 (fallback notice).
- **FR-014**: Stored reasons are bounded: at most 20 per attempt, each message at most 300 bytes, no raw reply text.
- **FR-013**: Existing plan editing, session, guided-mode and composer-session behaviour and all stored formats MUST remain unchanged (new records are additive events).

### Non-functional Requirements

- **NFR-001**: The planning logic stays in the Qt-free, network-free core.
- **NFR-002**: Zero network activity in all automated tests; only scripted mock providers, labelled mock.
- **NFR-003**: Every stored record is bounded (event payloads within the store limit; MGL at most 64 KiB).
- **NFR-004**: No credentials, raw prompts beyond the brief, or raw replies in stored records.

### Non-goals

- Real provider runs (MG-606/MG-607 with an owner cap).
- The guided flow and its screens (MG-592), the connection status and fallback presentation (MG-590), the start screen (MG-586).
- Running role generation (MG-592 reuses the composer session).
- Tool use during planning.

### Key Entities

- **Plan request**: one intended send (attempt, digest, brief hash, provider label).
- **Plan proposal / result**: outcome of an attempt: proposed (MGL, plan, provenance), refused (reasons), provider failed (failure kind) or offline fallback.
- **Plan adoption**: the person's approval linking a proposal to the saved plan revision and started session.
- **Plan provenance**: the read-back view of where an approved plan came from.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of approved model plans read back their provenance (source, provider, model, mock flag, attempts, hashes).
- **SC-002**: 0 invalid plans become proposals in the test matrix (no MGL, MGL errors, range errors, oversize), each refusal carries at least one reason.
- **SC-003**: Exactly 1 repair turn at most per attempt; 0 automatic resends after provider failure or reopen.
- **SC-004**: 0 offline plans without a shown fallback announcement.
- **SC-005**: Approving a proposal starts exactly one session whose tasks equal the plan preview, with every root task ready.

## Assumptions

- "Connected model" is the provider the studio already supplies to the composer session (MG-482 chain); MG-587/MG-589 will plug their connection into that same supplier.
- The MG-590 fallback presentation is a seam: an announcement object carrying the reason and whether it was shown.
- The model provides plan structure; the person's brief content stays authoritative for prompt, instruments, constraints and enabled kinds.
- The request journal of MG-339..341 is task-bound; plan requests happen before any task exists, so plan requests use their own write-ahead events with the same rules (record before send, uncertain on reopen, never resent automatically).
