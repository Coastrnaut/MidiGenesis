# Research: MG-3946

- **R1 How the panel reads the song.** Decision: `ws::AlbumService(service).head()` and `exportInputs(album)` at the
  selected track's position, the same read as `studio album boundaries`. Alternative: run the command and parse its
  JSON; rejected, the panel needs the song itself to make the excerpt, and the command gives only numbers or a file.
- **R2 What is played.** Decision: the core excerpt of the range (`boundaryExcerpt`), loaded as the candidate audition
  with label "album-boundary". Rationale: it holds exactly the notes that start in the range with time 0 at its start,
  so nothing before the range can sound. Alternatives: loading the whole song and seeking (the song transport's owner
  would change content; seeking a render is coarser); a loop region (would repeat, AC-1 says start to end).
- **R3 Stopping at the end.** Decision: a 25 ms timer while the panel's audition plays; `checkRangeEnd()` stops when the
  transport position reaches the range length (core end minus start seconds) or the panel no longer owns the transport.
  Notes that began inside the range but last past it are cut by the stop (the release tail is not played).
- **R4 Device check.** Decision: a check function the host may replace (tests do); the default refuses with no
  transport, and when the transport streams to a device it refuses when the system has no default audio output. A
  `playback.no_device` failure of play gets the same words and the panel releases the audition.
- **R5 Album changes.** Decision: the panel's existing refresh on document change also rebuilds the boundary list and
  releases a loaded range (stale range never resumed).
