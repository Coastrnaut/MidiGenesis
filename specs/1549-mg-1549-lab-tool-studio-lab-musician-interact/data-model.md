# Data model: MG-1549

- `TransitionOptions { int windowBars = 1; }` (1..8; others refused by `transitionsWith` as
  `transitions.bad_window`).
- `BoundaryTransitions.windowBars` (1 by default); JSON `window_bars` only when != 1.
- Audition state in the panel: pending flag, click timer, last click-to-play ms, last audition status.
