# Data model

- **Isolation** (in `LayeredRollEditor`): `isolatedTracks` (sorted track ids, empty = off), `isolatedBars` (sorted, merged half-open bar
  ranges, empty = off).
- **Effective layers**: the stored layers with every non-isolated track hidden. Never stored.
- **Shown scene**: the full scene, or the scene of the notes that overlap an isolated range. Ranges are turned into ticks with the
  current time map at every refresh.
- States: none -> tracks, none -> bars, both together; Escape -> none. Track isolation also ends when another track becomes active, the edit
  mode changes, its last track is gone or another song is opened.
