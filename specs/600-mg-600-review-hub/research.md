# Research: MG-600 Review hub

No new external source was needed: the layout and rules come from the MG-584 design
(`docs/round4/ux/information-architecture.md` section 3 "Review") and the MG-583 decisions
(`docs/round4/research/onboarding-and-ia.md`), which cite S380 (heuristics), S381 (progressive disclosure), S382 (views
over one set of tracks) and S723 (consistency).

## D1. Host existing widgets by moving them, never copying

- Decision: the hub reparents the existing review widgets into its view tabs; a view taken elsewhere leaves a "Shown in
  the Panels tab" placeholder with "Show here".
- Rationale: owner decision 2026-12-02 (a panel opened in the Panels tab moves there); MG-399 already moves dock
  contents into merged tabs (state kept by Qt reparenting); one durable workspace, no second live copy.
- Alternatives: second live copies (doubles widgets and refresh paths, rejected by the owner); steering to the docks
  (keeps the scattering the feature removes).

## D2. Step definition and measurement

- Decision: a step is one activation that changes what is shown (section choice, view choice or command). Measured by
  the Qt test with key presses only from a freshly opened hub.
- Rationale: matches the MG-584 target "every review action within 2 steps of opening Review"; selecting an item to act
  on is choosing the target, not navigating (spec assumption).
- Alternatives: counting every key press including Tab (penalises screen-reader linear navigation which has its own
  path; kept as an extra check that Tab reaches each control).

## D3. Keys

- Decision: Alt+1..Alt+7 choose sections (window-wide only while the hub is visible: `Qt::WidgetWithChildrenShortcut`
  on the hub); plain letter keys run actions while the section's action bar has focus.
- Rationale: Alt+digit is unused by the menu bar mnemonics; plain letters inside a focused bar cannot clash with menu
  mnemonics (Qt resolves ambiguous shortcuts by firing none).
- Alternatives: Alt+letter per action (clashes with File/Edit/View mnemonics); digits per action (limited to 10, History
  and Compare have 11).

## D4. Commands, not copies

- Decision: actions of kind `command` trigger the window's existing `QAction` found by object name; the button mirrors
  its enabled state and tooltip.
- Rationale: FR-004; the confirmations and lock/stale checks stay where they are.
