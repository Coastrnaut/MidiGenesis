# Feature Specification: MG-464 MGL advanced panel

**Feature Branch**: `worktree-agent-a417727c7a80cfd3a` (spec directory `464-mg-464-mgl-advanced-panel`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-464 MGL advanced panel: Expose source, diagnostics, format, compile and dry-run in advanced
workspace. Acceptance: Source draft saved; no unexpected compilation overwrites edited score."

**Design basis**: autocreator.md section 4 ("Preserve existing generator catalog, evaluation, MGL editor ... via advanced
views; no feature removed by hiding docks"), section 5 ("When manual edits cannot be represented faithfully by the
existing MGL plan, explicitly mark plan detached or store exact patches; never silently recompile and discard edits.
Separate unsaved source draft from accepted plan"). Builds on the MG-162 MGL editor, MG-160 preview/dry run, MG-328 MGL
bridge (plan attached/detached, compile through the workspace, drafts in checkpoints) and MG-343 periodic checkpoints.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: How does the person confirm a compile that replaces hand edits? → A: By pressing Apply a second time while nothing
  changed (non-modal; keyboard friendly; no dialog that blocks automation). The first press shows the dry-run summary and
  the confirmation text; the confirmation is bound to the dry-run revision (source and score), the song version token and
  the seed.
- Q: When is the extra confirmation required? → A: Plan detached; or no accepted plan while the song already has notes.
  Not required for an attached plan or an empty song.
- Q: What does "source draft saved" mean exactly? → A: Every edit marks the workspace draft `mgl.source` changed, the
  periodic checkpoint (10 s default) or Save draft stores it, and reopening the workspace restores it into the editor; the
  accepted plan changes only through a compile.
- Q: Which workspace is "advanced"? → A: The professional level of the Compose workspace (its default dock set already
  contains `dockMgl`); the panel stays reachable through View > Panels at both levels.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No compile silently replaces hand edits (Priority: P1)

The musician compiled an MGL plan, then edited notes by hand (the plan became detached). Later they press Apply/Compile in
the MGL panel. Instead of replacing the hand-edited score at once, the panel shows that compiling would replace music
that was edited by hand since the last compile (with the dry-run summary of what changes), and asks for an explicit second
confirmation. Without it nothing changes. With it, one new version is committed and the hand-edited version stays in
history (undo returns to it).

**Why this priority**: Acceptance "no unexpected compilation overwrites edited score".

**Independent Test**: Attached workspace: compile, hand-edit (detached), dry run, Apply → refused with a confirmation
request, score unchanged; Apply again (confirm) → compiled; undo restores the hand edit exactly.

**Acceptance Scenarios**:

1. **Given** a detached plan, **When** Apply is pressed once after a current dry run, **Then** nothing is committed and the
   status says hand edits would be replaced and how to confirm.
2. **Given** the confirmation request, **When** the source, the score or the seed changes, **Then** the confirmation is
   cleared and Apply asks again.
3. **Given** the confirmation, **When** Apply is pressed again, **Then** one compile version is committed and undo restores
   the hand-edited score.
4. **Given** an attached plan (no hand edits since compile), **When** Apply is pressed after a current dry run, **Then** it
   compiles without the extra confirmation (the score is the plan's own output).
5. **Given** no accepted plan but existing music in the song, **Then** the same confirmation is required (the music was
   not made by this plan).

---

### User Story 2 - Source draft is saved (Priority: P1)

Whatever the musician types in the MGL source is kept as the song's unsaved draft (never as the accepted plan): saved by
the periodic checkpoint and immediately by "Save draft", restored when the song is reopened, and the panel says whether
the editor text is a draft or equals the accepted plan.

**Independent Test**: Type source, let the checkpoint run (or Save draft), close and reopen: the editor text is restored;
the plan state is unchanged.

---

### User Story 3 - Source, diagnostics, format, compile and dry run in the advanced workspace (Priority: P2)

In the professional (advanced) Compose workspace the MGL panel is visible with source, diagnostics list, Format, Dry run
(the existing preview), Apply/Compile, seed and Save draft; every control has an accessible name and keyboard access; plan
state and draft state are text.

**Independent Test**: Studio window in the professional Compose workspace: the MGL dock is visible and its controls are
named and keyboard reachable.

### Edge Cases

- Invalid source: Apply refused with diagnostics; nothing changes; the confirmation is never armed.
- Stale dry run (score or source changed after it): refused; a fresh dry run is shown.
- Read-only workspace: draft saving and compile refused with the workspace's reason.
- Legacy (no workspace) documents keep the MG-162 behaviour (undoable apply).
- Locks: the compiler keeps locked music or refuses (unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a compile commits over a song whose plan is detached, or over existing music without an accepted
  plan, the panel MUST require an explicit second confirmation bound to the exact source, seed and song version of the
  current dry run.
- **FR-002**: Without confirmation nothing MUST be committed; the status MUST say which music would be replaced and how to
  confirm.
- **FR-003**: Any change of source, seed or song version MUST clear a pending confirmation.
- **FR-004**: A confirmed compile MUST be one version of kind compile; undo MUST restore the previous (hand-edited) version.
- **FR-005**: An attached plan MUST compile after a current dry run without the extra confirmation.
- **FR-006**: Editor text MUST be kept as the workspace draft (periodic checkpoint and Save draft) and restored on reopen;
  it MUST never become the accepted plan without a compile.
- **FR-007**: The panel MUST show the plan state (none, attached, detached with reason) and whether the editor text is a draft.
- **FR-008**: The decision rule MUST be computable without the GUI (core function) so it is testable and shared.
- **FR-009**: The MGL panel MUST be visible in the professional Compose workspace with accessible names and keyboard access
  for source, diagnostics, Format, Dry run, Apply, seed and Save draft.

### Key Entities

- **Compile guard decision**: allowed / needs confirmation / refused, with code and fixed message.
- **Pending confirmation**: bound to (dry-run revision of source and score, song version token, seed).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 compiles commit over hand edits without the second confirmation across the decision table and the panel test.
- **SC-002**: 100% of confirmed compiles are undoable to the exact prior score.
- **SC-003**: After reopen, the restored draft equals the typed text byte for byte.
- **SC-004**: Every MGL panel control in the professional Compose workspace has an accessible name.

## Assumptions

- Confirmation is a second Apply press (non-modal, keyboard friendly) rather than a modal dialog.
- "Compile" in this feature is the existing Apply (MG-328 compilePlan); "dry run" is the existing generator-free preview.
- The existing MG-162/MG-328 behaviour stays for attached plans and legacy documents.

## Non-goals

- New MGL syntax, compiler changes, merging hand edits into the plan (decompile), patch-based plans.
