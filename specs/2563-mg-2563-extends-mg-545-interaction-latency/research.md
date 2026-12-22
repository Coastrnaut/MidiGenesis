# Research: MG-2563

## R1 Zoom input
- Decision: QWheelEvent with Ctrl, angle delta +/-120 at the roll centre, through QCoreApplication::sendEvent; timed to the end of the roll's paintEvent (QWidget::render into an image, as the other rows). Effect: `zoomText()` / viewport zoom differs.
- Alternative: calling `zoomTime()` directly (rejected: shortcut call, MG-545 FR-002 "no fake benchmark"). MG-3081 measures the whole window frame budget; this row belongs to the per-interaction latency report and reuses the same real event.

## R2 Feedback vs durable
- Decision: add `kind` to every row; feedback = click_select, drag_preview, commit, zoom, undock, redock, store_ui_block; durable = durable_flush; core = hit_test_core. The checker allows `met` only on feedback rows.

## R3 Backends offscreen
- Decision: `decideBackend()` under QT_QPA_PLATFORM=offscreen normally yields software (no context); the accelerated entry is `measured: false` with the reason. Evidence runs on a desktop fill both.

## R4 Parity
- Decision: deliver a press/release at each probe point to the roll on each backend and compare the resulting selection (note id or empty). Probe list: visible note centres (cap 500) plus a 20 x 10 grid.

## R5 Undock/redock
- Decision: trigger `actionOpenEditorWindow`; sample ends at the first paintEvent of the AuxWindow's roll; redock = close the AuxWindow, sample ends at the next paint of the docked roll. Effect: AuxWindow visible / gone.

## R6 Schema
- Decision: `mg.interaction.latency.v3`; checker keeps v1/v2 rules unchanged (spec FR-007).
