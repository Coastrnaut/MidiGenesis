# Implementation Plan: MG-526 Audio integration gate

**Branch**: `526-mg-526-audio-integration-gate` (worktree branch) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Dependency**: MG-525. MG-521..MG-525 are merged from main before implementation (the lead merges them first);
this plan names their interfaces as they are on main after that merge.

## Summary

No product code unless the gate exposes a defect (then a scoped fix in the owning file, recorded in the evidence).
Two automated gates:

1. `core.audio_integration` (`tests/core_standalone/audio_integration_check.cpp`, Qt-free, every preset including
   core-only): on a deterministic fixture (4 tracks, 16 bars, 4/4, 120 BPM then 90 BPM from bar 9, a drum track,
   one muted track):
   - `transport::TransportState`: song claim, candidate claim preempts, stale refusal after invalidate, end event.
   - Tempo map (`TimeMap`): bar-boundary seconds for bars 1, 9, 13 and 17 versus hand-computed values
     (bar 9 = 16.0 s, bar 13 = 16 + 4 x 4 x 60/90 = 26.667 s, end = 37.333 s).
   - Offline renderer (`audio::render`): the actual render's frame count, peak, RMS and SHA-256 of 16-bit samples;
     duration minus tempo-map end equals the renderer's tail (`RenderOptions`), non-silent; A and B (candidate with one
     changed track) give different hashes; rendering twice gives the same hash (determinism).
   - Streaming (`exporter::ChunkStream` / renderFrames) equals the whole render sample-for-sample.
   - `exporter::planAssistantExport` paths and `runAssistantExport` into a temp folder; the song WAV preview samples
     equal the transport render of the same content and options; the song MIDI re-imports with the same notes and
     end tick.
   - `midi::output::scheduleComposition` skips the muted track, ends every note; `safeResetMessages` for the notes
     sounding at the loss point contains their note-offs and 64 controller messages.
2. `test_audio_integration` (Qt, `tests/gui`, RUN_SERIAL because it starts the studio): one `MainWindow` built with
   `audioDevice=false` and mock MIDI input/output port factories, a song loaded through the document:
   - Full song: `MainWindow` play action → `TransportService` owner Song, rendered PCM recorded (ACTUAL renderer,
     LOGICAL playback), seek to near the end and sync until the ended event; status label text.
   - Region: transport `setLoop` at the bridge bar boundaries from `musicalPosition`'s map; MG-525 next/previous bar
     actions move exactly one bar; status text names the bar.
   - A/B: `claimAndLoad(Song)` / `claimAndLoad(CandidateAudition)` alternated 6 times: renderCount 2, cacheHits 4,
     preempted signal each switch; a document edit → song invalidated, play refused stale, reload renders (count 3)
     with a new hash; candidate audio untouched. Meters: measure valid for the song audio, `measured()` false after
     invalidation.
   - Instrument preview and key audition: preview claims the transport (song preempted, nothing left playing after
     stop); key audition press/release leaves no sounding note and the song plays again.
   - Guided export via `ExportAssistantDialog` API (no modal) into a new temp folder; file list equals the plan; MIDI
     re-read; WAV preview hash equals the song render.
   - Device loss: choose mock output, play on external device, pump half the schedule, `unplug`, pump: state Lost,
     no message after the failed send, playback stopped; input: choose mock input, arm record, inject notes, `unplug`:
     input Lost, take kept for review, document revision and score hash unchanged; in-app transport still plays.
   - Every check line prints its label: `[ACTUAL]`, `[LOGICAL]` or `[MOCK]`; the end of the log prints the
     owner-pending list.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 (Widgets, Multimedia, Test) for the studio gate.
**Primary Dependencies**: MG-512..MG-525 modules; MG-012 SMF; MG-295 production export.
**Storage**: none new; the studio document's in-memory workspace; temp folders for exports, removed at the end.
**Testing**: Qt-free check (core preset too) + QtTest offscreen, RUN_SERIAL.
**Target Platform**: Windows x64; offscreen QPA; no audio device; no MIDI hardware.
**Performance Goals**: none; times printed as measurements.
**Constraints**: no network; mg_core stays Qt-free; constant checks via static_assert; never range-for over a
temporary Result's value.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: the core gate links mg_core only and runs in the core-only build. |
| IV MIDI correctness | Pass: SMF round trip and schedule ordering checked against the score. |
| V Test-first | Planned: red-phase build log before any fix the gate exposes. |
| VI Honest quality | Pass: ACTUAL/LOGICAL/MOCK labels; speaker, DAW and hardware MIDI are owner-pending, never claimed. |
| VII Provenance | Pass: source S480 (Qt Multimedia audio sink states and errors, registered by MG-512) informs the device-loss limits. |

Post-design re-check: pass.

## Project Structure

```text
tests/core_standalone/audio_integration_check.cpp   (new, Qt-free)
tests/gui/test_audio_integration.cpp                (new, RUN_SERIAL)
tests/CMakeLists.txt                                (registration)
docs/round3/research/mg-526-audio-integration.md    (research note)
docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md (S480 informs MG-526)
.autonomy/evidence/MG-526/                          (logs, README with owner-pending list)
```

## Complexity Tracking

No violations.
