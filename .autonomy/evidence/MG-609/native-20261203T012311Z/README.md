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

## How the run went (lead, 2026-12-03)
- The owner agreed in chat ("Yes, capture now"). The lead paused its gate so the capture ran alone, then ran it on the
  owner's computer over Remote Desktop (`remote_session: true`), native Windows, screen 1728x1084, logical DPI 96
  (device pixel ratio 1, physical DPI about 126). Qt 6.11.1.
- 289 shots, 0 errors, 0 blank; 135 PNGs committed within the 5 MB budget, the rest identified by SHA-256 in
  `manifest.json`. Round 4 catalogue: 107 of 137 items captured, 30 not captured, each with its recorded reason. The
  registry key `HKCU\Software\QtProject` was changed during the run and restored.
- Providers were mock only; nothing was contacted.
- Lead's spot check (not an owner review): the start screen and the Create page render readably. A layout defect was
  seen on the Create page (Simple, dark): a dock tab strip ("Cho..." / "Inspec...") floats over the middle of the page,
  and faint dock tab labels ("Arp..." / "AI com...") show through behind the Length row. It is recorded for the owner
  review and as a follow-up; it was not fixed in this run.
- Owner visual review: owner-pending (MG-609).
