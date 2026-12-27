# Contract: studio album seam-window

`studio album seam-window --track ID [--onset-window TICKS] [--album TOKEN]`; side effect read; outcome `read`.
Errors: studio.usage.track (missing or unknown track), studio.usage.onset_window (outside 0..480),
ws.album.export_track (no music). Result: {outcome, album, track, reading (data-model.md), note}.
