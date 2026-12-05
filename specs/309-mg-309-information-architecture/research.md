# Research: MG-309 Information architecture

## R1 Current capability inventory (source of truth: code at de63700)

- Decision: enumerate from `src/gui/*.cpp` text: `setObjectName` literals plus helper literals (`dock`, `act` in mainwindow.cpp; `makeTable`/`button` in composer_session.cpp and generator_browser.cpp; `named` in composer_workbench.cpp, instrument_preview.cpp, provider_studio.cpp; `button` in mgl_editor.cpp; `spin` in panels.cpp). Result: 235 named objects (23 actions, 14 docks, 1 window, 196 controls, 1 family `generatorParam_*`), 0 unknown naming sites.
- Rationale: the lead asked for a checker against actions/docks/objectNames found in src/gui; object names are also what `QMainWindow::saveState` keys docks by (S383), so they are the stable identity a later shell must keep.
- Alternatives: runtime enumeration via an offscreen MainWindow dump tool (more exact for unnamed widgets, but needs a Qt build and duplicates MG-302's inventory); manual list (drifts).

## R2 Workspaces and levels

- Decision: five task workspaces (Compose, Edit, Arrange, Analyze, History) as views over one song, plus a Global surface (header, transport, menus, settings); two presentation levels with AI-first default.
- Rationale: AutoCreator section 4 (approved); Ableton Live keeps Session and Arrangement as two views over the same tracks and switching changes display only (S382); progressive disclosure with an obvious path to secondary features and at most two levels (S381); recognition rather than recall and consistency (S380).
- Alternatives: one workspace per dock (too many, hides relationships); mode-specific copies of the score (forbidden by the single-source rule).

## R3 Discovery depth

- Decision: max 3 steps from AI-first default (e.g. level switch → workspace → panel); 0 = always visible.
- Rationale: S381 recommends two disclosure levels; a workspace switch plus panel is the third step. Targets are design targets only.

## R4 Layout persistence

- Decision: dock object names are kept stable (renaming requires a map migration row) because `saveState/restoreState` identify docks by objectName and reject mismatched versions (S383).

## R5 MG-302 cross-check

- Decision: optional `docs/round3/ux/*inventory*.json`, recursive `objectName` keys; skip message when absent. Divergence recorded: MG-302 is produced concurrently by another agent.
