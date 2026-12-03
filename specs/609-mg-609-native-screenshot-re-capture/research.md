# Research: Native screenshot re-capture (MG-609)

Repository research only (no external sources needed; the capture method is MG-302's, already researched there).

## R1 How to reach each Round 4 surface

- Decision: reuse the exact entry points of the MG-608 gate test (tests/gui/test_round4_accessibility_gate.cpp):
  `StudioShell::openStartScreen`, `composeAiButton()->click()`, `ConnectClaudeDialog::startConnect`,
  `LocalModelOfferDialog`, `ConnectionStatusIndicator`, `switchTo`, `showTopTab(Panels)` + `PanelsTab::open`,
  Ctrl+K / `MainWindow::commandPalette`, `actionSettings` + `settingsWindowFor`, `openGuidedTour`, `AiActivityButton`,
  `toolbarAiActions`, `ComposerSessionPanel::toolsCheck`, `actionShowRoleSettings` -> `RoleConfigPanel`.
- Rationale: those paths are proven to open each surface in a named state.
- Alternatives: constructing dialogs directly (loses real wiring); keyboard-driven navigation (MG-302 rule: no input).

## R2 Mocks without sockets

- Decision: `StudioAiConnection::setDetectRunner` with a scripted `LocalDetectResult` (Found with a mock model from
  `chooseOffer`-shaped facts, or NoServer) and `setModelsPortFactory` with a scripted failing `ClaudeModelsPort`
  (`isMock() == true`).
- Rationale: the MG-608 gate uses a loopback HTTP server; the screenshot tool must not open sockets (brief: no network).
- Alternatives: loopback mock server (opens a socket; rejected).

## R3 Dry-run without showing

- Decision: `--dry-run` forces `QT_QPA_PLATFORM=offscreen` before QApplication and refuses otherwise; `QWidget::grab`
  still renders to validate reachability, but nothing is written except plan.json.
- Rationale: walks the same code so the plan proves the capture can reach every state; offscreen pixels are never
  presented as native (no PNG written).
- Alternatives: a static plan table (does not prove reachability).

## R4 Coverage source for Round 4

- Decision: ia-catalogue.json items in shell studio2, not retired, kinds page/tab/panel/dock/dialog; menus/areas are
  summarized; actions excluded. Round 3 inventory docks/dialogs keep their MG-302 rows.
- Rationale: brief asks for "every page, tab and dialog"; panels and docks are the panel tabs' hosts.

## R5 Size budget

- Decision: keep 5 MB per evidence folder; Round 4 priority for the representative set: Round 4 dialogs and pages in
  three themes first, then sections/steps, then MG-302 states.
- Rationale: keeps git small; uncommitted PNGs stay identified by SHA-256.
