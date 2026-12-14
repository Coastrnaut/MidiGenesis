# Feature Specification: Refusal tests for protected writes

**Feature Branch**: `feat/mg-3575-3579-protect-writes`

**Created**: 2026-12-14

**Status**: Draft

**Input**: Codex steer d40c4f92a, section 1, "Refusal tests" row: direct writes, stale variants, altered hashes, shared motifs, crossing notes, CC and bend leaks, disconnect, autonomous resume. Written, not run (BUILD-1000; the pinned gate after MG-3570..3584 runs them).

## What the code does today

MG-3575..3578 on this branch add the scoped selection and extension proposals, Use variant adoption, the tool write
classes, theme isolation and candidate records, each with its own check. No single suite states the eight refusals of the
steer together, so a later change can weaken one without a test naming it.

## Clarifications

### Session 2026-12-14

Answered with documented, reversible defaults (BUILD-1000 run).

- Q: What counts as "disconnect" without a provider? → A: The AI's part ends after it made a proposal and before anyone approved it (the candidate store or proposal is left behind). Nothing reaches the song: the song is unchanged, the candidate stays unapproved, and a store rebuilt from the saved record still needs the person's approval on an unchanged song.
- Q: What counts as "autonomous resume"? → A: A resumed run tries to apply what it staged before. It is refused when the song moved on (`candidate.stale`) or the candidate was already applied (`candidate.applied`). Autonomy's draft-branch rule (no self-promotion) is unchanged and tested elsewhere.
- Q: How is a stale variant tested without the studio? → A: The variant's adoption proposal (edit::adoptVariant on the song as it was) is kept as a candidate; the song is then hand-edited; approving the candidate against the edited song and its new token is `candidate.stale`. The studio's own refusal (`variant.stale`) is tested in test_studio (MG-3576).
- Q: Is the refusal only a check over the registry? → A: No (lead 2026-12-14, owner intent: engines never overwrite AI-written notes at run time). The shared tool dispatch refuses, before the handler runs, a generate-class tool that would keep the song or a file (`mcp.tool.generate_writes_song`), and a host control called from an AI role's tool loop (`mcp.tool.host_control_closed`). The person's own calls to host controls are unchanged.
- Q: Are GUI tests part of this suite? → A: No. The suite is Qt-free, so it also runs in the core-only presets; the GUI cases are in test_studio (MG-3575, MG-3576).
- Q: One case per refusal or more? → A: At least one named case per refusal, eight in all; each prints its name when it fails.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every protected-write refusal has a named test (Priority: P1)

A maintainer changes the edit or candidate code; the suite names the refusal that broke.

**Independent Test**: the suite program alone.

**Acceptance Scenarios**:

1. **Given** a result that changes a note outside the scope, **When** it is checked as a scoped change, **Then** it is refused (`regen.outside_scope`).
2. **Given** a generate-class tool registered as a project write, **When** the write classes are checked, **Then** it is named.
3. **Given** variations made before a hand edit, **When** the variant's kept adoption is approved on the edited song, **Then** it is refused (`candidate.stale`), and a variant of another song is refused (`variant.other_song`).
4. **Given** a candidate whose result no longer matches its record, **When** it is approved, **Then** `candidate.altered`.
5. **Given** a theme shared by two tracks, **When** one cell's clone gets a new motif, **Then** every other consumer's notes are unchanged.
6. **Given** a note that starts before the selection and sounds into it, **When** the selection is regenerated, **Then** the note is kept.
7. **Given** a controller change on another track or a bend change, **When** checked as a scoped note change, **Then** it is refused (`regen.outside_scope`).
8. **Given** a proposal left by a disconnected AI, **When** nobody approves it, **Then** the song is unchanged and the candidate unapproved; a rebuilt store refuses it on a changed song.
9. **Given** a resumed autonomous run, **When** it applies a candidate whose base moved or which was applied, **Then** `candidate.stale` or `candidate.applied`.
10. **Given** a generate tool declared as a song write, or a host control called from an AI role, **When** the dispatch receives the call, **Then** it is refused with the named code before the tool runs, and the person can still run the host control.

### Edge Cases

- A bend inside the scope track is still a change outside "notes": refused.
- The resume after a successful apply and undo: `candidate.applied` (no second apply).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One Qt-free suite MUST hold a named case for each of the eight refusals of the Input.
- **FR-002**: Each case MUST assert the refusal code (or, for shared motifs and crossing notes, the unchanged notes) and that the song is unchanged after a refusal.
- **FR-003**: The suite MUST use only the product's own functions (no copies of their logic) so it fails when they weaken.
- **FR-005**: The tool dispatch MUST refuse at run time, before the handler runs, a generate-class tool that would keep the song or a file (`mcp.tool.generate_writes_song`) and a host control called from an AI role (`mcp.tool.host_control_closed`); the suite MUST hold a named case `runtime_dispatch` for both.
- **FR-006** (second read F1): The stdio MCP server's calls count as AI calls. Host controls are only merge, promote and
  any tool declared as a project mutation: session tools, candidate housekeeping and exports stay open. Merge and
  promote stay open when the person started the server with --grant-merge. Case `stdio_host_controls`.
- **FR-007** (second read F2): Candidate approval has two steps: reserve, then confirm after a successful commit, or
  release when the commit failed. Undo clears the approval. Tested in `core.candidate_records` and `autonomous_resume`.
- **FR-008** (second read F3b): Candidate edit and adopt apply the scope and lock check of makeScopedProposal. Tested in
  `core.candidate_records`.
- **FR-009** (second read F4): adoptVariant keeps the song's protected notes, matching them by content (pitch, start,
  length, velocity) rather than by id. It skips variant notes in locked ranges instead of failing the whole adoption.
  Case `locked_variant_notes`.
- **FR-004**: The suite MUST be written and compiled, not run, until the pinned gate; its test name is `core.protect_writes_refusals`.

## Success Criteria *(mandatory)*

- **SC-001**: 8 of 8 refusals named in the suite, plus the run-time dispatch case.
- **SC-002**: 0 provider calls, 0 Qt use, 0 files written by the suite.

## Assumptions

- MG-3575..3578 code on this branch is the subject; the suite goes to the pinned gate with them.
