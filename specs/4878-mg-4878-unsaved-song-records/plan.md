# Implementation Plan: MG-4878

**Approach**: reuse MG-5309's `ComposeRecord` (src/gui/compose_record.*). mg_core changes only in the notice text (Qt-free).

| Part | Change |
|---|---|
| `src/gui/compose_record.*` | `localPort()`: enters like `port()`, but a failure is told and answered with a stand-in row, so the request goes; `noteAnswersDecided()`; `unfinished()` also returns `local`; `lastLocal()`; `openRequests()` leaves local rows out |
| `src/gui/compose_record_words.*` | the sentences of contracts/words.md |
| `src/gui/mainwindow.cpp` | `enterInSongRecord` binds the local port for the composer session; the start shows the second notice; the session's `updated()` notes decided answers |
| `include/midigenesis/workspace/private_present.h`, `src/workspace/private_present.cpp`, `src/gui/document.*` | the last local request in the notice about private parts |
| `docs/guides/privacy-security.md` | FR-011 |

**Constitution**: no provider is contacted by a start or a record; no text is stored; mg_core stays Qt-free; no new dependency; offline default unchanged.

**User path** (cycle rule 2d): `gui` test with a second process: request, end by force, start, notice.

**Left out**: storing the answer (ruling 474); recording Compose with a local model (MG-5309 FR-014); the records per song of the old design.
