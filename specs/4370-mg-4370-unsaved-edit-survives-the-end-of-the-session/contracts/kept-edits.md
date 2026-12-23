# Contract: kept edits (MG-4370)

## Core (`include/midigenesis/workspace/kept_edits.h`)

| Function | Does | Errors |
|---|---|---|
| `writeKeptEdit(folder, edit)` | writes the file; gives the edit an id when it has none | `ws.kept.write` |
| `readKeptEdits(folder, workspace)` | edits of this song, oldest first, and the names of unreadable files; writes nothing; no folder: nothing | none |
| `removeKeptEdit(folder, id)` | removes one file; a file that is gone is no error | `ws.kept.remove` |

## Shutdown (`shutdown.h`)

| After the last try to save | Hook `keepUnsaved` | Close recorded as normal | Report |
|---|---|---|---|
| nothing unsaved | not called | yes | as before |
| refused, dropped (no keep mode) | not called | yes | as before |
| refused, still unsaved | ok | yes | `editsKept`; "... kept in a file and offered when the song is opened again" |
| refused, still unsaved | fails or missing | **no** | `ws.shutdown.unsaved` |
| failed | ok | no | the store's error, and `editsKept` |
| failed | fails or missing | no | the store's error, then `ws.shutdown.unsaved` |

With `stopWhenTakenBack` (the person closes the window) a refusal still ends the sequence before all this.

## Studio: the offer

Title "Edits that were not saved". Text: "An earlier session of this song ended with edits that could not be saved."
Then: the names of the edits, "Kept: <local time>", "Reason: <words>", and one of

- "Put them back stores them as a new version. Undo takes them out again."
- "The song has other versions since then. Put them back stores the edits on a new branch; the song as it is now does not change."

and "Keep for later asks again when this song is opened the next time."

| Button | Object name | Effect | Status bar |
|---|---|---|---|
| Put them &back (default) | `keptPutBackButton` | FR-009 | "The edits are back: <names>." or "The edits are on the new branch <name>. The song shown did not change; Edit > Switch branch... shows them." |
| Save as a &file... | `keptSaveFileButton` | writes a recovery copy, asks again | the recovery copy's own words |
| &Keep for later (Escape, close) | `keptLaterButton` | nothing | "The edits are kept and offered again when this song is opened." |
| &Discard... | `keptDiscardButton` | asks again; default keeps | "The unsaved edits were discarded." |

A refused or failed put back: "The edits were not put back: <reason>. They are kept and offered again when this song is opened."

Unreadable file: "A kept edit could not be read and was left where it is: <file name>."

A window without questions: "<n> kept edit(s) of an earlier session wait; they are offered when the song is opened in the studio."
