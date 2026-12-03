# MG-609 native screenshots (Round 4)

Actual captures of the live studio on the native Windows platform (not offscreen), taken by
`tests/tools/screenshot_inventory` started through `scripts/screenshot_inventory.py capture` by the lead with the
owner's agreement. The run may have used Remote Desktop; the screen, DPI and `remote_session` fields of
`manifest.json` say what the capture saw.

- Round 4 pass: start screen, guided tour, Connect Claude, announced offline fallback, connection status, local model
  offer, the four Studio pages in both levels and three themes, Review sections, every Panels tab anchor, command
  palette, Settings window sections, AI activity, contextual AI actions, AI song flow, composer session and Roles role
  settings. Providers were mock only (scripted model list that refuses, scripted local detection, fake key held in
  memory); nothing was contacted.
- The MG-302 passes (classic and Studio 2.0 windows, docks and reachable dialogs) ran in the same capture.
- Every shot: name, size, SHA-256, window/state, theme and DPI in `manifest.json`; PNGs within the 5 MB budget are
  committed here, the rest are identified by hash only. Coverage against docs/round3/ux/inventory.json and
  docs/round4/ux/ia-catalogue.json gives a reason for everything not captured.
- Owner visual review: owner-pending (MG-609). No human or owner result is recorded here.

## How the run went (lead, 2026-12-03, second capture)
- Re-capture after the stale dock tab strip fix (aa2f8a9c, MainWindow::dropRetiredDockTabBars), with the owner's
  agreement in chat ("Yes, capture now"). Native Windows over Remote Desktop, same screen and DPI as the first run.
  Providers were mock only; nothing was contacted.
- Lead's spot check (not an owner review): the Create page (Simple, dark) no longer shows the floating "Cho..." /
  "Inspec..." strip or the ghost labels behind the Length row that the first capture (native-20261203T012311Z) showed.
- Owner visual review: owner-pending (MG-609).
