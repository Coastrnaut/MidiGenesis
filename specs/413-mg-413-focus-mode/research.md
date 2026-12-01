# Research: MG-413 Focus mode

Notes: docs/round3/research/focus-mode.md.

## Decision 1: Focus is the default; scope = active track

- Rationale: S426 (focus mode edits only the active clip), S500 (ghosts editable only by explicit option).
- Alternatives: edit any visible note under the pointer (rejected: acceptance).

## Decision 2: One gesture = one edit, committed on release

- Rationale: S502 (Qt undo framework: one command per user action; merging consecutive commands is an explicit
  mechanism, so per-move writes would need merging and still touch the document on every move). Round 3 rule:
  drag state is transient.
- Alternatives: apply on every move and merge undo commands (rejected: writes per pointer event).

## Decision 3: Make the mode and refusals visible

- Rationale: S504 (mode errors arise when users lose track of the active mode; show the mode with more than one cue
  and give constructive messages when input seems meant for another mode). The widget's accessible description and
  status text name the mode and the active track; a click on a context note explains how to edit it.
- Alternatives: silent no-op on context clicks (rejected: looks broken).

## Decision 4: Validate against the current scope at apply time

- Rationale: constitution (locks, scope and stale checks precede every mutation).
