# Research: MG-521 MIDI input

Sources: S600 (midiInOpen), S601 (MIM_DATA), S602 (Windows MIDI Services overview), plus S151 (MIDI 1.0 summary), which is reused. Notes are in docs/round3/research/mg-521-midi-input.md.

## D1: Native interface is WinMM

- **Decision**: `midiInGetNumDevs`, `midiInGetDevCapsW`, `midiInOpen(CALLBACK_FUNCTION)`, `midiInStart`, `midiInStop`, `midiInReset` and `midiInClose`.
- **Rationale**: WinMM ships in the installed Windows SDK 10.0.26100 (header `mmeapi.h`, `Winmm.lib`). Per S602, Windows MIDI Services routes WinMM through its service, so the same code works with and without the service installed.
- **Alternatives**:
  - Windows MIDI Services App SDK: rejected because it is not installed here and is a separate SDK plus runtime.
  - WinRT `Windows.Devices.Midi`: rejected because it needs a WinRT apartment and asynchronous device watchers and adds nothing for MIDI 1.0.

## D2: Identity is the device name, not the index

- **Decision**: remember the name. Before every open, resolve the name to its current index. Duplicate names get the suffix " (2)", " (3)" and so on, in the order Windows reports them.
- **Rationale**: per S600, the index runs from 0 to the device count minus one, so it changes when devices come and go.

## D3: Timestamps from the driver

- **Decision**: a message carries the driver's `dwParam2`, which is milliseconds since `midiInStart` (S601).
- **Rationale**: recording (MG-522) gets timing that is independent of the UI thread.

## D4: Running status and system messages

- **Decision**: decode only status bytes 0x80 to 0xEF. Bytes 0xF0 to 0xFF (system-exclusive, clock and other system messages) are dropped. A note-on with velocity 0 is treated as a note-off.
- **Rationale**: per S601, input has running status expanded and system-exclusive data does not arrive in MIM_DATA. S151 lists the channel voice messages. Dropping clock stops a controller that sends clock from flooding the studio.

## D5: Loss handling

- **Decision**: a close the service did not request, a MIM_CLOSE, or the name missing from the 2-second presence poll changes the state to `Lost`. There is no automatic reopen and no fallback to another device.
- **Rationale**: spec FR-004 and FR-011; no silent switching.

## D6: Evidence separation

- **Decision**: three labelled classes of evidence:
  - MOCK: behaviour tests run against the mock port.
  - API-ENUMERATION: the real WinMM device list is read; no device is opened and the count is not asserted.
  - ACTUAL: a real device is played. This is owner-pending and not performed.
