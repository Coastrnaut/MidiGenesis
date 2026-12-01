# Research: MG-328 MGL bridge

Sources: S522 (Language Server Protocol 3.17, text document synchronization). Note:
docs/round3/research/mg-328-mgl-bridge.md. Design basis: ADR R3-0001 "Commit path".

- Decision: the editor's unsaved text is owned by the editor and stored only as a draft; the accepted plan changes only
  on an explicit compile. Rationale: S522 - once a document is opened the client owns its content and the server must
  not read the truth from disk; versions increase with every change including undo/redo, so a consumer can tell
  draft content from saved content. Alternative: compile on every keystroke (rejected: destructive, noisy history).
- Decision: a manual edit detaches the plan and removes the score's plan mirror in the same version. Rationale: one
  authority (envelope); the MG-293 workbench recompiles from the mirror, so leaving it would allow destructive
  recompiles. Alternative: explicit patches (deferred: requires deriving MGL patches from arbitrary edits).
- Decision: reuse `orch::wb::loadPlan` (MG-159 compiler with base locks) for compilePlan. Rationale: ADR "no new music
  compiler"; identical behaviour to the workbench and editor. Alternative: call `mgl::compile` directly (duplicates
  lock-base logic).
- Decision: drafts in a JSON bundle keyed by purpose inside the MG-322 checkpoint draft. Rationale: one latest
  checkpoint per branch; several panels (MGL editor, composer session MG-330) need drafts. Alternative: one checkpoint
  per panel (later checkpoints would hide earlier drafts).
