# MG-522 MIDI recording: research notes

These are Round 3 research notes. On 2026-11-30, read-only fetches covered the sections named below, and every claim is paraphrased. S605 cites the same manual page as S320 and S426, but a different section (10.5.11). S601 already existed; its informs list now includes MG-522.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S605 | Ableton, Live 12 Reference Manual | 10 Editing MIDI; 10.5.11 Quantizing Notes | Quantizing can happen while recording, by snapping, or with a quantize tool. The tool sets a grid value, and its Amount moves notes only part of the way toward the grid, so the result does not have to sound strictly quantized. | Showing a quantize preview with a strength before anything is committed keeps the timing in the musician's hands. | Quantizing on input (rejected: the original timing is lost). Quantizing note ends as well (deferred). | `core.midi_recording_standalone` quantize oracle; `test_midi_recording` previewNeverEditsTheSong |
| S601 | Microsoft, MIM_DATA message | Parameters (dwTimestamp) | The timestamp is in milliseconds from midiInStart. | A take's onsets are driver timestamps minus the input clock at Record, so busy periods in the UI thread do not shift them. | Stamping messages on the Qt thread (rejected: adds jitter). | `test_midi_recording` recordsTimestampsIntoTheArmedTrack |

Limitations:

- There is no metronome, no recording during playback and no latency compensation. Only notes are captured.
- All evidence is MOCK input. Recording from a real keyboard is owner-pending and has not been performed.
- Recording is additive (overdub). Replacing a region would remove material and is out of scope.
