# Research notes: MG-309 Information architecture

Sources are registered in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md (S380..S383; Round 3
range S380..S399). Claims are paraphrased; verification level is recorded per source. These are design inputs, not
evidence that the resulting layout is usable.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S380 Nielsen, 10 usability heuristics | Visible status, users' language, consistency, recognition over recall, clear recovery | One command set and one label per capability; status always in the header | Per-panel ad hoc controls (today's duplicates) | Capability map: one primary row per capability, duplicates marked as aliases |
| S381 Nielsen, Progressive disclosure | Primary features first, obvious route to secondary ones, two levels preferred | AI-first default level; Professional panels one View-menu or command-search step away; max 3 steps | Single dense professional layout; wizard-only UI | Checker rejects Professional rows without an AI-first route and steps > 3 |
| S382 Ableton Live 12 manual, Live Concepts | Two main views over the same tracks; switching changes display only; keyboard and selector switching | Workspaces are views over one song; Ctrl+1..5 | Separate documents per mode; modal mode switch that reloads | IA invariant: switching never changes music, locks, revision, selection or transport (later GUI tests) |
| S383 Qt QMainWindow reference | Dock layout state keyed by unique object names and a version | Keep dock object names stable; layout per workspace/level with a version | Rename docks for new IA (breaks saved layouts) | Checker treats object names as identity: renames show as orphan + stale |

## Current-state findings (from source at de63700)

- 235 named objects: 23 actions, 14 docks, 1 window, 196 controls, 1 dynamic family (`generatorParam_*`); plus 6
  unnamed dialogs (open, save, export folder, unsaved changes, recovery, about) and 7 menus.
- 14 docks sit in three areas: left (Tracks), right (Chords plus one tab group of 7: Models, Library, MGL plan,
  Generators, Composer session, Provider studio, Composer workbench) and bottom (one tab group of 5: Quality,
  Variations, Jobs, Evaluation, Instrument preview); the right tab group mixes
  composition, catalog, provider and library panels, which the IA splits by task.
- Duplicated provider controls between the Models dock and the Provider studio (limits, key file, accounts, status).
- New replaces the song as one undoable step without an unsaved-changes prompt (to be reviewed by MG-302/MG-313).

## Limits and divergence

- MG-302..MG-308 (inventory, task analysis, guideline and accessibility research) run concurrently; this feature
  enumerates the source itself. The checker cross-checks the MG-302 inventory JSON automatically once merged.
- No participant study or click measurement was performed; steps are targets.
