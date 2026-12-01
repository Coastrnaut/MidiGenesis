# Research: MG-412 Ghost notes

Notes: docs/round3/research/ghost-notes.md.

## Decision 1: Ghosts are never editable in focus mode

- Decision: focus hit testing returns active-layer candidates only; inspection marks ghosts context and not editable.
- Rationale: S426 (focus: only the active clip is edited, others grey context); S500 (ghost notes are shown from other
  channels; editing them is an explicit opt-in, and a dedicated gesture switches to the owning channel).
- Alternatives: an "editable ghosts" option in focus mode (rejected: conflicts with the acceptance criterion; explicit
  multi-track editing in MG-414 covers the need with a visible scope).

## Decision 2: Optional dimming with a visibility floor

- Decision: `dimGhosts` on by default, opacity `ghostAlpha` (96) clamped to >= 48.
- Rationale: S500 shows per-channel ghost visibility controls; dimming is a preference; a floor keeps context visible.
- Alternatives: hide ghosts entirely when dimmed off (that is layer visibility, MG-409).

## Decision 3: Separate outline pass

- Decision: ghost outlines drawn after all ghost fills.
- Rationale: with per-note fill+outline, a later ghost's fill covers an earlier ghost's outline (even translucent fills
  wash it out); a separate pass keeps every outline crisp in overlaps.
- Alternatives: per-pixel blending modes (backend-specific), hatch overlays at overlaps (needs overlap computation).
