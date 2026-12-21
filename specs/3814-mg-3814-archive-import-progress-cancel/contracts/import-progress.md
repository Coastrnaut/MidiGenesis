# Contract: import progress (MG-3814)

- `importArchiveAsNewWorkspace(archive, target, databaseFile, open, limits, now, observer)`: the observer is optional.
  Errors as before, plus `ws.import.cancelled` ("the import was cancelled; nothing was created") after a stop answer. On
  any error neither the target nor a `.importing-*` / `.restoring-*` folder is left.
- `importStepText`: "Checking the archive", "Unpacking", "Checking the copy", "Reading every version", "Creating the song
  folder", "Finishing", "Done".
- Studio: File > Import Portable Archive as New Workspace opens the window "Import portable archive" (object
  `archiveImportProgress`, accessible name, step as text, percentage, Cancel). After Cancel the text is "Cancelling...".
  The result message for a cancelled import is "The import was cancelled. Nothing was created and the open song is
  unchanged."; all other messages are unchanged.
