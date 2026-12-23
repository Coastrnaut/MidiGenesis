# Research: MG-4260

## What the code did before this feature (read at 45f754ec7a)

| Place | Behaviour |
|---|---|
| `verb_reply.cpp`, new song | every finding with a line refuses, whatever its severity |
| `verb_reply.cpp`, edits | the number of findings before and after is compared; the ones named are taken by position |
| `ai_verb_panel.cpp`, `reply` | a refused answer leaves only its code and reason in the status line |
| `ai_verb_panel.cpp`, `applyResult` | a refused Apply clears the preview |
| `api_verb_route.cpp` | the call record holds tokens, cost and ids, never the text; text that came with a failure is dropped |
| `cli_studio_route.cpp` | writes `replies/call-N.txt`; the panel isn't told |
| `ai_new_song_window.cpp` | closes without a question; "Your reply is kept here" after a failed store, although the preview was cleared |

## Decisions

### Errors refuse, remarks don't

- **Decision**: use the severity that the chart reader already gives.
- **Rationale**: `midi-export` and the song's import use the same rule, so all three agree.
- **Alternatives considered**: allow only the drum-row remark. Rejected: every other remark would still cost a paid song.

### Which encrypted store

- **Decision**: the song's store (MG-491, Tools > Transcripts).
- **Rationale**: it is the only encrypted one. The transcripts in the AI settings (MG-179) are plain redacted text. The guide and the
  Transcripts window already promise that the text of each AI exchange is kept there; no code wrote it.
- **Consequence**: the store demands an audit row for the exchange. The row holds names, counts and fingerprints, no text. MG-4207
  writes it for every call of the studio's connection, and it is the only writer (FR-020).
- **Alternatives considered**: store without an audit row. Rejected: it needs a change of the database.

### The encrypted copy doesn't replace the question

- **Decision**: ask on closing also when an encrypted copy exists.
- **Rationale**: the studio shows only the dates and sizes of transcripts, so the person can't get the text back there. Redaction may also
  have changed the text.

### Where to ask

- **Decision**: one function decides; Send, Cancel, a Prepare that drops a usable result, the new-song window and the main window call it.
- **Rationale**: an attached song can't be exchanged in the same window (`doc.ws.attached`), so there is no other way out.
- **Alternatives considered**: a question in the widget's destructor. Rejected: too late to go back.

### What "new" means for an edit

- **Decision**: compare findings by code, message and excerpt, with their counts.
- **Rationale**: line numbers move when a pattern is copied for the edit; a plain count hides one new finding behind one that was solved.
