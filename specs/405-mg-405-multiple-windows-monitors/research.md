# Research: MG-405 Multiple windows/monitors

Sources S766, S767; note docs/round3/research/mg-405-multiple-windows.md.

- Decision: auxiliary windows are views (presentation model) editing through the one document. Rationale:
  autocreator.md section 4 (one project, transport, selection, history; no duplicated canonical score).
- Decision: placement rule keeps a saved rectangle only while its title strip is on a current work area; else the
  most-overlapped or primary monitor. Rationale: S766 (check saved positions; primary when the monitor is gone; work
  area), S767 (available geometry excludes the task bar).
- Decision: at most two windows of each kind. Rationale: bounded resources and focus order; two monitors is the
  common case. Alternatives: unlimited windows.
