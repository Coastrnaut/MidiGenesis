# Research: MG-584 Information architecture

No new external source was needed; decisions rest on sources already registered in Round 3 and on the current source
tree. MG-583 (onboarding research, parallel) may add sources S10xx later; this design does not depend on them.

## R1 Inventory to cover

- Decision: union of the committed MG-302 enumeration (`docs/round3/ux/inventory.json`, classic window: 9 menus, 77
  actions, 16 docks, 56 dialogs, 220 controls, 7 local shortcuts), the MG-309 static scan (`scripts/ux_gui_inventory.py`:
  106 actions, 27 docks over both shells) and the Studio 2.0 dock tabs read from source tables (17 AI composer tabs
  incl. Session and Workbench, 2 AI providers tabs, 9 Compare tabs, 12 Roles views).
- Rationale: the MG-302 enumeration covers the classic window only (it predates MG-395..MG-481 docks); the static scan
  finds Studio 2.0 actions and docks; neither lists dock tabs, which are where many Round 3 features live today.
- Alternatives: regenerate the MG-302 inventory with the Qt tool for Studio 2.0 (needs a build and changes a Round 3
  artifact; out of scope for a design feature); catalogue controls one by one (1,000 rows, no design value).

## R2 Navigation model

- Decision: two top-level tabs, Studio and Panels. Studio holds four task pages (Create, Edit, Arrange, Review);
  Panels anchors every panel in eight task groups. `Ctrl+0` toggles Studio and Panels (one key, one step), beside a
  visible two-tab bar; `Ctrl+1..4` open the four Studio pages. Switching changes the view only.
- Rationale: S382 (Live views share tracks; switching changes display only), S381 (progressive disclosure with an
  obvious path), S380 (recognition over recall; visible status), S723 (one way per task). `Ctrl+0` is not bound in
  the source tree or the key reference (searched 2026-12-01); `Ctrl+Tab` was avoided because Qt tab widgets and docks
  use it for their own tabs, and `Ctrl+Shift+P` because people know it as a command palette key.
- Alternatives: keep five workspaces (Analyze and History stay separate; rejected: review decisions are scattered over
  Compose, Analyze, History and three docks, MG-600 asks for one Review page); a single window with a Panels sidebar
  (rejected: owner asked for a second tab).

## R3 Home vocabulary and Panels groups

- Decision: home types studio, contextual, settings, panels, palette, retire. Panels groups (in order): Create and AI;
  Edit; Arrange and sound; Review and compare; AI roles; AI setup and cost; Song, files and history; Status and
  tasks.
- Rationale: groups follow the Studio pages, then the AI-only surfaces, then song-level and status surfaces, so a
  panel's group matches where it is used.

## R4 Primary items and the View menu rule

- Decision: an item is primary when a new user needs it for one of the five primary journeys (create with AI or
  offline, edit notes, arrange, review a proposal, save/export) or every session. Primary items must be homed on a
  Studio page, as a contextual panel of a page, or in Settings opened from the header.
- Rationale: plan acceptance "no primary task requires View > Panels"; MG-303 task analysis journeys.

## R5 Single source and rendering

- Decision: the JSON is edited by hand; the checker renders the Markdown and fails on a stale rendering.
- Rationale: one authority (S723 consistency; MG-309 used the opposite direction, a Markdown table parsed by the
  checker, which made the table hard to extend with structured homes).
