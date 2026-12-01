# MG-521 MIDI input: evidence

This run was made by a worktree agent on 2026-11-30, on top of main 911c91b (MG-517..520 merged). It also contains the reported MG-520 follow-up: a locked track's channel box now refuses changes, which is committed separately before this feature.

**Native interface: WinMM** (`midiIn*`, `mmeapi.h`, `Winmm.lib`, Windows SDK 10.0.26100.0). The Windows MIDI Services App SDK is not installed. Only the WinRT `Windows.Devices.Midi` headers are present. See docs/round3/research/mg-521-midi-input.md (S600-S602).

## Evidence classes (kept separate)

| Class | What | Result |
|---|---|---|
| MOCK | All behaviour slots of `test_midi_input` drive `MockMidiInputPort`. No device or driver is involved. | 10/10 behaviour slots passed |
| API-ENUMERATION | `winmmEnumerationSmoke` lists the real WinMM input devices. It opens none and asserts no count. | On this machine WinMM reported 0 MIDI input devices. This is not device evidence. |
| ACTUAL | Playing a real MIDI keyboard into the studio, then unplugging it. | **Owner-pending: not performed** (no device on the agent machine) |

## Logs

- `red-phase-build.log`: the new tests did not compile before the implementation (C1083: `midigenesis/midi/live.h` is missing).
- `ctest-release-targeted.log`: Release, 74/74 passed. It covers:
  - `core.midi_live_standalone`, `test_midi_input`, `test_key_audition` (including the channel lock follow-up) and `test_edit`;
  - the keyboard action map, accessible naming, focus traversal and the studio;
  - every `ux.*`, `governance.*`, `docs.*` and research check.
- `test_midi_input-output.txt`: the QtTest output (13 functions including init and cleanup; 13 passed; rerun after convergence task T014 added repeatedCloseIsHarmless).
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset passed 260/260, including `core.midi_live_standalone`. This build is the FR-010 boundary proof: the core contains no Qt and no WinMM code.
- The first targeted run failed `ux.inventory_drift` because the new dialog and action were not yet in the inventory. `docs/round3/ux/inventory.{json,md}` were regenerated with `scripts/ux_inventory.py generate`, and the check now reports OK.
- The first run of `test_midi_input` caught three test mistakes (an expected open count, reading the revision token before walking undo, and the case of the access key) and one real defect. The dialog labels carried explicit accessible names, which the MG-529 label policy forbids because the text should be the spoken name. That was fixed, and the dialog now also passes `namingDefects`.

## What the tests show (MOCK)

- At startup no device is opened and the device list is not even read, even when a device name is remembered. Opening the dialog reads the list and preselects the remembered name, but still opens nothing.
- Choosing a device opens it by its current index. Choosing None closes it. The status text and the per-user setting `midi/inputDevice` follow the choice.
- Messages posted from a foreign thread arrive in order with their driver timestamps. Clock messages are dropped. Nothing is delivered after None or after a loss, because of the generation check.
- Receiving 1,000 messages leaves the song JSON, the revision token and the undo depth unchanged. There is no automatic recording.
- Unplugging (a close the service did not request) puts the device in the Lost state with the text "MIDI input: Keys B disconnected". No other device is opened. The device is only reopened by a new explicit choice.
- When the presence poll (2,000 ms) no longer finds the device, it is marked lost.
- A busy device gives `midi.device_busy` ("in use by another program"). A missing device gives `midi.device_missing`.
- Duplicate device names are listed as "Name (2)" and so on. A remembered but absent device is shown as "Name (not connected)" and cannot be selected. When no devices are present, the dialog says so.
- The dialog is named for assistive technology and has no `namingDefects`. Its labels never take focus. `actionMidiDevices` has access key D and is listed in keyboard.md.

## Limitations

- Live monitoring (hearing the notes you play) is out of scope. MG-523 adds external MIDI output.
- MIDI 2.0 and system-exclusive messages are out of scope.
- The WinMM callback and the presence poll are covered only through the mock. The real driver behaviour on unplug is part of the owner-pending ACTUAL check.
