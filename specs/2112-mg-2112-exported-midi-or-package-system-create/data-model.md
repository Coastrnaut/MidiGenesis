# Data Model: MG-2112

- Locked change: a SmfOverlapRewrite whose track is locked or whose earlier or later note is locked. First in track
  order is named; message `track N "Name" is locked: the MIDI writer would change key K at tick T (and M more changes on
  locked tracks)`.
- Centre bend: ControlEvent {tick = max(last note end, last bend tick), PitchBend, 0, 0} appended after the track's
  controls when its last bend (by tick, then order) is non-zero. Line: `track N "Name": pitch bend back to centre at tick T`.
