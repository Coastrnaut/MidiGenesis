# Data model: MG-5284

## Stored answer file (answers folder, outside every song)

| Name | State | Set by |
|---|---|---|
| `api-call-<n>[-k].txt` | unused | MG-5231's store; `giveBackTaken`; resolve "not held" |
| `api-call-<n>[-k].taken.txt` | taken | `takeAnswer` before keep or apply |
| `api-call-<n>[-k].used.txt` | used | `settleTaken` after the song holds it; Discard; ruling 487 (Ask, declined); a refused or cut-off text once shown |

Transitions: unused → taken → used; taken → unused (failure, or resolve "not held"); unused → used (Discard, ruling 487, shown
once). Delete removes any of them (MG-5231). A read-only window makes no transition.

## Opening line facts (call record, no text)

| Field | Values | When |
|---|---|---|
| `verb` | `create`, `ask`, `section_edit`, `global_change` | every new opening line |
| `base_revision` | the song's revision id the request was made on | Section edit, Global change |
| `bars` | `[first, last]` (1-based) | Section edit |

Missing on older lines: "facts unknown".

## UnusedAnswer (route result, read only)

Adds to MG-5231's fields: `verb`, `baseRevision`, `bars`, `newSong` (the opening line says no stored song), `taken` (the file is
taken). `applicable` = state whole, verb create/section_edit/global_change, and facts known.

## Song-stored mark

`projects/<key>/song-stored`, empty, written atomically when the New song window stores that song in a folder. Its presence ends the
key's answers being a new song's.

## What the song holds (read, never written by this feature)

- Candidate details `call_record` = the request a kept candidate came from.
- The head revision's kept chart text (Create).
