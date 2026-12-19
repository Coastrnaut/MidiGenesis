# Research: palette synonyms and target

- **Decision**: synonyms live in the existing alias table. **Rationale**: one place, already checked for lower case and
  known ids; panel entries already inherit the aliases of their commands. **Alternatives**: a second synonym table.
- **Decision**: the target line is built in Qt-free code. **Rationale**: testable without Qt; the GUI only shows it.
- **Decision**: status line, not a tooltip. **Rationale**: the status label is already read by screen readers and is
  visible without a mouse.
