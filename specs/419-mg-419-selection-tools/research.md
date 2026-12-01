# Research: MG-419 Selection tools

Full notes: docs/round3/research/selection-tools.md. Sources: S566, S567.

## Decision 1: Rectangle lasso and time range

- Decision: drag on empty space = rectangle; Alt+drag = time range (all pitches); notes inside the scope only.
- Rationale: DAW piano rolls select by dragging over notes or a timespan (S566).
- Alternatives: polygon lasso (non-goal); range only from the timeline.

## Decision 2: Windows modifier convention

- Decision: Shift extends (adds), Ctrl toggles (S567).
- Rationale: platform convention; Ctrl-toggle already exists (MG-414). S566's Shift-toggle differs; recorded.

## Decision 3: Visible count and keyboard cursor

- Decision: always-visible "N notes selected in M tracks" text (S567 recommends showing the number selected);
  keyboard note cursor with Ctrl+arrows, Shift to extend, Ctrl+Space toggle (S566 keyboard stepping).
- Alternatives: count only on hover; selection by keyboard only through Select all.
