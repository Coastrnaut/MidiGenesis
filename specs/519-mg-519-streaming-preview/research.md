# Research: MG-519 Streaming preview

Sources: S543 (Microsoft Learn, Low Latency Audio) is new. S480 (Qt QAudioSink) was registered by MG-512 and is reused here. Both are summarised in docs/round3/research/mg-519-streaming-preview.md.

## Decision 1: Render ahead in chunks on a worker; never block the audio pull

- **Decision**: a worker renders 2 s chunks into a bounded queue, and the reader copies only audio that is already ready.
- **Rationale**: according to S480, the sink pulls from the device through a ring buffer and plays silence when the buffer runs dry, entering IdleState. If the pull waited for a render, the GUI thread or the audio thread would stall. Serving silence and counting it makes starvation visible instead.
- **Alternatives**: rendering the whole song on the GUI thread (the current behaviour; rejected for long songs because it blocks); a blocking pull (rejected).

## Decision 2: Exact region rendering

- **Decision**: `renderRegion` reproduces any slice of the whole render exactly.
- **Rationale**: the oscillator's samples are functions of the absolute sample index per note. Only the drum noise generator is sequential, and it is advanced by iteration. Exactness lets the tests compare the streamed output with the whole render sample for sample.
- **Alternatives**: crossfaded approximate chunks (rejected because they cannot be verified exactly).

## Decision 3: Latency is the render-ahead latency, measured; device latency is not claimed

- **Decision**: measure the time to the first chunk with a monotonic clock and report it per stream.
- **Rationale**: S543 defines render latency as the time from submission until the sound is heard, and notes that shared-mode engine buffers (about 10 ms by default) add to it. Without a device and a loopback measurement, only the render-ahead part can be observed honestly.

## Decision 4: Stall rather than skip

- **Decision**: on an underrun the playhead does not advance.
- **Rationale**: in a preview, hearing every note late is better than silently losing notes. Each stall is counted and reported.

## Decision 5: SoundFont backend keeps the cached whole render

- **Decision**: only the original oscillator streams.
- **Rationale**: FluidSynth renders whole songs. A worker that kept rendering after the instrument source changed could use a destroyed backend. The cached synchronous path from MG-518 stays in use for it.
