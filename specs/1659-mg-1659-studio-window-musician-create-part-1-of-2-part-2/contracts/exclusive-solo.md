# Contract: exclusive solo

`Status exporter::setExclusiveSolo(Composition& c, StableId track)` (Qt-free, mg_core)

- Ok: `track` soloed, every other track's solo cleared; nothing else changes.
- `mixer.no_track` ("the track no longer exists"): the song is unchanged.
- `mixer.no_change` ("the track is already the only soloed track"): the song is unchanged.

Studio (`TrackMixerPanel`):

- `bool setExclusiveSolo(StableId track, QString* error = nullptr)`: one undo step "Solo only this track"; the status
  line says "Solo only this track (one undo step)." or the refusal reason.
- Button `mixerExclusiveSolo` ("Solo only this track"), enabled when the table has a current row; acts on it.
- Row context menu item "Solo only this track" (object name `mixerExclusiveSoloAction`).
