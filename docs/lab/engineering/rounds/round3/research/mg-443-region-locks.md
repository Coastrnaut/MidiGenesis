# MG-443 Region locks: research notes

Round 3 research note. One new source (S621) and one registered source (S620) inform MG-443; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S621 | Fender, Studio Pro manual: Lock Tracks or Events | Track Lock; Event Lock; how locks are shown; what remains allowed | A track lock blocks adding, deleting, recording, pasting and arranger moves but not mute/solo/rename; event locks block time moves or content edits; locks show as icons; locking is undoable. | A lock blocks content changes, not playback or mixing, and is shown with a non-colour cue; lock changes are ordinary undo steps. | Separate time and edit locks per region (deferred); hiding locked material (rejected). | `core.region_locks` boundary matrix; `test_region_lock_panel` |
| S620 | Apple, Logic Pro X 10.4: Edit arrangement markers | Locked tracks note | Locked tracks must be unlocked before arrangement edits. | Bulk rearrangement (MG-437/442) must stop at a region lock rather than bypass it. | Skipping locked material silently (rejected). | `core.region_locks` MG-442 adaptation reports `region:rl1` |

Decisions without an external source:

- One shared check: `orch::lockViolations` / `lockSummaryOf` are extended, so every versioned change and every agent,
  workbench, composer-session, assistant and arrangement path enforces region locks without a second checker.
- Half-open tick ranges; notes protected by their sounding interval (a note ending exactly at the start or starting
  exactly at the end is outside).
- Storage in the song's metadata, written only when non-empty, so existing hashes are unchanged.

Limitations:

- Tempo and metre changes are not region-protected.
- In legacy mode (no workspace) direct manual edits are not version-checked; agent and arrangement paths are.
- No user study; automated tests only.
