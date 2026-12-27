# Contract: edits taken back

## Core (`midigenesis/workspace/autosave.h`)

- `FlushResult::takenBack`: names of the edits taken back, oldest first; filled only with the outcome `Refused`.
- `refusalReason(error)`: "the song was changed elsewhere" (`ws.service.stale`), "the song folder is open for reading only"
  (`ws.service.read_only`), otherwise the message of the error.
- `takenBackText(result)`: empty when nothing was taken back, otherwise

```text
Taken back: Move note; Change chord. Reason: the song was changed elsewhere.
```

  The names take at most 300 characters and end with " (+N more)" when some are left out.
- `EditAutosave::finishAsync` with `ws.bridge.noop`: newer edits stay waiting and the delay is armed.

## Studio

- `StudioDocument::editsTakenBack(QString text)`: once per refused store, wherever it comes up; not for an edit whose refusal
  goes back to its caller.
- `StudioDocument::undoRefused(QString text)`: "Nothing was undone: <reason>." or "Nothing was redone: <reason>."
- `MainWindow` shows both texts in the status bar; the list of notices keeps them.
- Closing the window: when waiting edits are refused, the notice ends with "The window stays open; close it again to leave.", and
  the window does so. `StudioDocument::shutdown` then answers `ws.shutdown.taken_back`.

Diagnostic codes and the badge are unchanged. A failed save emits neither signal.
