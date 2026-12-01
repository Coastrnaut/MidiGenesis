# Research: MG-401 Command palette

Sources S725 (new), S380 (NN/g heuristics: recognition over recall), S490/S491 (Windows keyboard conventions, MG-527);
note docs/round3/research/command-palette.md.

- Decision: one keyboard-opened palette listing the actions the window can run, built from the same action objects as
  the menus. Rationale: S725 (Windows Terminal command palette) - a palette shows which actions can be run, opens by a
  configurable key binding and is driven by the action/key-binding definitions. Alternative: a separate command list
  (drifts from the menus).
- Decision: Ctrl+K. Rationale: IA (MG-309) names Ctrl+K for command search; it is free in the MG-527 map. Alternative:
  Ctrl+Shift+P (S725 default) - also free, but the IA decision stands; the key is rebindable through the MG-527 editor.
- Decision: show unavailable commands with a reason instead of hiding them. Rationale: acceptance "no unavailable
  command presented as executable" while keeping recognition (S380): the musician learns that a command exists and
  why it cannot run now. Alternative: hide unavailable commands (people search in vain).
- Decision: deterministic ranking without usage history. Rationale: stable keyboard tests and screen-reader order; no
  stored behavioural data.
