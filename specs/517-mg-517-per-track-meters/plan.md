# Implementation Plan: MG-517 Per-track meters

**Branch**: worktree branch (spec dir `517-mg-517-per-track-meters`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Per-track and master level meters measured from rendered audio only.

- **Core** (mg_core, `include/midigenesis/export/meters.h`, `src/export/meters.cpp`):
  - `measureWindows(const audio::Buffer&, int windowFrames)` and `measurePcm16(const std::int16_t*, frames, channels, windowFrames)`: peak dBFS, RMS dBFS and a clipped flag (|x| >= 0.999) per window. Pure functions of the samples.
  - `measureTrackMeters(song, mix, opt, backend, windowSeconds)`: for each track, the MG-516 `audibility()`; inactive tracks get a reason and no windows; each audible track is rendered as a stem by the same backend (`applyPreviewMix`, then every other track muted and solo cleared, so the stereo position from the track index is unchanged), limiter off, then measured. A stem render error marks that track `NotMeasured` with the error code; nothing is estimated.
  - `MeterFollower::read(timeline, master, position, mode)`: returns the window under the playhead for every active track and the master, latches clip flags for every window passed since the previous read (forward motion only; a seek backwards reads only the new window), `resetClips()`.
  - `meterModeLabel(MeterMode)`: the device and logical labels.
- **Qt support** (mg_qtsupport, `include/midigenesis/qt/meters.h`, `src/qt/meters.cpp`): `MeterService` over the MG-512 `TransportService`. `measure(song, mix, opt, backend)` runs only when the transport owner is Song and the loaded audio is not stale; it measures the master from the exact int16 PCM held by the player and stores the transport content key. `reading()` returns an invalid reading ("No song audio loaded") when the owner, content key or staleness no longer match, so no stale levels survive an edit or a preemption. Mode is logical when the transport has no device output. Levels are reported only while the transport is Playing; stopped or paused readings are valid but every level is "silent" (nothing is sounding), which keeps US1 scenario 3 true even when a note starts at 0 (analysis C1).
- **GUI**: the MG-516 `TrackMixerPanel` gains a `Meter` column (text per row: "-12.3 dBFS peak, -18.0 dBFS RMS", "silent", "Inactive: muted", "Not measured: <reason>", plus " CLIP" when latched), a mode label (`mixerMeterMode`), a `Reset clip` button (`mixerMeterReset`) and a 100 ms refresh timer that only does lookups. MainWindow measures after a successful song claim when the mixer dock is visible, and when the dock is shown while song audio is loaded.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6 Widgets (GUI and qtsupport only)
**Primary Dependencies**: existing `audio::render`, `exporter::SynthBackend`, MG-516 `mixer.h`, MG-512 `TransportService`
**Storage**: none (session view state, FR-010)
**Testing**: `tests/unit/test_meters.cpp` (core), `tests/core_standalone/meters_check.cpp`, `tests/qt/test_meter_service.cpp`, GUI test in `tests/gui/test_track_mixer.cpp` (RUN_SERIAL, it starts the studio)
**Target Platform**: Windows x64
**Performance Goals**: refresh is an O(tracks) lookup; measurement memory about 12 bytes per window per track (below 4 MB for 10 minutes x 16 tracks) (NFR-001, SC-005)
**Constraints**: Qt-free core; no change to existing render outputs, no persistence, no network
**Scale/Scope**: up to 64 tracks, 30-minute render bound (existing `maxSeconds`)

## Constitution Check

- Qt-free core (II): measurement and follower are in mg_core; the service and view are in Qt targets. Pass.
- Honest evidence (VI): levels come only from rendered samples; logical mode is labelled; no device-output or speaker claim. Pass.
- No persistence/network change. Pass.
- Accessibility: every meter cell is text, clip is a word, not a colour; accessible names on the new controls. Pass.

## Thread and transaction boundaries

Measurement runs on the GUI thread at load time in this feature (one stem render per audible track, bounded by the existing render limits). MG-519 moves rendering to a worker; MG-518 caches rendered buffers. No workspace transaction is involved: meters never write.

## Fixture and oracle

- Oracle: an independent computation in the test of peak/RMS over the rendered stem samples (direct loop over `audio::render` output with the other tracks muted) compared with the timeline, within 0.01 dB.
- Silence oracle: windows in a rest are at the -120 dBFS floor and flagged silent; a two-track fixture with velocities 120 and 30 orders the levels.
- Clip fixture: a chord of many loud notes on one track with masterGain 1.0 that exceeds full scale before the limiter.
- Negative: muted, preview-muted, soloed-elsewhere and empty tracks have zero windows; owner change, invalidation and release make the reading invalid; stem render error (too-long render) is reported per track.

## Project Structure

```text
include/midigenesis/export/meters.h, src/export/meters.cpp (new, mg_core)
include/midigenesis/qt/meters.h, src/qt/meters.cpp (new, mg_qtsupport)
src/gui/track_mixer.{h,cpp}, src/gui/mainwindow.{h,cpp}
tests/unit/test_meters.cpp, tests/core_standalone/meters_check.cpp, tests/qt/test_meter_service.cpp, tests/gui/test_track_mixer.cpp
docs/round3/research/mg-517-per-track-meters.md (S540, S480); docs/round3/ux/* if the inventory requires the new names
```

## Complexity Tracking

None.
