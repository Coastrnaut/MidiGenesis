# Implementation Plan: In the layered roll a key sounds with the active track's instrument

**Branch**: `feat/mg-4479-4635-lock-ref-write-order` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4489-mg-4489-layered-roll-key-sounds-active-instrument/spec.md`

## Summary

One key sound (KeyAuditioner, src/gui/key_audition.*) serves both rolls and asks only the single-track roll for the track
(mainwindow.cpp:752-754). The fix keeps one key sound but lets each caller say which track to sound: the layered roll's
output (TransportAuditionOutput, src/gui/roll_audition_bridge.h) gets its own track question, answered by the shell's
layered roll editor; the single-track strip keeps asking the single-track roll. The retrigger check compares the track too.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (src/gui; not mg_core)

**Primary Dependencies**: KeyAuditioner (MG-520), TransportAuditionOutput (MG-416), LayeredRollEditor's active track (MG-530), TransportService

**Storage**: none (a key sound is never stored)

**Testing**: QtTest in mg_studio_tests (tests/gui), offscreen (`QT_QPA_PLATFORM=offscreen`), through MainWindow and its studio shell

**Target Platform**: Windows x64 of record; Linux and macOS build the same

**Project Type**: desktop app (Qt Widgets)

**Performance Goals**: none new (one track lookup per press)

**Constraints**: mg_core untouched; no new text a person sees; one key sound object (one transport owner and label)

**Scale/Scope**: key_audition.h/.cpp, roll_audition_bridge.h/.cpp, studio_shell.cpp (one constructor argument), one new test file

## Constitution Check

- I Native toolchains: Pass (no new tool).
- II Qt-free core: Pass (GUI only).
- III Modular: Pass (one key sound, two callers).
- IV MIDI correctness: Pass (program and channel of the track, drum channel kept).
- V Proportionate verification: one GUI test, two plants. Pass.
- VI Honest claims: the sound is the active track's; nothing is claimed about listening. Pass.
- VII Privacy: no sends. Pass.

Re-check after design: pass.

## Project Structure

### Documentation (this feature)

```text
specs/4489-mg-4489-layered-roll-key-sounds-active-instrument/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/key-sound-track.md
├── checklists/requirements.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/key_audition.h/.cpp        press(pitch, error, velocity, track = asked): the track to sound; retrigger compares it
src/gui/roll_audition_bridge.h/.cpp TransportAuditionOutput(auditioner, trackFn): passes trackFn() on each noteOn
src/gui/studio_shell.cpp           makes the output with the layered roll editor's active track
src/gui/mainwindow.cpp             unchanged: KeyAuditionStrip keeps roll_->track()
tests/gui/test_mg4489_layered_key_sound.cpp  new; added by the tests/gui glob (tests/qt/CMakeLists.txt) as test_mg4489_layered_key_sound; its row in tests/test-audit.tsv
```

**Structure Decision**: GUI layer only.

## Design

1. `KeyAuditioner::press` gets an optional track (`std::optional<StableId>`). Absent: the constructor's track question,
   as today (single-track strip and any other caller). Present: that track; 0 gives piano (FR-003).
2. The early return "same pitch and velocity already sounding" also needs the same track; another track ends the sound
   (`retrigger`) and starts a new one (FR-005).
3. `TransportAuditionOutput` takes a second constructor argument, a track question; `noteOn` passes its answer. Without
   one it behaves as today, so other users (the aux window) keep their behaviour.
4. `StudioShell` builds its output with `[this] { return rollEditor_ ? rollEditor_->activeTrack() : 0; }`; the keyboard, the
   roll's drag sound and the velocity lane all use this one output (studio_shell.cpp:562-573), so FR-001 holds for all three.
5. MG-4519 later writes the active track into the shared selection; this design does not depend on it, so the test stays
   green with MG-4519 taken out (SC-004).

## Testing

`test_mg4489_layered_key_sound` (tests/gui/test_mg4489_layered_key_sound.cpp), offscreen, through `MainWindow` and its shell:
- song: track 1 program 0 channel 0, track 2 program 48 channel 1, track 3 drums channel 9;
- track 2 made active by Alt+Down in the shell's layered roll (never `roll_->setTrack`); a key on the shell's keyboard →
  the transport's key names `program:48/channel:1` (US1 AS1); the same through the velocity lane and a drag with the drag
  sound on (AS2); track 3 → `channel:9` (AS3);
- the single-track strip pressed while the layered roll has track 2 → `program:0/channel:0` (US2);
- no active track → piano; same pitch for another track → a new key (US3); undo stack and version unchanged.

Plants (`C:/GIT/MidiGenesis-tmp/spec-handover/mg-4489-plant-NN-*.patch`, logs `spec-handover/mg-4489/`):
- 01-single-roll-asked: the shell's output passes no track (today's behaviour) → US1 AS1 red.
- 02-one-common-track: the auditioner's own question asks the layered roll for every caller → US2 red.

## Complexity Tracking

None.
