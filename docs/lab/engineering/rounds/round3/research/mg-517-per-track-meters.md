# MG-517 Per-track meters: research notes

Round 3 research note. Sources are registered in docs/lab/engineering/research/sources.json and source-register.md (S540 new; S480 registered by MG-512 and reused, its informs list extended).
Each was read live on 2026-11-30 as a read-only page fetch, and its claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S540 | EBU, Tech 3341 v4 (Nov 2023), Loudness metering: 'EBU Mode' metering | 2.2 Integration - times and methods, meter ballistics; 2.9 Table 1 | Momentary loudness uses a 0.4 s window and short-term a 3 s window. Live meters update at least 10 times a second. No extra attack or release smoothing is applied, and a meter using other parameters must say so clearly. | A level view without ballistics shows only measured values, and refreshing at 10 Hz meets the live-meter update rate. The view states "peak/RMS dBFS (not loudness)" because it does not use EBU parameters. | LUFS meters (deferred: K-weighting and gating are a separate measurement); decaying peak ballistics (rejected: they would show values that were never measured). | `test_meters` stemsEqualIndependentOracle, logicalModeIsLabelled |
| S480 | The Qt Company, QAudioSink class (Qt 6) | Detailed Description; processedUSecs, elapsedUSecs; IdleState | The sink pulls data from a QIODevice through a ring buffer. Processed time counts only audio that was actually handled. When the buffer runs out of data the sink plays silence and enters an idle state. | Playing to a device is a separate observation from the offline render. Without a device, meters follow the logical playhead and the label says so; device output is never claimed. | Measuring the device output (rejected: Qt exposes no output tap, and no device is present in tests). | `test_meter_service` logicalModeIsLabelled |

Limitations: track meters are measured from stems rendered before the limiter. For the original oscillator the stems
add up exactly to the unlimited mix. A SoundFont synth with shared effects may differ slightly, and this is
documented, not hidden. No speaker, device or listening result is claimed; owner checks are still pending.
