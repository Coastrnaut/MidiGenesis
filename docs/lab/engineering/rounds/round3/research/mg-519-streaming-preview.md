# MG-519 Streaming preview: research notes

Round 3 research note. S543 is new. S480 was registered by MG-512 and is reused here, with its informs list extended. Both
are in docs/lab/engineering/research/sources.json and source-register.md. Each was read live on 2026-11-30 as a read-only page fetch,
and its claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S480 | The Qt Company, QAudioSink class (Qt 6) | Detailed Description; IdleState; setBufferSize | The sink pulls audio from a QIODevice through a ring buffer (about 250 ms by default). When the buffer runs out of data, the audio thread plays silence and the sink enters IdleState. It resumes when data arrives. | A pull that never waits on the render, and that counts the silence it serves, makes starvation visible. Stalling the playhead keeps every note. | Blocking the read until a chunk is ready (rejected because it blocks the audio pull); skipping ahead (rejected because it silently drops music). | `test_chunked_render` underrunsAreReportedAndThePlayheadStalls |
| S543 | Microsoft, Low Latency Audio (Windows drivers) | Terminology; Windows audio stack; FAQ | Render latency is the delay from an application submitting a buffer until the sound is heard. Shared-mode engine buffers default to about 10 ms. Smaller buffers lower latency but cost power, so only applications that need them should use them. | Time to the first chunk can be measured honestly without a device. Device render latency is a separate measurement that needs loopback hardware. | Claiming end-to-end latency (rejected because there is no device or loopback in the tests). | `test_chunked_render` latencyMeasuredAndMemoryBounded |

Limitations:
- Only the original oscillator streams. The FluidSynth backend renders whole songs, so it keeps the cached synchronous path from MG-518.
- Measured first-chunk latencies are values from this host, not targets.
- Device output latency and audible dropouts on real hardware are still owner-pending and are not claimed.
