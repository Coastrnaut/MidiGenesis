# Implementation Plan: MG-521 MIDI input

**Branch**: worktree branch (spec dir `521-mg-521-midi-input`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This plan adds optional, explicitly chosen MIDI input on Windows. It has four parts:

- **Core message codec (Qt-free)**. It decodes and encodes packed MIDI 1.0 short messages and names notes.
- **Service-layer port abstraction**. A port has two implementations: a native WinMM port (`midiIn*`) and a mock port used by tests.
- **`MidiInputService`**. It owns the selected device, its state (off, connected, lost or failed), the thread hop, the presence check and an activity counter.
- **"MIDI devices" dialog**, reached from Transport > MIDI devices....

No device is opened unless the musician chooses one. Received MIDI is only counted and published through a signal. Nothing writes to the song; recording comes in MG-522.

## Technical Context

**Language/Version**: C++20 with MSVC `/W4 /WX`; Qt 6 Widgets in the GUI and Qt Core in the service layer.

**Primary Dependencies**: WinMM (`mmeapi.h`, `Winmm.lib`) from the installed Windows SDK 10.0.26100. The Windows MIDI Services App SDK is not installed and is not used (research.md D1).

**Storage**: per-user QSettings key `midi/inputDevice`, which holds a device name only. Nothing is written to the song or the workspace, so there is no data migration.

**Testing**:
- `tests/core_standalone/midi_live_check.cpp` (CTest `core.midi_live_standalone`, every preset). It covers decode and pack round trips, note-on with velocity 0 read as note-off, system messages dropped, channel range, and note names.
- `tests/gui/test_midi_input.cpp` (RUN_SERIAL, starts the studio), all against the MOCK port:
  - nothing is opened at startup;
  - choosing a device and choosing None;
  - message delivery, including a message posted from a foreign thread;
  - no song, undo or revision change after 1,000 messages;
  - unplug: the device is reported lost and no other device is opened;
  - busy and missing devices;
  - the presence poll;
  - duplicate names are disambiguated;
  - the remembered name is not auto-opened;
  - the dialog's accessible names;
  - an API-ENUMERATION smoke test on the real WinMM port. It lists devices only, opens none and asserts no count.

**Target Platform**: Windows 10/11 x64.

**Performance Goals**: the callback does constant work (one post). Delivery takes one event-loop turn.

**Constraints**:
- `mg_core` must not include `windows.h` or Qt. The WinMM code lives only in `src/qt/midi_devices.cpp`.
- No network use.

**Scale/Scope**: one input device open at a time.

## Constitution Check

- I (native toolchain): MSVC, CMake and the platform API. Pass.
- II (offline, deterministic core): the codec is pure; the core stays Qt- and OS-free. Pass.
- III (optional integrations): the device opens only on an explicit choice; there is no silent switch, and the mock is replaceable. Pass.
- IV (MIDI correctness): the codec follows S151 and S601; there is a round-trip check. Pass.
- V (test-first): a red-phase log is recorded before the implementation. Pass.
- VI (honest claims): MOCK, API-ENUMERATION and ACTUAL evidence are labelled separately, and ACTUAL is owner-pending. Pass.
- Studio 2.0 (durable composition and human control): input never edits the song; that is MG-522's job, and it goes through the document. Pass.

## Design

### Thread and ownership boundaries

- The WinMM callback runs on a driver thread. It only calls `MessageFn` or `ClosedFn`, which post to the service object with `QMetaObject::invokeMethod(..., Qt::QueuedConnection)`. It never calls `midiIn*` (S600 remarks).
- Each open has a generation number. A posted message whose generation is not the current one, or which arrives when the state is not Connected, is dropped. This means nothing is delivered after closing, choosing None or a loss.
- `MidiInputService` lives on the GUI thread and is owned by `MainWindow`. Its destructor closes the port.

### Presence check

While the service is connected, a 2-second `QTimer` and every driver close notice run `checkPresence()`. If the chosen name is no longer in `devices()`, or the driver reported a close the service did not request, the state becomes `Lost` with the reason `disconnected`. The port is closed, and nothing else is opened.

### UI

- `MidiDevicesDialog` (`midiDevicesDialog`) is non-modal. It contains:
  - an input combo (`midiInputDevice`) with "None" plus the device names; a remembered device that is missing is shown as "Name (not connected)" and is disabled;
  - a Refresh button (`midiRefresh`);
  - a status label (`midiInputStatus`);
  - an activity label (`midiInputActivity`).
- When the state changes, the status bar shows the service's `statusText()`.
- The labels never take focus.

## Project Structure

```text
include/midigenesis/midi/live.h, src/midi/live.cpp            (new, core)
include/midigenesis/qt/midi_devices.h, src/qt/midi_devices.cpp (new, service layer; Winmm link in src/qt/CMakeLists.txt)
src/gui/midi_devices_dialog.{h,cpp}                            (new)
src/gui/mainwindow.{h,cpp}                                     (service, Transport > MIDI devices..., accessor)
tests/core_standalone/midi_live_check.cpp; tests/gui/test_midi_input.cpp; tests/CMakeLists.txt
docs/round3/ux/keyboard.md (actionMidiDevices), capability-map.md rows, inventory regenerated
docs/round3/research/mg-521-midi-input.md; sources S600, S601, S602
```

## Complexity Tracking

None.
