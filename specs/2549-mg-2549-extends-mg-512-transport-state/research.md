# Research: MG-2549

- Decision: take the cut point by syncing the state from the player (`sync(position, playing)`) right before
  `player_->stop()`. Rationale: the player's frame counter is the only source of where audio actually stopped.
  Alternative: read the position after stop (rejected: stop resets to 0).
- Decision: content end = end of the last note of the tracks the render includes (mute/solo as `hasAudibleNotes`), in
  seconds through the song's tempo map; passed to `claim`. Rationale: matches what sounds; the tail is everything
  after it. Alternative: duration minus the tail option (rejected: the tail option is not known for cached buffers or
  a FluidSynth backend).
- Decision: hard cut, no fade (Clarifications). Rationale: MG-512's rule; a fade needs listening evidence.
- Decision: the release-tail mark is a field of every log entry (default false), set when position > contentEnd.
  Rationale: minimal, readable by tests and diagnostics.
- Decision: test discriminates a stale value by reading samples from the player's source directly (advancing the
  player without a state sync), as a running audio sink would. Rationale: no device needed.
