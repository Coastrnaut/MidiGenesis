# Research: MG-397 Global project header

Sources S720, S721 (docs/research/sources.json); note docs/round3/research/project-header.md.

- Decision: one always-visible header row with song, branch, revision, save state and provider status as text.
  Rationale: S720 (NN/g, visibility of system status) - people need the current state to choose the next step and to
  know whether an action worked; hiding or silently changing state erodes trust. Alternatives: status bar only (S721
  notes status bars are easily overlooked and must not carry crucial information - a save failure is crucial, so it
  goes in the header with an action); a modal on every save (interrupts flow).
- Decision: concise text labels, tooltips with details, no colour-only state, "Saving..." gerund with ellipsis.
  Rationale: S721 (status bar text and icon guidelines). Alternative: icon-only badges (ambiguous, need tooltips).
- Decision: "Saved" only from a successful commit and always with the revision number; uncommitted states name the
  last saved revision as safe. Rationale: glossary and trust language (MG-310/MG-313) and the MG-337 tracker
  invariant. Alternative: reuse the MG-342 badge text, which reads a bare "Saved" for a token-less commit (ambiguous).
- Decision: provider kinds derived from registered profiles only (no probing). Rationale: offline default and no
  unintended network (constitution II). Alternative: live reachability checks (would contact endpoints).
