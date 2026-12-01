# Data model: MG-416 Piano keyboard

All entities are transient view state; nothing is persisted or written to the song.

- **MiddleC**: C3 | C4 (default) | C5 - octave label of MIDI 60. Label octave = floor(pitch / 12) + (middle octave - 5).
- **LabelPolicy**: None (row height < 7), COnly (7..11), All (>= 12).
- **KeyRow**: pitch 0..127, black (pitch class in {1,3,6,8,10}), octaveStart (pitch class 0), y (= Viewport::yOfPitch), h (= rowHeight), labelled, label.
- **KeyboardLayout**: visible KeyRows (top to bottom, pitch descending), policy, middle-C convention.
- **KeyAudition**: output (nullable), sounding pitch (-1 none). Transitions: Idle -press(p)-> Sounding(p); Sounding(p) -moveTo(q != p)-> noteOff(p), Sounding(q) or Idle when q out of range; -release/cancel-> noteOff(p), Idle; setOutput -> noteOff on the old output first.
- **AuditionEvent** (RecordingAudition): kind On | Off, pitch, velocity.
