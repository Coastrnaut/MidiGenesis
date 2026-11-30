# Research: MG-293 Composer workbench

No external source is needed (register feature map: "composer workbench is internal UI integration of existing
features"); no S140+ source was added. Decisions rest on the project's own contracts.

## D1 Where the plan lives across undo

- Decision: canonical MGL text in `Composition::metadata["mgl.plan"]`.
- Rationale: StudioDocument's undo history snapshots the whole composition, so storing the plan inside it makes
  undo/redo restore plan and piece atomically, with no second history to keep in sync; the file format already
  saves metadata.
- Alternatives: a parallel plan undo stack in the panel (two histories can diverge: rejected); recompiling the plan
  on undo (non-exact, loses locks: rejected).

## D2 Exactness oracle

- Decision: fingerprint = `mgl::revisionOf(Project{plan from metadata, composition})` (SHA-256), plus whole-JSON
  byte comparison in tests. Pieces without a stored plan use `"r1-noplan-" + SHA-256(toJson(c))`.
- Rationale: the revision is already the MG-159 optimistic-concurrency key; reusing it means a preview is valid
  exactly when the transaction engine would accept the base.

## D3 Approval gate

- Decision: Approve needs a preview whose before-revision equals the current fingerprint and whose transaction
  digest (SHA-256 of `transactionToJson`) equals the current (possibly revised) proposal; the candidate stored in the
  preview is applied with one `StudioDocument::apply`. Before applying, the lock digest of candidate and current
  must be equal (defence in depth over MG-159 refusals).
- Rationale: approving exactly what was compared; any revision or piece change makes the preview stale.

## D4 Offline proposals

- Decision: deterministic candidates per role, each trial-applied on a copy; only proposals that apply cleanly
  are offered. Harmony: replace one unlocked top-level harmony bar by a different chord list already used in the
  same progression. Expression: velocity offset -8 on the first unlocked track with notes. Rhythm: regenerate one
  section of the first unlocked engine track with seed+101. Revision specialist: combined harmony+expression.
- Rationale: trial application guarantees no proposal targets locked material and stays inside the plan's own
  harmonic vocabulary (no invented style content). Provenance uses `orch::Provenance` (Offline).

## D5 Critic in compare

- Decision: `orch::critique` with default options on current and candidate; summary = finding count and the first
  three finding texts; errors (e.g. empty score) shown as text.

## D6 Tool browser

- Decision: `mcp::builtinRegistry().tools()` read-only listing (name, title, description, side effect,
  capabilities) with a QLineEdit filter; never calls a tool. mg_gui links mg_mcp (pure C++, no network).

## D7 Audition

- Decision: `qt::PreviewPlayer::load(candidate or current)`; tests check duration and that the document is unchanged;
  `play(false)` (logical) in tests.
