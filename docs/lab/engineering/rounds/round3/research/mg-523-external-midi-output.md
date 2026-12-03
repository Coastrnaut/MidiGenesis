# MG-523 External MIDI output: research notes

These are Round 3 research notes. On 2026-11-30 the pages listed below were fetched read-only, and the exact sections named were read. All claims are paraphrased. S602 and S151 were already registered; their informs lists now include MG-523. The output uses WinMM, the same interface MG-521 uses for input; the reasons are in docs/lab/engineering/rounds/round3/research/mg-521-midi-input.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S603 | Microsoft, midiOutShortMsg function | Parameters (dwMsg), Return value, Remarks | A short message is packed with the status in the low byte. The call can block until the message has been sent. It fails with MIDIERR_NOTREADY or MMSYSERR_INVALHANDLE. | Because the send is synchronous and carries no timestamp, the application has to schedule messages itself. A clock that tests can replace makes the timing testable on the mock. An invalid handle means the device was lost. | `midiStream*` buffered output (deferred: harder to stop instantly). | `test_midi_output` timingFollowsTheMockClock, lostDeviceStopsPlayback |
| S604 | Microsoft, midiOutReset function | Remarks | midiOutReset sends a note-off for every note on every channel and turns sustain off. Pending system-exclusive buffers are returned. | The native reset is the last step of the safe reset, as a backstop on real hardware. | Relying on midiOutReset alone (rejected: the mock cannot observe it, and it leaves controllers set). | `test_midi_output` everyStopPathSendsTheSafeReset |
| S602 | Microsoft, Windows MIDI Services overview | Backwards compatibility | WinMM is routed through the MIDI service, which can share ports. | WinMM works on machines with or without the service. | The App SDK (not installed). | API-ENUMERATION smoke |
| S151 | MIDI Association, Summary of MIDI 1.0 Messages | Channel Mode Messages (c = 120, 121, 123) | All Sound Off silences sound immediately. Reset All Controllers sets controllers to their defaults. All Notes Off ends the notes that are sounding. | On each channel the safe reset sends sustain off, then 120, 121 and 123, after explicit note-offs for the notes the scheduler struck. | Only 123 (rejected: some devices ignore it while sustain is held). | `core.midi_output_standalone` |

Limitations:

- Timing evidence comes from a MOCK clock and a MOCK port: in-order sends, none early, none more than one 2 ms timer interval late. On real devices, timing also depends on the system timer resolution and the driver, and is not measured or claimed.
- The ACTUAL device checks are owner-pending and were not performed: playback on hardware or a loopback port, stopping in the middle of a note, unplugging during playback, and listening for stuck notes.
- The preview-only mixer trims (MG-516) do not affect external output. Mute and solo do.
