# Research: MG-541 Accessibility gate

## Decision 1: Space presses the focused button application-wide
- **Decision**: One application event filter accepts the Space shortcut override for a focused, enabled button.
- **Rationale**: Windows keyboard guidance: Space and Enter activate the focused control (S780); a window shortcut on
  Space must not take that away. Found by MG-539's test.
- **Alternatives**: Moving Play/Pause off Space (rejected: Space is the DAW convention and MG-527 binding); per-page
  filters (rejected: misses dialogs and docks).

## Decision 2: Trap scan by synthetic Tab/Shift+Tab per control
- **Decision**: Focus each control and require Tab and Shift+Tab to move focus (WCAG 2.1.2 as a design target, S781).
- **Alternatives**: Following the whole tab chain only (rejected: a trap off the chain is missed).

## Decision 3: Claims checker shared with MG-540
- **Decision**: Reuse the MG-540 claim patterns across docs and user-visible strings.
- **Rationale**: One definition of an unsupported claim (constitution VI); S410 states WCAG is a design target here.
