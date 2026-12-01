# Research: MG-393 Workspace switcher

Sources S672, S673 (docs/research/sources.json); note docs/round3/research/workspace-switcher.md.

- Decision: one row of five one-word tabs under the header; the selected tab is shown by the tab bar's selection and
  its accessible state. Rationale: S672 (NN/g, Tabs Used Right) - few, clearly grouped views; more than one cue for
  the selected tab; short labels; a single row above the panel. Alternatives: drop-down selector (hides the options);
  one window per workspace (duplicates state).
- Decision: a bare QTabBar bound to the shared model, pages in a separate QStackedWidget owned by the shell.
  Rationale: S673 (QTabBar) - currentChanged, per-tab data and accessible tab names; the bar holds no pages, so the
  selection has one owner (the presentation model). Alternatives: QTabWidget owning pages (a second owner).
- Decision: Ctrl+1..Ctrl+5 and View > Workspaces as keyboard paths (MG-309 IA section 2); menu entries checkable and
  exclusive so the current workspace is also visible in the menu.
- Decision: per-user setting `shell/workspace`; unknown values fall back to Compose with a message. The saved value is
  applied before any switch is saved.
- Decision: host the classic timeline + roll as a second Edit tab rather than removing it, because Regenerate
  selection and the MG-520 key strip use them (no capability removed).
