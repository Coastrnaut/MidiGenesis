# Feature Specification: MG-594 Contextual AI actions

**Feature Branch**: `594-mg-594-contextual-ai-actions`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-594 Contextual AI actions: Regenerate, vary or revise a selection, section or track from the editors' context menus and toolbar (layered piano roll, classic piano roll, arrangement timeline). Reuse MG-453 region instructions, MG-456 inline correction (native operations), MG-505 revision request, MG-113 selective regeneration and MG-457 variant jobs. Every action previews before applying, respects locks and creates an approvable candidate (never a direct write to main). Provider-backed actions go through the provider factory chain and the MG-590 fallback through a seam; offline variants work without a provider."

**Dependency and data ownership**: Conservative predecessor MG-593 (LLM planning in song sessions); built in parallel with
MG-583..MG-593 with a divergence note (disjoint files). Builds on region instructions (MG-453), the native correction
operations (MG-456), the revision request rules (MG-505: save first, record the send intent before sending, no automatic
resend), selective regeneration (MG-113), variant jobs (MG-457), candidate storage (MG-363), durable song sessions
(MG-359) and the approval inbox (MG-454). The song and every stored record belong to the person's song workspace. The
action request is the person's own and is stored before anything runs. Results are candidates on their own draft
branches; the accepted song (main, or the person's active branch) changes only when the person approves a candidate.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which task owns the candidates of an editor action, so they can be approved through the existing inbox? → A: Each action creates one guided song session with exactly one task (region = the target bars, kind from the first target track's role); the task moves queued -> ready -> running (system), results are stored as its candidates and the first stored one holds the task for approval (waiting approval). No new storage tables.
- Q: How is the preview bound to what is created? → A: By a digest over the branch head revision and the canonical request; create recomputes the preview and refuses with `ctx.stale` when the digest differs, so the person always approves what they saw.
- Q: What happens when the provider route is chosen but the provider is unavailable or the call fails before sending? → A: Before anything is stored, an unavailable provider refuses the action with `ctx.provider_unavailable` and the offline route is offered in words; after the dispatch record, a failed call records a failed outcome (task failed). Neither switches routes; the person chooses offline explicitly.
- Q: Do the selection targets regenerate only the chosen notes? → A: No for regenerate and vary (MG-113 replaces whole bars of the target tracks; the preview says so); yes for revise (MG-456 operations act on the chosen notes only, and every result is checked against the chosen-note rule).
- Q: Where are action records kept and how are they listed? → A: One `context.action` event per request and one `context.result` event per outcome in the song workspace (subject: the workspace), rebuilt oldest-first; a request without an outcome and with a recorded dispatch is shown as uncertain; without a dispatch it is shown as interrupted. Nothing is resent automatically.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Regenerate a selection offline (Priority: P1)

The musician selects notes on the Bass in the layered piano roll, right-clicks and chooses "Regenerate selection". A
preview shows exactly what would change: bars and track, how many notes would be added, removed or changed, which
material is locked and left alone, and that the offline engine is used. They press "Create candidate". A candidate
appears in the approval inbox; the song itself is unchanged until they approve it.

**Why this priority**: The smallest complete AI action from the place where the person is already working, offline.

**Independent Test**: With no provider configured, select notes, run the action, verify the preview, create the
candidate, verify main is unchanged, the candidate waits in the inbox and approving it produces exactly the previewed
notes.

**Acceptance Scenarios**:

1. **Given** a selection of Bass notes in bars 5-6, **When** the person chooses Regenerate selection, **Then** the preview names bars 5-6, track Bass, counts of added/removed/changed notes and "offline engine (no model)", and nothing is stored.
2. **Given** the preview, **When** the person creates the candidate, **Then** the request is stored first, one candidate is stored on its own draft branch, it waits in the approval inbox and main's head is unchanged.
3. **Given** the waiting candidate, **When** the person approves it in the inbox, **Then** main gets one new version whose notes equal the preview.

---

### User Story 2 - Vary a section or a track (Priority: P1)

In the arrangement timeline the musician right-clicks a section (or a track lane) and chooses "Vary section" (or "Vary
track"). They choose how many alternatives (1-8) and see the preview of each alternative (seed, counts). Creating the
candidates stores every accepted alternative as a candidate of one task, all waiting for approval together.

**Why this priority**: Alternatives are the main AI interaction for sections and tracks.

**Independent Test**: Vary a section with 3 alternatives offline; three variant rows are recorded (seed base + index),
stored alternatives are candidates in the inbox, identical or refused alternatives are reported honestly.

**Acceptance Scenarios**:

1. **Given** a section of bars 5-12 with tracks Bass and Keys (Keys locked), **When** the person asks to vary the section, **Then** the preview says Keys is locked and excluded and only Bass is varied.
2. **Given** every track in the target locked, **When** the person opens the action, **Then** the action is shown disabled with the reason "every track in the target is locked" and nothing can be created.

---

### User Story 3 - Revise with a typed edit (Priority: P2)

The musician selects notes in the classic piano roll and chooses "Revise selection", picks Transpose +2 (or velocity,
remove, lengthen) and optionally writes what they want in words. The preview shows the exact change; locked notes are
named and skipped. The result is a candidate, never a direct edit.

**Independent Test**: Revise chosen notes with a typed edit; only the chosen notes change in the candidate; locked notes
are skipped and named; main unchanged.

**Acceptance Scenarios**:

1. **Given** three chosen notes, one on a locked track, **When** the person previews Transpose +2, **Then** the locked one is listed as skipped and two notes are changed in the preview.

---

### User Story 4 - Ask a connected model (Priority: P2)

With a provider connected, the musician chooses the provider route for any of the actions, writes what they want and
sees the exact payload scope (only the region's notes) before anything is sent. Sending goes through the studio's
provider chain; the request and the send intent are stored before sending. If the provider is not available, the studio
announces it and offers the offline engine; it never switches silently.

**Independent Test**: With a mock provider (labelled mock), run a provider revise: request record, then dispatch record,
then the validated candidate (or a refused outcome with the reason). With no provider: the action reports "provider
unavailable", offers the offline route and stores no candidate.

**Acceptance Scenarios**:

1. **Given** no provider connected, **When** the person chooses the provider route, **Then** the preview says the provider is unavailable and offers the offline route; nothing is sent and nothing is stored.
2. **Given** a mock provider returning a change outside the region, **When** the action runs, **Then** the outcome is refused with the reason, no candidate is stored and the task is marked failed.
3. **Given** a send whose outcome was never recorded (crash), **When** the studio reopens, **Then** the action is listed as uncertain and is never resent automatically.

---

### User Story 5 - Same actions everywhere, keyboard included (Priority: P3)

The same three actions appear in the context menu of the layered roll, the classic roll and the arrangement timeline, and
as toolbar buttons, each with a keyboard shortcut and a screen-reader name; the preview dialog is fully operable by
keyboard.

**Independent Test**: For each of the three editors, the context menu lists Regenerate, Vary and Revise for the
targets that apply (selection, section, track), with disabled entries explaining why.

### Edge Cases

- Nothing selected: the selection target is disabled with "select notes first"; section and track targets still work when a section or track is known.
- Selection spanning several tracks: the target covers the bars of the selection on each selected note's track.
- Song changed between preview and create: creating is refused as stale; the person previews again.
- Read-only project: actions are disabled with the reason; nothing is stored.
- Regeneration produces no change (e.g. every note locked): the alternative is reported as "no change" and no candidate is stored.
- All alternatives refused: the task is recorded as failed with the reason; nothing waits in the inbox.
- Project without a song workspace (classic .mgproj file): actions are disabled with "open a song workspace to create candidates".
- Provider route with a typed edit, or offline revise without an edit: refused with the field named.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST offer three actions - Regenerate, Vary, Revise - on three targets - the current selection, a section (a bar range), a track - from the context menu and toolbar of the layered piano roll, the classic piano roll and the arrangement timeline.
- **FR-002**: The system MUST resolve an editor context (selected notes, selected or active track, bar range or section) into an exact target: inclusive bars, track names and (for revise) chosen notes, using the MG-453 region rules.
- **FR-003**: Every action MUST show a preview before anything is stored: target, engine, route (offline or provider with profile and model label, mock labelled), locked material excluded, and for offline routes the exact counts of added, removed and changed notes of each alternative.
- **FR-004**: The preview MUST be read-only: no record, version or event is written and nothing is sent.
- **FR-005**: Creating MUST be bound to the previewed song version and request; a different song head or request is refused as stale.
- **FR-006**: Locked tracks MUST be excluded from the target (named in the preview); when no unlocked track remains the action MUST be refused with a stated reason; locked notes MUST never be changed (MG-362 checks on every stored result).
- **FR-007**: Creating MUST store the person's request first (an MG-453 region instruction and one action record), then create one durable guided song task for it, then produce results.
- **FR-008**: Regenerate MUST use MG-113 selective regeneration through an MG-457 variant job with one variant; Vary MUST use an MG-457 variant job with 1-8 variants (seed base + index).
- **FR-009**: Revise offline MUST use the MG-456 native operations (transpose, velocity, remove, lengthen) on the chosen notes (or every note of the target) and stay inside the instruction.
- **FR-010**: Every stored result MUST be an MG-363 candidate on its own draft branch, held for approval in the MG-454 inbox; the accepted song MUST NOT be written by the action.
- **FR-011**: The provider route MUST send only the MG-453 minimized payload, through a provider seam supplied by the host (provider factory chain and the MG-590 fallback); the send intent MUST be recorded before sending and an unrecorded outcome MUST surface as uncertain and never be resent automatically.
- **FR-012**: When the provider is unavailable the system MUST say so and offer the offline route; it MUST NOT switch route or provider silently.
- **FR-013**: Every action MUST record exactly one outcome (stored with candidate hashes, refused with a code, failed with a code); actions MUST be listable from records only (for the activity view and reopen).
- **FR-014**: Only the person may create actions; agent or system actors are refused.
- **FR-016**: An action whose request was stored but has no outcome MUST be listed as interrupted (no dispatch recorded) or uncertain (dispatch recorded) and MUST NOT be resumed or resent without the person.
- **FR-015**: Each action MUST be reachable by keyboard (shortcut and menu), with accessible names and text states that need no colour.

### Non-goals

- No change to how the editors paint; context-menu hooks only.
- No direct editing of the accepted song by AI actions; no automatic approval.
- No real provider calls in tests; no new provider transport (the MG-590 chain is used through the seam).
- No revise of an existing candidate from the editors (that stays in MG-456/MG-505 panels).

### Key Entities

- **Editor context**: which editor, selected notes, selected and active track, bar range or section.
- **Action request**: action (regenerate, vary, revise), target kind, context, words, seed, count, typed edit, route, provider profile, model label, mock flag.
- **Action preview**: resolved target, engine, route, excluded locked tracks, alternatives with counts, provider payload size and fingerprint, digest binding the preview to the song version.
- **Action record**: stored request (instruction hash, session, task, preview digest, route) and its single outcome.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: From a selection, a candidate waiting for approval is reached in at most 3 actions (context menu entry, preview, create).
- **SC-002**: 100% of actions show a preview before storing; 0 writes to the accepted song by any action (verified by the song head before and after).
- **SC-003**: 100% of stored results pass the lock checks; 0 locked notes changed across the test fixtures.
- **SC-004**: All three editors expose the same three actions; 100% of actions have a keyboard path and an accessible name.
- **SC-005**: Offline actions work with zero network connections; provider-route tests use mocks labelled mock only.

## Assumptions

- The editors show the person's active branch (main by default); actions target its head.
- Each action creates one guided session with one task so the existing inbox, task cards and activity views show it without new storage.
- Regeneration replaces every unlocked note starting in the target bars on the target tracks (the MG-113 rule); a selection target therefore covers whole bars of the selected notes.
- Default count for Vary is 3; default seed is derived from the time of the request and recorded.
- MG-590 is built in parallel; until it lands the host's seam reports the provider as unavailable unless a provider adapter is supplied.
