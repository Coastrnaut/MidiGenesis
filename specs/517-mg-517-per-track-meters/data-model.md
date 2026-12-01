# Data model: MG-517 Per-track meters

All entities are in-memory session view state. Nothing is persisted.

| Entity | Fields | Rules |
|---|---|---|
| MeterWindow | peakDbfs (float), rmsDbfs (float), clipped (bool) | -120 floor; silent when peak <= -120; clipped when any \|x\| >= 0.999 |
| TrackMeter | track (StableId), state (Active, Inactive, NotMeasured), reason (Audibility), error (string), windows (vector<MeterWindow>), peakDbfs, clippedSamples | Inactive and NotMeasured have no windows |
| MeterTimeline | sampleRate, windowFrames, source ("observed_render"), instrument (backend name), tracks | `bytes()` reports the measurement memory |
| MeterReading | position, mode (Device, Logical), valid, invalidReason, master level, master clip latch, per-track TrackLevel | invalid when the loaded song audio is gone, stale or owned by another transport owner |
| TrackLevel | track, state, reason, sounding (bool), peakDbfs, rmsDbfs, clipLatched | levels are only set when state is Active and the window is not silent |

## State transitions (MeterService)

`Empty` --measure (owner Song, fresh)--> `Measured(key)`; `Measured(key)` --transport owner change, invalidation, release or new key--> readings invalid until the next `measure`. Clip latches reset on `resetClips()` and on each new `measure`.
