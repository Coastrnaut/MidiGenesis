# Studio 2.0 information architecture (MG-309)

Status: design, not built UI. Nothing here describes behaviour that exists today unless it says "today". Step
counts are design targets, not measurements; no usability study was run (owner decision: no participant study).
Every existing capability is placed in [capability-map.md](capability-map.md), checked by CTest `ux.capability_map`.
Terms follow the MG-310 glossary (docs/lab/engineering/rounds/round3/ux/glossary.md, the next feature in this series).

## 1. Model: one song, many views

The studio is one window over one open song. Five task workspaces and two presentation levels are views; none of
them owns music. They share:

- one song state, owned by the durable workspace service (AutoCreator section 5); no workspace keeps a copy of the
  score, plan, locks or track list;
- one selection (tracks, bars, notes, chords, proposal) visible in every view;
- one history (undo/redo, versions, branches) and one command dispatcher, so a command does the same thing from a
  menu, shortcut, button or command search;
- one transport (play position, loop, tempo/key/meter display).

Workspace and level switches change which panels are visible and where; they never change music, locks, revision,
draft/accepted state, selection or transport position (invariant for later implementation tests). This follows the
Live convention that its main views share tracks and switching changes display only (S382) and the consistency and
recognition heuristics (S380).

## 2. Global surface (every workspace)

### Global header

| Element | Source of truth | States shown | Notes |
|---|---|---|---|
| Song and version | workspace manifest, current branch name | song title; version name, or "Unnamed version" | Song menu: New, Open, Save copy, Export, Recent |
| Durable revision | last committed revision id | short revision label and the time it was saved | Only committed revisions are shown; never an in-memory state |
| Save state | storage service | Saved, Saving, Not saved, Save failed (MG-313 labels) | Save failed is sticky until resolved; never shows Saved before commit |
| Draft or accepted | branch and proposal status | Accepted, Draft, Proposal under review | Shown as text and icon, not colour alone (S388) |
| Provider and task status | task table | Offline, or counts of queued, running, waiting for review, failed, interrupted, uncertain | Actual counts only; no invented percentage or time estimate |
| Transport | shared transport | Play/Pause (Space), Stop (.), loop, position bar:beat | Same transport in every workspace |
| Tempo, key and meter | song at the playhead | tempo, key, meter | Click opens the inspector; read-only when locked |

Header controls are the AI-first route to otherwise Professional-only surfaces: provider status opens the Provider
studio and Models panel; task status opens the task list. Opening these views never sends anything to a provider.

### Menus, command search and keyboard

- The existing menus (File, Edit, Generate, Tools, Transport, View, Help) remain; every panel is listed under View,
  which is the guaranteed route to any Professional-only panel from the AI-first level.
- Command search (Ctrl+K) lists every action by its glossary label, including panels.
- Workspaces: Ctrl+1 Compose, Ctrl+2 Edit, Ctrl+3 Arrange, Ctrl+4 Analyze, Ctrl+5 History; workspace tabs under the
  header. Level switch: Ctrl+Shift+L and a labelled toggle in the header.
- Existing shortcuts are preserved (Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Z, Ctrl+Y, Ctrl+G, Ctrl+R, Space, period; generator
  Alt+P/K/B/A).
- Provider, credential, consent and budget surfaces stay in the Global surface; they are never part of the default
  AI-first view and never open automatically.

### Layout persistence

Each workspace and level has a saved panel layout (View > Save layout today). Panels keep their current object names
as stable identities because Qt layout state identifies docks by object name and refuses mismatched versions (S383);
renaming a panel requires a capability-map change and a layout version bump. A layout is a view preference, never
part of the song's music.

## 3. Workspaces

Regions: header (top), left, centre, right, bottom. Professional-level additions are marked (P).

### Compose workspace

- Purpose: describe the song and get material: brief, plan, generation, proposals, alternatives, AI sessions.
- Primary tasks: create a song from a brief; review the plan; start, pause or cancel a session; compare a proposal
  with the song and approve or reject it; keep alternatives.
- Regions: centre = Create song brief and plan preview (AI-first) or plan outline with track x section progress map;
  right = Workbench (proposals, compare, approve) and Session panel; bottom = Alternatives (variations);
  (P) right tabs = MGL editor, Generators catalog, Revise group.
- Entry: Ctrl+1, Generate menu, Ctrl+G opens Create song.

### Edit workspace

- Purpose: change notes and chords directly.
- Primary tasks: choose the active track, edit notes in the piano roll, regenerate a selection, lock and unlock.
- Regions: left = Tracks; centre = piano roll (layered roll in later features); right (P) = inspector with Chords;
  bottom (P) = velocity and controller lanes.
- Entry: Ctrl+2; double-click a track or a bar elsewhere.

### Arrange workspace

- Purpose: shape sections, instruments and sound.
- Primary tasks: arrange sections on the timeline, choose instruments, preview sound, set audio backend.
- Regions: centre = arrangement timeline (P) above the roll; left = Tracks; bottom = Sound (instrument preview).
- Entry: Ctrl+3.

### Analyze workspace

- Purpose: understand the song with symbolic metrics and reference information.
- Primary tasks: read quality metrics and findings linked to bars; (P) evaluation plots and exports; (P) musical
  tools and role profiles reference.
- Regions: centre = Quality (AI-first Review step); (P) Evaluation tab; (P) Tools and roles tab.
- Metrics are explained estimates and are reported separately from taste or listening (constitution VI).
- Entry: Ctrl+4.

### History workspace

- Purpose: see and restore what happened: undo steps, versions, branches, alternatives kept, recovery.
- Primary tasks: undo/redo, open the library of songs, restore a version as a new revision, inspect recovery.
- Regions: centre = history list (undo steps today; revision graph in later features); right = Library; recovery
  browser when a journal or interrupted task exists (MG-311 recovery wireframe).
- Entry: Ctrl+5; the recovery prompt on start.

## 4. Presentation levels

### AI-first level

Default for new users. Compose shows the guided flow: Create song, prompt and musical settings, preview plan,
progress (actual task states), listen, review, export (AutoCreator section 4). Edit shows the active track roll
without lanes; Analyze shows Quality; History shows undo and versions. Advanced panels are not shown but remain one
View-menu or command-search action away (progressive disclosure with an obvious path to secondary features, S381).

### Professional level

Adds the arrangement timeline above the layered piano roll, the left track list, the right inspector/composer
tabs (MGL editor, Generators, Chords, Revise), bottom velocity/controller lanes, evaluation plots and tools
reference. Switching level changes visibility only; every capability exists in both levels.

## 5. Error states and data ownership

- Save, network and task problems appear in the header (save state, task counts) and in a banner that says what is
  safe, what is not saved and what to do (MG-313). Modal dialogs only when work is blocked (consent, unsaved close).
- The song (music, plan, locks, versions, decisions) belongs to the project workspace and the user, never to a
  provider. Panels display it; they do not store it. Library and layouts are rebuildable view data.

## 6. Non-goals

- No GUI implementation, no removed feature, no renamed object in this feature.
- No claim that the layout is usable or faster; step counts are targets to be checked by later automated
  click-path tests and an optional owner walkthrough.

## 7. Sources and decisions

| Decision | Basis |
|---|---|
| Workspaces are views over one song, switch by keyboard and selector | S382, AutoCreator section 4 |
| AI-first default with obvious path to advanced panels, at most 3 steps | S381 |
| Consistent labels, recognition over recall, visible status | S380 |
| Stable object names for panels and layouts | S383 |
| Colour never the only cue for draft/accepted and status | S388 |

Research: [the feature's research page](../../../../../../specs/309-mg-309-information-architecture/research.md).
