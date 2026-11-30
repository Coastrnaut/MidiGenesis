# Feature Specification: MG-293 Composer workbench

**Feature Branch**: `worktree-agent-adff72121e9265460` (spec directory `293-mg-293-composer-workbench`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-293 Composer workbench: Add MGL plan view, agent proposals, tool browser, audition, compare, revise and approve in the native Qt studio. Reuse MGL transactions (track/chord/note locks, reviseChord refusing locked chords), the MCP musical tool registry list, the 20 role profiles, the independent critic, the studio undo stack and preview playback. Offline mock/algorithmic proposal sources only, never labelled as real models. Acceptance: end-to-end native Qt journey preserves undo and locks — offscreen test: load plan, proposal, compare, revise, approve, undo/redo; locked tracks/chords/notes never change; approval required before any change applies; undo restores exact prior state by hash. Research sources start at S140."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: What exactly is the "fingerprint" used for the exact-undo check? → A: The MGL project revision (`r1-` + SHA-256 of the canonical plan text and the full piece JSON), with the plan taken from the piece's stored plan; tests additionally compare the full piece JSON byte for byte.
- Q: Which roles author offline proposals, and what do they propose? → A: Four built-in roles, deterministic: harmony_specialist (revise the first unlocked harmony bar to its relative/dominant substitute), expression_specialist (velocity offset on the first unlocked engine-free or engine track), rhythm_specialist (regenerate one unlocked section of the first unlocked engine track with a new seed) and revision_specialist (one combined transaction of the first two). Each is skipped when no unlocked target exists. The independent critic contributes measured summaries in Compare, never proposals.
- Q: Is there a limit on proposals and on revise edits? → A: At most 8 proposals per generation; a proposal holds at most the MGL transaction limit (256 operations); revisions are limited to the fields listed in FR-011.
- Q: What does audition play, and is the speaker used in tests? → A: The whole current or candidate piece through the existing preview player in logical mode in tests (no audio device); in the app it uses the default output. Listening judgements are human-only and not claimed.
- Q: How does the workbench appear in the studio? → A: A dock panel "Composer workbench" created by the main window, with tabs Plan, Proposals (compare/revise/approve/audition), Tools and Roles; the main window change is limited to creating the dock and a View-menu toggle.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Review a role's proposal and approve it (Priority: P1)

A composer has a piece built from a musical plan open in the studio. They open the composer workbench, see the plan
(its sections, harmony, themes and tracks, with every lock marked) and ask the offline composer roles for proposals.
Each proposal names the role that made it, says honestly that it was produced offline (no model), explains its
intent in one sentence and lists its typed operations. Nothing in the piece changes until the composer selects a
proposal, inspects what it would change and presses Approve. Approval applies the whole proposal as one step that
Undo reverses exactly, and Redo re-applies exactly.

**Why this priority**: This is the core of the workbench and of the acceptance: human approval before any change,
locks never touched, exact undo.

**Independent Test**: offscreen, load a plan with a locked track, a locked chord and locked notes; generate
proposals; verify the piece fingerprint is unchanged after generating, selecting and comparing; approve; verify the
fingerprint changed and every locked track, chord and note is identical; undo and compare the fingerprint with the
one taken before approval; redo and compare with the one taken after approval.

**Acceptance Scenarios**:

1. **Given** a piece whose plan is loaded in the workbench, **When** proposals are generated, selected, compared or revised, **Then** the open piece and its plan are byte-identical to before (no change without approval).
2. **Given** a selected, previewed proposal, **When** the composer approves it, **Then** the piece and plan change exactly as previewed, as one undo step labelled with the proposal's role and title.
3. **Given** an approved proposal, **When** the composer undoes, **Then** the piece and plan fingerprint equals the fingerprint before approval; **When** they redo, **Then** it equals the fingerprint after approval.
4. **Given** locked tracks, locked notes and locked chords, **When** any proposal is approved, **Then** every locked item is identical before and after.
5. **Given** the piece changed after a proposal was previewed (edit, undo or another approval), **When** the composer presses Approve, **Then** the approval is refused as stale, nothing changes and a fresh preview is offered.

---

### User Story 2 - Compare and audition before deciding (Priority: P1)

The composer compares the current piece with the candidate a proposal would produce: which notes are added,
removed or modified, which chords, tracks, sections and plan paths change, and the independent critic's measured
summary for both versions side by side. They can audition either version through the studio's preview playback
(rendered offline; nothing is applied by auditioning).

**Why this priority**: Approval is only meaningful when the composer can see and hear what changes.

**Independent Test**: compare the workbench's reported difference with a direct, independent computation of the same
transaction on a copy; audition the candidate and check the player duration matches the candidate, while the open
piece stays unchanged.

**Acceptance Scenarios**:

1. **Given** a selected proposal, **When** the composer presses Compare, **Then** the workbench shows the counts and identities of changed notes, chords, tracks, sections and plan paths, and the critic summary for current and candidate.
2. **Given** a compared proposal, **When** the composer auditions "candidate" or "current", **Then** the preview player loads that version; the open piece is unchanged.
3. **Given** a proposal that would touch a locked item, **When** compared, **Then** it is shown as refused with the lock reason (code and message) and Approve stays disabled.

---

### User Story 3 - Revise a proposal (Priority: P2)

The composer adjusts a proposal before approving: change the chords of a revise-chord operation, the velocity or
transposition of a track adjustment, the seed of a phrase regeneration, or remove an operation. Every revision
invalidates the earlier preview; the revised proposal must be compared again before Approve is enabled. A revision
that targets a locked chord, track or note is refused at preview with the lock reason.

**Why this priority**: The scope names "revise"; it lets the composer keep control without hand-editing the plan.

**Independent Test**: revise a chord operation to target the locked bar and verify refusal with the locked-chord
code and an unchanged piece; revise it back to an unlocked bar with different chords, compare and approve; verify
the result equals an independent application of the revised transaction.

**Acceptance Scenarios**:

1. **Given** a previewed proposal, **When** it is revised, **Then** the preview is discarded and Approve is disabled until it is compared again.
2. **Given** a revision that targets a locked chord, **When** compared, **Then** it is refused with `mgl.tx.locked_chord` and nothing changes.
3. **Given** a revision that empties a proposal, **When** compared, **Then** it is refused as empty and nothing changes.

---

### User Story 4 - Browse the musical tools (Priority: P3)

The composer browses the musical tools the workbench and the local tool server expose: name, title, description,
side-effect class and capabilities, filterable by text. The browser is read-only; it never runs a tool that
changes the piece.

**Why this priority**: Transparency about what tools exist; not needed for the acceptance journey.

**Independent Test**: the browser lists exactly the built-in tool registry entries, sorted by name, and a text
filter narrows the list.

**Acceptance Scenarios**:

1. **Given** the workbench, **When** the tool browser is shown, **Then** it lists every built-in tool with its side-effect class.
2. **Given** a filter text, **When** typed, **Then** only tools whose name, title or description contains it remain.

---

### User Story 5 - See the plan and the roles (Priority: P3)

The workbench shows the current plan as canonical text and as an outline (sections, harmonies with lock ranges,
themes, tracks with lock marks), and lists the role profiles with their responsibilities so the composer knows
which roles can propose.

**Independent Test**: the plan view text equals the canonical text of the stored plan; the role list has one entry
per built-in role profile.

**Acceptance Scenarios**:

1. **Given** a piece built from a plan, **When** the workbench opens, **Then** the plan view shows that plan.
2. **Given** a piece without a stored plan, **When** the workbench opens, **Then** it says no plan is loaded and offers to load one; proposals are disabled.
3. **Given** an invalid plan text, **When** loaded, **Then** diagnostics are shown and nothing changes.

### Edge Cases

- A plan whose compiled piece is empty, or a plan with no unlocked material: the offline source returns no proposals and says why.
- Every track locked: track proposals are not generated; any revision targeting a locked track is refused.
- A proposal whose base revision differs from the piece (piece changed since generation): compare reports `mgl.tx.stale_revision`; regenerate is offered.
- Undo past the approval and then approve another proposal: redo history is discarded, as in the rest of the studio.
- Loading a plan is itself one undo step; undo of the load restores the previous piece exactly.
- Audition with no proposal compared: candidate audition is disabled; current audition works.
- A mock provider is never presented as a model: proposal provenance reads "offline algorithmic (no model)" in this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The workbench MUST show the plan of the open piece as canonical plan text and as an outline that marks locked tracks, locked chord bars and the number of locked notes per track.
- **FR-002**: The workbench MUST load a plan from text, validate it, show diagnostics on failure without any change, and on success replace the piece by the compiled plan as one undo step (compiled over the open piece when it holds locks, so locks are kept or the load is refused).
- **FR-003**: The plan MUST be stored with the piece so that undo and redo restore plan and piece together.
- **FR-004**: The workbench MUST obtain proposals from an offline, deterministic proposal source: one or more typed transactions authored by named built-in roles, each with title, rationale, provenance and the base revision it was prepared against; at most 8 proposals per generation, authored by harmony_specialist, expression_specialist, rhythm_specialist and revision_specialist (see Clarifications).
- **FR-005**: Proposal provenance MUST state it is offline algorithmic (no model); no proposal may be labelled as coming from a real model, and the workbench MUST make no network connection.
- **FR-006**: The offline source MUST NOT emit operations that target locked tracks, locked chord bars or sections holding locks; it MUST be deterministic for the same piece, plan and seed.
- **FR-007**: Generating, selecting, comparing, auditioning and revising MUST never change the open piece or its plan.
- **FR-008**: Compare MUST apply the proposal to a copy and report the semantic difference (notes added/removed/modified, chords changed, tracks changed, sections changed, plan paths) plus before/after revisions, or the refusal diagnostics (lock, stale revision, invalid operation).
- **FR-009**: Compare MUST show the independent critic's summary (finding count and top findings) for current and candidate.
- **FR-010**: Audition MUST load the current or the compared candidate into the preview player without changing the piece.
- **FR-011**: Revise MUST allow editing chords and bar of revise-chord operations, velocity offset, transpose, program and mute of track adjustments, seed of phrase regenerations, and removing an operation; any revision MUST discard the preview.
- **FR-012**: Approve MUST be enabled only when the selected proposal has a successful preview whose before-revision equals the current piece revision; otherwise it is refused with a stale-preview code and nothing changes.
- **FR-013**: Approve MUST apply the previewed transaction as exactly one undo step; the resulting piece MUST equal the previewed candidate byte for byte.
- **FR-014**: Undo after approval MUST restore the exact prior piece and plan (equal fingerprint); redo MUST restore the exact approved state.
- **FR-015**: Locked tracks (all properties and notes), locked notes and locked chords MUST be identical before and after every approval.
- **FR-016**: The tool browser MUST list the built-in musical tool registry (name, title, description, side effect, capabilities), sorted by name, with a text filter; it MUST NOT run tools.
- **FR-017**: The workbench MUST list the built-in role profiles (id, title, responsibilities, proposes changes).
- **FR-018**: Every interactive control MUST have an accessible name.
- **FR-019**: The workbench MUST be reachable from the studio as a dockable panel without changing existing studio behaviour.

### Key Entities

- **Workbench project**: the open piece plus its stored plan; fingerprinted by the plan-and-score revision.
- **Proposal**: id, role, title, rationale, provenance label, base revision, ordered typed operations.
- **Preview (comparison)**: proposal id and revision of the revised proposal, before/after revisions, semantic difference, candidate piece, critic summaries, or refusal diagnostics.
- **Approval**: the single undo step that replaces the piece by the previewed candidate.
- **Tool entry**: name, title, description, side effect, capabilities.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the end-to-end journey (load plan, proposals, compare, revise, approve, undo, redo), 100% of locked tracks, chords and notes are identical at every step.
- **SC-002**: 0 changes to the piece occur before approval across all non-approval actions (fingerprint compared after each action).
- **SC-003**: After undo the fingerprint equals the pre-approval fingerprint; after redo it equals the post-approval fingerprint (exact equality, 100% of runs).
- **SC-004**: Approving without a current preview is refused in 100% of attempts with no change.
- **SC-005**: Every proposal shown carries an offline provenance label; 0 proposals claim a model.
- **SC-006**: The tool browser lists 100% of built-in tools.
- **SC-007**: The workbench never opens a network connection (no networking component is used by it).

## Assumptions

- Proposals in this feature come only from the offline algorithmic source; provider-backed proposals are out of scope here (provider settings are MG-292) and would use the existing role contract later.
- The plan is stored with the piece as canonical plan text in the piece's metadata; pieces without it show "no plan".
- The preview player is used in logical mode in tests; speaker output is a human-only check and not part of this acceptance.
- Locks are set by the existing studio and plan mechanisms (track/note locks in the piece, chord locks in the plan); the workbench does not add new lock kinds.
- Non-goals: editing the plan text inside the workbench (MG-162 editor exists), running mutating tools from the browser, model calls, new metrics.
