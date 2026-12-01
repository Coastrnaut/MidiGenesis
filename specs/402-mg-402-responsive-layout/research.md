# Research: MG-402 Responsive layout

Sources S760, S761 (docs/research/sources.json); note docs/round3/research/mg-402-responsive-layout.md.

- Decision: the Edit page parts share one vertical splitter; the roll is not collapsible and keeps its minimum; the
  strip and lanes may be dragged to zero. Rationale: S760 (Qt 6 QSplitter, Detailed Description and
  childrenCollapsible): children resize between minimum hint and maximum, collapsible children can reach zero,
  `restoreState` checks only format and version, so saved state is a trusted view preference and failure keeps the
  default. Alternatives: fixed heights (current; wastes room at 720 px), a dock per lane (more chrome).
- Decision: design for the window, not the screen, in logical (effective) pixels; 1280x720 logical is the smallest
  guaranteed size, and smaller windows fold panel areas instead of clipping. Rationale: S761 (Microsoft, Screen sizes
  and breakpoints): design for a few width classes of the app window in effective pixels; at scale 150%/200% the
  same logical layout applies. Alternatives: a minimum window size of 1280x720 (rejected: blocks snapping a window to
  half a 1920 screen).
- Decision: fold areas, never remove panels; unfold restores exactly the previous set. Rationale: autocreator.md
  section 4 ("no feature removed by hiding docks"); S676 (dock layouts keyed by object name).
- Decision: keys Ctrl+F7/F8/F9/F11; Ctrl+Alt+arrows rejected (roll edge resizing, AltGr).
