# Contract: boundary range playback in the album panel (MG-3946)

- List: `QListWidget` object name `albumBoundaryList`, accessible name "Section boundaries of the selected track".
  Filled from the track selected in `albumTrackList` (`selectTrack(id)` does the same); rows as in data-model.md.
- `setTransport(qt::TransportService*)`; `setAudioDeviceCheck(std::function<bool()>)` (true = an output exists).
- `bool playBoundary(int k)`: refuses (false, status = the refusal words, nothing loaded) without an output; else
  claims the transport for the candidate audition "album-boundary" with the excerpt, plays from 0 and returns true.
  Selecting row k-1 of the list or Enter on it calls it. The focus alone selects no row in `albumTrackList` or
  `albumBoundaryList`, so it lists nothing and plays nothing.
- `std::optional<analysis::BoundaryPlayRange> playedRange() const`, `double rangeLength() const`,
  `QStringList boundaryRows() const`, `bool checkRangeEnd()` (stops when the position reaches the length; true when it
  stopped).
- The device check runs before the transport is claimed. A document change rebuilds the list and releases a loaded
  range; losing the transport to another owner ends the stop watch with the "taken over" status (data-model.md).
- Docked panel: the studio shell passes the window's transport.
