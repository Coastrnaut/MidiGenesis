# Data model: MG-599 Panel help and empty states

## Help header (widget state, not stored)

| Field | Source | Notes |
|---|---|---|
| catalogueId | caller / installer | `dock:dockTracks`, `tab:dockComposer/brief`, ... |
| panelName, helpText | catalogue `name`, `help` | empty when the id is unknown (`known() == false`) |
| tabId, tabHelpText | current tab page property | `tab:<dock>/<mgTab or roleView>`; cleared when no tab |
| empty state | empty rule of the current target (tab if any, else dock) | reason text, action label, action command id |

## Empty rule

| Kind | Condition | Reason (status text) | Primary action |
|---|---|---|---|
| Never | - | (justification, not shown) | none |
| NoWorkspace | the window has no song workspace attached | "No song workspace is open, so there is nothing to show yet." | New song... (`actionNewSong`, else `actionOpen`) |
| NoNotes | the song has no notes | "The song has no notes yet." | Compose... (`actionCompose`) |
| NoLibrarySongs | the Library table has no rows | "No songs are stored on this computer yet." | New song... (`actionNewSong`, else `actionNew`) |

Rules: exactly one rule per catalogued panel id (test); at most one primary action; the button mirrors the command's
enabled state; reasons are not catalogue text.

## Owner resolution

Dock `X` in shell S: catalogue owner of `dock:X` (item or covering item, MG-598 `IaCatalogue::owner`). Studio 2.0
consolidated placeholder docks (MG-399) are skipped.
