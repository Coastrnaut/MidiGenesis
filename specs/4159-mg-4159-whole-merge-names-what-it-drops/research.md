# Research: MG-4159

- **Decision**: fix in the staging, not in each caller. **Rationale**: the CLI (merge_action.cpp:138-150) and the window
  (merge_dialog.cpp:92-104) both build the scope; the MCP tools and the promotion call the same staging. One rule there
  covers all of them. **Alternatives**: set the flags in each caller (four places, easy to miss one again).
- **Decision**: settings follow MG-3563's song-wide rule (tempo, key, motifs): taken when only the other version changed
  them and the whole song is merged; named otherwise. **Rationale**: settings are song-wide, like tempo; the same reasons
  keep the report readable. **Alternatives**: a new conflict kind for settings (changes the conflict model, the window's
  rows and the answers; not needed to stop the silent loss).
- **Decision**: the metadata keys the merge keeps by its own rules are not settings. **Rationale**: engine records and
  preview sounds are per-track facts written by setTrackFacts (selective_merge.cpp:441-465); region locks have their own
  items (`region_lock:*`); `merge.numbers` is written by the merge; the plan copy and the project id are not song
  settings. Listing them would report false changes.
- **Decision**: `ws.merge.nothing_taken` maps to the refused exit code (7), like `ws.merge.conflicts`. **Rationale**:
  "nothing was written" is a refusal; scripts already treat 7 as "merge did not happen".
- **Evidence**: research RP-399 (28 of 28 songs: chord, energy and setting lost in a whole-song merge, exit 0, empty
  report; with `--bars 1-LAST` the setting still not named).
