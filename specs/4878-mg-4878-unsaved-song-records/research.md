# Research: MG-4878

- **R1, the old design is left out.** 9e39b3eada kept a record of its own per song, linked to the song by a fingerprint of its notes (about 1000 lines). It was made when paid requests could leave a song without a
  folder. Since MG-4749 and MG-4707 they can't. What is left is free and stays on the computer, so linking records to songs isn't worth a second store. Lead, 2026-12-31: use an existing place.
- **R2, places looked at.** `claude-cli` and `claude-api` in the data folder: only for Claude, by project. The list of provider calls beside the library: names no model state and no crash. `compose-calls` (MG-5309):
  row before the send, end after it, a lock per running window, told once. Chosen.
- **R3, the record as cost record.** A row has a way (`chainProfileText`), and a limit adds up one way only (MG-4650, `songTotal`). A local row carries no span, so it isn't checked either.
- **R4, "undecided".** The composer session counts what waits (`unsavedAnswers()`), also without a folder. When it is 0 after a run, an event is added to each finished row of this window. A crash leaves the event out.
- **R5, crash or not.** A window holds a lock in `compose-calls/running/<id>` from its first entry on and removes the folder at its normal end. A folder whose lock is free belongs to a studio that ended without closing.
