# Data model

## The ID of the new-song window

| Moment | ID used for filing |
|---|---|
| the window opens | X (the temporary song's) |
| a request, a consent, an answer | X |
| a save fails | X |
| the first save succeeds | the saved song is X; the window takes Y |
| a second save succeeds | that song is Y; the window takes Z |
| the window closes without a save | X stays unused; its files stay |

Rule: no two successful saves have the same ID.

## Row of a stored answer (read only)

| Field | From | When missing |
|---|---|---|
| time | record `started_at` | the file's time, marked "file time" |
| action | record `verb`: Create, Ask, Section edit, Global change; the brief part of the panel sends as Create, and the record doesn't tell them apart | "unknown action" |
| model | record `model`, or `model_served` when it is there | "unknown model" |
| stand-in | record `mock` true: "(mock, not a real model)" | - |
| state | record `failure_code` empty: answer; else "not used: <code>" | empty |
| file | `reply_path`, `stream_path`, or the name in `replies/` | "the file is missing" |
| kind | answer, raw output | - |

Order: time, newest first; the same time: file name, descending.
