# Research: MG-395 Professional mode

Sources S676, S677 (docs/research/sources.json); S383 (QMainWindow layouts by object name); note
docs/round3/research/professional-mode.md.

- Decision: keep every panel as the same dock object and only change visibility per workspace and level.
  Rationale: S676 (QDockWidget) - docks can be shown, closed, floated and toggled by action; S383 - main-window state is
  identified by dock object names, so stable names keep saved layouts valid. Alternatives: rebuilding panels per
  workspace (duplicated state, breaks the one-owner rule).
- Decision: a complete default layout per workspace and level, optional saved arrangement, and reset.
  Rationale: S677 (NN/g customization) - customization costs effort and many people never customise, so it must build
  on a good default. Alternatives: an empty layout to assemble; a single fixed layout.
- Decision: level switch is view state only (MG-392 invariant); no document is created or reloaded.
- Decision: layout state versioned (392); a mismatching saved state is ignored and the default applied.
