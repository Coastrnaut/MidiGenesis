# Feature Specification: MG-453 Region instructions

**Feature Branch**: `453-mg-453-region-instructions`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-453 Region instructions: Attach prompt to selected bars, tracks, notes and constraints. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Payload scope shown; no unrelated edits. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-452 (plan editing). Today the person can lock regions (MG-443),
and agent results are checked against a task's bar range and tracks (MG-362), but there is no way for the person to
write an instruction for a specific region ("make the bass in bars 9-12 walk up to the chorus, keep the root notes").
This feature adds region instructions: a prompt attached to a bar range, chosen tracks, optionally chosen notes, and a
list of constraints. The instruction belongs to the song workspace and the person; it is stored in the workspace,
never in the music, and is never sent anywhere by this feature. Before anything could be sent, the person sees the
exact payload scope: which bars, tracks and notes would be included, what is left out, and which protected (locked)
material lies inside. Any result produced for the instruction is accepted only if it changes nothing outside that
scope.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: What does "selected notes" restrict? → A: When notes are chosen, a result may modify or remove only those notes; it may still add notes inside the bars and tracks. Without chosen notes, any note inside the bars and tracks may change.
- Q: Which musical context goes into the payload? → A: Only the notes inside the scope (chosen tracks, chosen bars), plus tempo, metre, key and the chord symbols overlapping the bars. Notes and tracks outside the scope are counted ("omitted: 3 tracks, 148 notes") but never included.
- Q: How is a role chosen? → A: The person picks one of the 20 built-in role profiles (default: the revision specialist); results are checked with that role's label.
- Q: Are instructions versioned? → A: Each save is a new immutable record naming the song version (revision and token) it was written against; if the song changed since, the scope preview says so and resolves against the current version.
- Q: May the scope include locked material? → A: Yes, it may be shown, but the preview lists every locked note, track or region inside, and any result that changes locked material is refused (the existing lock rule).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write an instruction for a region and see the payload scope (Priority: P1)

The musician selects bars 9-12 of the Bass track (and two notes), types "walk up to the chorus, keep the root notes",
adds the constraint "stay below C3", and presses Show scope. They see: bars 9-12 (with exact positions), track Bass,
2 selected notes, 6 notes in scope, the omitted tracks and notes counted, locked material inside listed, the chords
in range, and the exact text that would be sent.

**Why this priority**: Acceptance - the payload scope is shown before anything could be sent.

**Independent Test**: For a fixture song, the payload contains exactly the in-scope notes (by stable id) and chords,
no note outside the scope, the counts of omitted material match a hand count, and building it stores nothing.

**Acceptance Scenarios**:

1. **Given** a song with Bass, Piano and Drums, **When** an instruction for Bass bars 9-12 is previewed, **Then** the payload contains only Bass notes starting or sounding in bars 9-12 and the scope text names the omitted tracks with their note counts.
2. **Given** a locked note inside the range, **When** previewed, **Then** the preview lists it as protected.
3. **Given** bars 12-9, an unknown track, a note id not in the scope or empty text, **When** previewed, **Then** each problem is reported with its field and the instruction cannot be saved.

---

### User Story 2 - Results stay inside the instruction (Priority: P1)

A result produced for the instruction (by any engine) is checked: additions must be inside the bars and tracks,
modifications and removals only of in-scope notes (only the chosen notes when notes are chosen), nothing locked
changes. Anything else refuses the whole result with the reason.

**Why this priority**: Acceptance - no unrelated edits.

**Independent Test**: A patch matrix - inside accepted; one note outside the bars, another track, an unchosen note,
a locked note, a move that leaves the range - each refused with a stable code; nothing stored on refusal.

**Acceptance Scenarios**:

1. **Given** chosen notes A and B, **When** a result modifies note C in the same bars, **Then** it is refused as outside the instruction.
2. **Given** an addition at the last tick of bar 12, **Then** it is accepted; at the first tick of bar 13 it is refused.

---

### User Story 3 - Save and list instructions durably (Priority: P2)

The musician saves the instruction; it is listed later (also after reopening) with its scope summary and the song
version it was written against. Agents cannot write instructions.

**Independent Test**: Save stores one record; listing after reopen is identical; agent and read-only saves are
refused with nothing stored; saving never creates a song version.

### Edge Cases

- Bars beyond the song end are allowed for additions (the song may grow) but reported as "beyond the current end".
- Variable metre: bar boundaries follow the song's metre changes.
- Overlapping notes that start before the range and sound into it are included as context and counted "sounding into range"; they may be changed only if they start inside the range (existing scope rule).
- Text and constraint limits (2000 bytes text, up to 16 constraints of 500 bytes), control characters refused.
- Damaged stored instruction records are reported, not used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An instruction MUST hold text, an inclusive bar range, zero or more track names (none = every track), zero or more chosen note ids, zero or more constraints and a role.
- **FR-002**: Resolving an instruction against a song version MUST produce the exact tick range, the resolved tracks, the in-scope notes, the chosen notes, the omitted counts, the locked material inside and every problem with its field.
- **FR-003**: The payload MUST contain only the instruction text, constraints, scope description, tempo, metre, key, the chords overlapping the range and the in-scope notes; nothing outside the scope.
- **FR-004**: The scope text MUST state bars, positions, tracks, note counts (in scope, chosen, omitted), protected material and the song version, in plain language.
- **FR-005**: A result for an instruction MUST be refused as a whole if it adds outside the bars/tracks, modifies or removes a note outside the scope (or outside the chosen notes when notes are chosen), moves a note out of the scope, or changes locked material.
- **FR-006**: Saving MUST store an immutable record naming the song version; only the person may save; read-only workspaces refuse.
- **FR-007**: Listing MUST return every saved instruction with its scope summary after reopen, verifying record hashes.
- **FR-008**: Previewing, resolving and checking MUST NOT store anything or create a song version; nothing in this feature contacts a provider.
- **FR-009**: The instruction panel MUST be keyboard operable with spoken names and show the scope as text.

### Non-functional Requirements

- **NFR-001**: Resolving and building the payload for a 100,000-note song completes in under 200 ms on the reference host (measured in the check).
- **NFR-002**: Core part has no Qt and no network; records contain no credentials, paths or provider data.

### Non-goals

- Sending the instruction to a provider (role routing MG-484, consent MG-486, payload inspector MG-487), generating results, inline correction of proposals (MG-456 uses instructions).

### Key Entities

- **Region instruction**: text, bars, tracks, chosen notes, constraints, role.
- **Instruction scope**: resolved ticks, tracks, in-scope and chosen notes, omitted counts, locked items, problems.
- **Instruction payload**: the exact data a provider would receive, plus its scope text.
- **Instruction record**: stored instruction plus song version and time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture, 100% of in-scope notes and 0 out-of-scope notes appear in the payload; omitted counts equal a hand count.
- **SC-002**: Every out-of-scope patch kind in the matrix is refused (0 accepted) and every in-scope patch is accepted.
- **SC-003**: Saved instructions are listed identically after reopen (0 differences); 0 song versions created by this feature.
- **SC-004**: Every panel control is reachable by keyboard and has a spoken name.

## Assumptions

- Bars are 1-based and inclusive, resolved with the song's metre map; ticks are half-open [start, end).
- Existing task scope checks (MG-362) and region locks (MG-443) are reused unchanged; their tests remain the
  regression proof.
- The instruction panel is a standalone panel; the Studio 2.0 shell and the piano-roll selection feed it later (the panel accepts a note selection through its interface).
