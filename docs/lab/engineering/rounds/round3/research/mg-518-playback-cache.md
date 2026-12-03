# MG-518 Playback cache: research notes

Round 3 research note. Sources are registered in docs/lab/engineering/research/sources.json and source-register.md (S541, S542).
Each was read live on 2026-11-30 as a read-only page fetch, and its claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S541 | Ableton, Live 12 Reference Manual, chapter 38 Computer Audio Resources and Strategies | 38.1.4 Track Freeze | Freezing renders a file per clip, so playback reads files instead of recomputing devices. While a track is frozen, the settings that would change its rendered sound are locked. Unfreezing goes back to real-time computation. Freeze files are kept in the project folder. | A key that contains the content hash, the instrument and every render setting makes reuse safe without locking edits. Any edit simply misses. | Freeze-style locking (rejected because it blocks editing); time-based expiry (rejected because it can serve stale audio). | `test_render_cache` keyCoversEverySoundInput; `test_transport_cache` editsAndInstrumentsMiss |
| S542 | The Qt Company, QCache class (Qt 6) | Detailed Description; insert, setMaxCost, totalCost | QCache bounds total cost and evicts the least recently accessed objects first. An object larger than the limit is not kept. The class is reentrant but not thread-safe. | A byte-bounded LRU keeps memory predictable for long songs. A mutex protects it, because the GUI thread and the streaming worker share it. | An entry-count bound (rejected because one render can be hundreds of MB). | `test_render_cache` boundedByBytesWithLru, concurrentAccessIsConsistent |

Limitations: the cache lives in memory only and starts empty after a restart. Rendering a metadata change such as a
title again is a deliberate trade for a simple content key. Instrument identity relies on the backend name; a
FluidSynth name includes the library version, the file name and the SoundFont hash prefix. A gain change creates a new
backend and so clears the cache.
