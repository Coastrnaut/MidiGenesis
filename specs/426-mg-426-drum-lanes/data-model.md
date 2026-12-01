# Data model: MG-426 Drum lanes

- **TrackItems** (scene, derived): + `channel` (int, copied from Track::channel), + `role` (TrackRole).
- **LaneKind**: PianoKeys | DrumLanes | PercussionPitchView.
- **ChannelNotice**: None | DrumRoleOffChannel | InvalidChannel.
- **LanePresentation**: trackId, kind, notice, auditionChannel (0..15; 9 for percussion), modeText, noticeText.
  Derived from (track channel, role, pitchView flag). PercussionPitchView only when the track is percussion.
- **LaneRow**: pitch, y, h (equal to KeyRow geometry), named (has a GM name), labelled, label, description.
- **DrumLaneLayout**: rows (visible, top to bottom), labelsShown (row height >= kDrumLabelMinRow).
- Lane mode (pitchView) is roll view state; nothing is persisted.
