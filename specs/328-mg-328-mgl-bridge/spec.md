# Feature Specification: MG-328 MGL bridge

**Feature Branch**: `worktree-agent-adf6eb756eeebc91e` (spec directory `328-mg-328-mgl-bridge`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-328 MGL bridge: Unify plan editor draft, compiled plan and manual MIDI edit semantics. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Manual edits mark plan detached or update explicit patches; no destructive recompile. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: ADR R3-0001 "Commit path" (manual edits not representable by the plan mark it detached; the unsaved
source draft is separate from the accepted plan; reuse the existing compiler, no new compiler). Builds on MG-320
(`PlanState` none/attached/detached in the revision envelope, `attachPlan`, `applyManualEdit`), MG-322 (checkpoint
drafts stored as draft blobs, never as the accepted plan) and MG-327 (document bridge). Today the plan lives in three
places: the MGL editor's unsaved text, `Composition::metadata["mgl.plan"]` written by the composer workbench (MG-293)
and, in workspaces, the envelope plan.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Which representation is authoritative for the plan in a workspace? → A: The revision envelope (`plan_state` plus
  plan AST). `metadata["mgl.plan"]` is a derived mirror kept only while the plan is attached; on detachment it is
  removed from the score metadata (the plan stays in the envelope as a reference), so no component can recompile from a
  stale mirror.
- Q: Does a manual edit ever update the plan automatically? → A: No. This feature implements the "mark detached" branch
  of the acceptance; explicit patches are out of scope (the detach reason names the edit). Re-attaching requires an
  explicit compile action by the person with a preview of what the compile will replace.
- Q: What does a compile do to manual edits made since the plan was detached? → A: It replaces the score with the
  compiled one only after explicit confirmation; the pre-compile version stays in history (undo restores it). The
  compile is refused when it would alter locked material (existing compiler lock rules).
- Q: Where does the unsaved editor text live? → A: In a checkpoint draft bundle (`mg.studio.drafts/1`, key `mgl.source`)
  recorded by the person's save-draft action; it is restored into the editor on reopen and never becomes
  the accepted plan without a compile.
- Q: How is "no destructive recompile" demonstrated? → A: A core test makes a manual edit after an attached plan, then
  runs every path that previously recompiled from `metadata["mgl.plan"]` (workbench proposals and preview) and shows
  they refuse with `workbench.no_plan` while the edited notes are unchanged; a compile only happens through the explicit
  compile API and appends a version.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My hand edits are never thrown away by the plan (Priority: P1)

The musician compiled an MGL plan, then edits notes by hand. The song keeps exactly their edits; the plan is shown as
"detached: manual edit ..." and nothing silently recompiles the plan over their work.

**Independent Test**: compile, edit by hand, then try every plan-driven action; the edited notes are byte-identical.

**Acceptance Scenarios**:

1. **Given** an attached plan, **When** the person edits a note, **Then** the new version keeps the edit exactly and
   the plan state is detached with a reason naming the edit.
2. **Given** a detached plan, **When** a workbench proposal or preview that needs the plan is requested, **Then** it is
   refused ("the plan is detached; compile or re-attach first") and the score is unchanged.
3. **Given** a detached plan, **When** the person edits again, **Then** it stays detached (reason of the first detach
   kept) and no plan text is written to the score.

### User Story 2 - Compiling is an explicit, reversible step (Priority: P1)

The musician compiles the editor text. The result is previewed, and only on confirmation becomes one version with the
plan attached. If the song changed since the preview, or the compile would change locked material, nothing is written.

**Independent Test**: preview, edit elsewhere, apply - refused as stale; preview again, apply - one version, attached.

**Acceptance Scenarios**:

1. **Given** a valid draft and a current preview, **When** the person applies, **Then** one version of kind mgl_compile
   with the plan attached is committed, prepared against the previewed revision.
2. **Given** a preview, **When** the song changed before apply, **Then** apply is refused as stale.
3. **Given** a compile that would alter locked material, **When** applied, **Then** it is refused by the lock check.
4. **Given** a compile over a detached plan, **When** applied, **Then** the previous (hand-edited) version remains in
   history and undo restores it.

### User Story 3 - My unfinished plan text survives (Priority: P2)

Editor text that has not been compiled is a draft: saving the draft and reopening the workspace brings it back, and it
is never mistaken for the accepted plan.

**Acceptance Scenarios**:

1. **Given** an edited draft, **When** the person saves the draft and the workspace is reopened, **Then** the editor
   shows the draft text and the plan state is unchanged.
2. **Given** a draft that differs from the accepted plan, **When** shown, **Then** the editor states "draft (not
   compiled)" versus "accepted plan" versus "detached".

### User Story 4 - Legacy studio unchanged (Priority: P2)

Without a workspace, the MGL editor and workbench behave as before (existing tests unchanged).

### Edge Cases

- Plan that no longer parses in the envelope (corrupt): reported, treated as detached reference, never compiled.
- Draft larger than the checkpoint draft limit: refused with a size message; editor text unchanged.
- Compile while read-only: refused read-only.
- Lock-only gesture on an attached plan: the plan remains attached (lock changes do not alter music).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The workspace version MUST be the single authority for the plan state (none, attached, detached) and
  plan content; the score metadata mirror MUST exist only while attached and equal the canonical plan text.
- **FR-002**: Any manual edit that changes music MUST mark an attached plan detached with a reason and keep the edited
  score exactly; it MUST NOT update or recompile the plan.
- **FR-003**: On detachment the plan mirror MUST be removed from the score metadata in the same version.
- **FR-004**: A lock-only change MUST keep an attached plan attached.
- **FR-005**: Compilation MUST happen only through an explicit compile request that names the revision token it was
  previewed against and goes through the single commit path (kind mgl_compile); locks are checked by the workspace.
- **FR-006**: Plan-driven actions (workbench proposals, preview, approval) MUST refuse when the plan is detached.
- **FR-007**: The unsaved editor source MUST be stored only as a draft, saved by the person's explicit action, restorable
  on reopen, and never as the accepted plan.
- **FR-008**: The editor MUST label the three states (draft, accepted, detached with reason) in accessible text.
- **FR-009**: Legacy (unattached) behaviour of the MGL editor and workbench MUST be unchanged.
- **FR-010**: The plan logic MUST be Qt-free and covered by core-only tests; no network.

### Key Entities

- **Plan view**: state, accepted plan text (attached), reference plan text and detach reason (detached).
- **Draft bundle**: JSON object `{"schema":"mg.studio.drafts/1","drafts":{"<key>":"<text>"}}`, keys such as
  `mgl.source` and `composer.session`, bounded size.
- **Compile request**: draft text, seed, base token, label.

## Success Criteria *(mandatory)*

- **SC-001**: In the automated matrix, 100% of manual edits after an attached plan produce a detached version whose
  score equals the edited score byte for byte.
- **SC-002**: 0 plan-driven actions change the score while the plan is detached.
- **SC-003**: A saved draft is restored byte-identical after reopen in 100% of test runs.
- **SC-004**: Existing MGL editor and workbench tests pass unchanged in legacy mode.

## Assumptions

- The existing compiler (`wb::loadPlan` / MG-159) is reused; no new compiler.
- Explicit patches (plan transactions derived from manual edits) are a non-goal here; detachment is the chosen branch.
- Periodic draft checkpoints (10 s) are MG-337+; this feature saves drafts on the person's action and on close.

## Non-goals

- Automatic re-attachment, plan inference from notes, three-way plan merge.
