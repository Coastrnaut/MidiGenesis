# MG-521 MIDI input: research notes

These are Round 3 research notes. On 2026-11-30 the pages listed below were fetched read-only, and the exact sections named were read. All claims are paraphrased. S151 was already registered; its informs list now includes MG-521.

**API decision**: the native adapter uses WinMM (`midiIn*` in `mmeapi.h`, `Winmm.lib`) from the installed Windows SDK 10.0.26100.0. The Windows MIDI Services App SDK is not installed here. Only the older WinRT `Windows.Devices.Midi` headers are present, so that SDK was not used. Per S602, when Windows MIDI Services is installed on a machine, WinMM is routed through the new service.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S600 | Microsoft, midiInOpen function (mmeapi.h) | Parameters (fdwOpen), Return value, Remarks | A device is opened by an index between 0 and the device count minus one. Callback functions receive open, close, data and error messages. A device that is already in use fails with MMSYSERR_ALLOCATED. | The adapter stores the device name and looks up its current index just before opening, which avoids opening the wrong device after a hot-plug. Errors are reported as busy or missing. | Storing only the index (rejected: indices shift when devices are plugged or unplugged). | `test_midi_input` busyAndMissingDevices, duplicateNamesAndRemembered |
| S601 | Microsoft, MIM_DATA message | Parameters, Remarks | The packed message holds the status byte in its lowest byte. The timestamp is in milliseconds from midiInStart. Running status is expanded. System-exclusive data does not arrive as MIM_DATA. | The driver timestamp travels with every message, so recording timing (MG-522) does not depend on the UI thread. | Stamping messages on the Qt thread (rejected: adds jitter). | `core.midi_live_standalone`; `test_midi_input` deliversInOrderWithTimestamps |
| S602 | Microsoft, Windows MIDI Services overview | Changes from the past; Backwards compatibility | WinMM and WinRT MIDI 1.0 are routed through the MIDI service, so ports can be shared between applications. Newer features need the new SDK. | WinMM covers machines with and without the service. | App SDK (not installed); WinRT MIDI (offers no benefit for MIDI 1.0). | API decision recorded above; `winmmEnumerationSmoke` (API-ENUMERATION) |
| S151 | MIDI Association, Summary of MIDI 1.0 Messages | Channel Voice; System messages | Lists the channel voice message lengths and the status ranges. | Only channel voice messages are decoded; system messages are dropped. | Forwarding clock (rejected: a controller sending clock would flood the studio). | `core.midi_live_standalone` |

Limitations:

- Evidence labels:
  - MOCK: behaviour tests.
  - API-ENUMERATION: the real WinMM device list is read, but no device is opened.
  - ACTUAL: a real-device check. This is owner-pending and was not performed.
- The callback's thread and the calls permitted inside it are not described on these pages. The callback therefore only posts to the GUI thread and never calls `midiIn*`.
- Notes are not monitored (heard) while playing; MG-523 adds external output. MIDI 2.0 is out of scope.
