# Feature Specification: MG-159 MGL patches

**Feature Branch**: `worktree-agent-a9d2d4b6b5aacb7bc` (spec directory `159-mg-159-mgl-patches`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-159 MGL patches: Typed operations for replace motif, revise chord, regenerate phrase and adjust track. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Transactional patch, optimistic revision check, rollback and lock preservation. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers (offline core code).

- Q: What exactly does each operation change? → A: `replace_motif {theme, motif + rhythm | intervals + rhythm}`
  replaces the theme's material in the plan (clearing `from`/`transforms`), then for every track that states the theme
  without an engine, the notes inside that track's active sections are replaced by those of a fresh compile of the new plan.
  `revise_chord {harmony, bar, chords[]}` replaces one expanded harmony bar (bar 1-based over the progression; a bar
  inside a repeat group is refused, `mgl.tx.bar_range`) and rewrites the score chords from the new plan (locked chords must be
  reproduced). `regenerate_phrase {track, section | from..to, seed}` re-runs the track's engine for that section (or MGL bar
  range inside its active sections) with the explicit seed and replaces the unlocked notes starting inside the region.
  `adjust_track {track, program?, channel?, engine?, mute?, transpose?, velocity_offset?}` changes plan and score properties;
  transpose and velocity offset apply to unlocked notes (transpose out of 0..127 is refused, velocity is clamped to 1..127);
  `engine` only relabels and sets the plan engine (regenerate to hear it); `mute` is score-only.
- Q: What is a revision and how is it checked? → A: `r1-` + SHA-256 of the canonical plan JSON, a newline and the
  canonical composition JSON. Every patch names `base_revision`; a mismatch is refused with `mgl.tx.stale_revision` naming
  both revisions. Undo needs the project to be at the receipt's `after` revision.
- Q: How are locks honoured? → A: Locked track: every operation that would touch it is refused (`mgl.tx.locked_track`),
  including mute and relabel. Locked section overlapping a regenerate/replace region: `mgl.tx.locked_section`. Locked chord
  not reproduced by a revised harmony: `mgl.tx.locked_chord`. Locked notes are never moved, removed or changed; regenerated
  notes of the same pitch overlapping them are dropped. Patch (MG-155) directives in the plan keep their own lock rules.
- Q: What is atomic and what is reported? → A: All operations run on copies in order (later operations see earlier
  results); any error returns the unchanged project, the failing operation's index in the path (`/ops/i`), and no new
  revision. On success: new revision, diff (notes added/removed/modified by id; chord changes; track and section property
  changes; changed plan JSON pointers, at most 1000) and an undo snapshot. Plan validity is re-checked after every operation
  (`mgl.tx.invalid_plan`), and the plan timeline must equal the score time map (`mgl.tx.timeline_mismatch`).
- Q: What is the JSON form and its limits? → A: `{"mgl_patch": 1, "base_revision": string, "ops": [op ≥1, ≤256]}`, closed
  objects, codes `mgl.tx.schema.*` (json_parse, not_object, version, unknown_field, missing_field, type, empty, too_many_ops);
  input ≤ 1 MiB. No I/O, no network.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Apply typed musical edits as one transaction (Priority: P1)

A composer or an assistant edits a project (the MGL plan together with its compiled composition) with a few musical
operations at once: replace a theme's motif, revise the chords of a harmony bar, regenerate one track's phrase in a
section with a new seed, or adjust a track (program, channel, engine label, mute, transposition, velocity). Either every
operation in the patch takes effect, or none does.

**Why this priority**: The acceptance criterion is a transactional patch.

**Independent Test**: Apply patches of 1..4 operations to a compiled reference project; check the plan and composition
changes against hand-computed expectations; make the last operation fail and check that nothing changed.

**Acceptance Scenarios**:

1. **Given** a compiled project, **When** a patch with a motif replacement is applied, **Then** the plan's theme changes and the notes of the tracks stating that theme are re-tiled exactly; other tracks are unchanged.
2. **Given** a patch whose third operation is invalid, **When** applied, **Then** the project is byte-identical to before and the diagnostic names the operation.

---

### User Story 2 - Optimistic revision check (Priority: P1)

Every patch names the project revision it was prepared against. If the project changed in the meantime, the patch is
refused, so concurrent editors (people or assistants) never overwrite each other.

**Why this priority**: Named acceptance criterion.

**Independent Test**: Prepare a patch, change the project, apply the patch → refused with the current revision reported.

---

### User Story 3 - Locks are preserved (Priority: P1)

Locked tracks, sections, chords and notes are never changed by a patch; an operation that would change them is refused with
a typed reason and the whole patch rolls back.

**Why this priority**: Named acceptance criterion and project hard rule.

**Independent Test**: For each operation kind and each lock kind, build a conflicting patch; check refusal and that the
project is unchanged; check that non-conflicting patches keep locked material byte-identical.

---

### User Story 4 - Diff and undo (Priority: P2)

After a patch the user sees what changed (notes added/removed/modified, chords, tracks, plan fields) and can undo it
exactly, as long as nothing else changed since.

**Why this priority**: Rollback in scope; the diff is reused by preview (MG-160) and the CLI (MG-161).

**Independent Test**: Apply, check the diff against expectations, undo, compare with the original byte for byte; undo
after a further change is refused.

### Edge Cases

- Empty patch; unknown theme, harmony, track or section; harmony bar out of range; chords that do not divide the bar.
- Regenerating a section the track does not play in; regenerating a track without an engine.
- Transposition out of MIDI range; velocity adjustments clamped or refused.
- Patches given as JSON with unknown fields, wrong types or a missing revision.
- A patch prepared against an older revision; undo after a later change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST support the typed operations replace motif, revise chord, regenerate phrase and adjust track on a project (plan + composition).
- **FR-002**: A patch MUST apply all its operations or none; on failure the project is unchanged and a diagnostic names the failing operation.
- **FR-003**: A patch MUST carry the base revision; a mismatch with the current project revision MUST be refused.
- **FR-004**: Locked tracks, sections, chords and notes MUST be preserved exactly; conflicting operations MUST be refused with typed codes.
- **FR-005**: A successful patch MUST return the new revision, a semantic diff and an undo record; undo MUST restore the previous project exactly when the project is still at the patch's resulting revision.
- **FR-006**: Patches MUST be loadable from a strict, versioned JSON form with located diagnostics.
- **FR-007**: Operations MUST be deterministic (explicit seeds), bounded, and perform no file, network or process access; available in the core-only build.
- **FR-008**: Existing fixtures, canonical JSON, diagnostics and historical gates MUST remain unchanged.

### Key Entities

- **Project**: an MGL plan and its compiled composition.
- **Revision**: a content fingerprint of the project.
- **Patch (transaction)**: base revision + ordered typed operations.
- **Receipt**: before/after revisions, diff, undo snapshot, diagnostics.
- **Diff**: added/removed/modified notes, chord, track and plan changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each operation kind matches hand-computed expectations on a fixture project.
- **SC-002**: 100% of failing patches (including seeded random failures in any position) leave the project byte-identical.
- **SC-003**: 100% of stale-revision patches and stale undos are refused.
- **SC-004**: 100% of lock-conflicting patches are refused; locked material is byte-identical after every successful patch.
- **SC-005**: Undo restores the project byte for byte in 100% of cases.
- **SC-006**: All historical tests remain green in Debug, Release and core-only builds.

## Assumptions

- The project's composition is the compiled form of its plan (MG-157); operations recompute what they change with the compiler's rules.
- Non-goals: merging concurrent patches, persistent history on disk, text (MGL) syntax for transactions, user interface (MG-162).
