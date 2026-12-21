# Data model: MG-3794

- **StudioDocument import reports**: map song number -> shared `midi::ImportReport`; set by `loadSong(..., report)`; read by
  `importReport()` for the song shown; session only.
- **FindingAuditionPanel state**: song, findings, choice (by finding identity: code, track, note ids, start and end tick),
  `pending` (the document changed since the last refresh), `madeFrom` (song hash of the loaded pair).

Transitions: changed -> pending; pair loaded and hash differs -> controller invalidated (stale) + sentence;
show / timer / audition -> refresh: list replaced, choice kept when its identity is still there, pending cleared; same hash
and same report -> nothing replaced.
