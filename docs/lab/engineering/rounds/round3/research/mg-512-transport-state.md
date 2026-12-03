# MG-512 Transport state: research notes

This is a Round 3 research note. Its sources are registered in docs/lab/engineering/research/sources.json and source-register.md (S480 and S481). Each source was read live on 2026-11-30 as a read-only page fetch, and the claims below are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S480 | The Qt Company, QAudioSink (Qt 6) | "State and error handling" | Suspend keeps buffered data and resume continues. Stop releases the output resource. Reset discards buffered data at once. Every state change is signalled, and errors leave the sink stopped. | If one transport maps pause to "keep the position" and stop to "release the output and return to 0", the semantics stay the same whichever panel started playback. | Each panel drives its own output (rejected: competing ownership). Pause implemented as stop plus a remembered position (rejected: needless device restarts). | `test_transport_service` seekPauseStopMirrorPlayer, preemptionStopsAndNotifiesFirst |
| S481 | Ableton, Live 12 manual, ch. 6 | 6.3 "Transport and Playback" | One arrangement transport. The position fields show bars, beats and sixteenths. A stop gesture returns to the start position. | Musicians expect one shared transport whose stop returns to the start. The musical position comes with MG-513. | One transport per view (rejected: conflicting ownership). | `test_studio` transportOwnership |

Limitations: S480 describes the API, not measured device behaviour. No speaker or latency measurement was made. S481 is one vendor's convention, not a usability study. Live's Cue mode, which mixes a preview over the main output, needs separate hardware outputs. A preview bus is therefore out of scope, and a new claim preempts the previous owner instead.
