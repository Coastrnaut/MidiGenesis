# Data model: MG-1592

- **SectionState**: label, fromBar, toBar, planned, written, paused, failed, empty (ranges), draftBranch (empty when
  nothing was written). planned = written + paused + failed + empty.
- **FullSongReport** gains `sections` (song order).
- **SongOutcome** gains `paused`: at least one missing part, all with reason `budget` or `cancelled`.
- **SectionChanges**: label, fromBar, toBar, waiting (number of staged proposals that touch the section). A proposal
  without bars is counted under the label `whole song`.
