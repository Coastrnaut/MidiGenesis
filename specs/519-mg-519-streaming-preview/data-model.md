# Data model: MG-519 Streaming preview

Session-only, in memory.

| Entity | Fields | Rules |
|---|---|---|
| StreamOptions | chunkSeconds (2.0), chunksAhead (4), beforeChunk hook | chunksAhead >= 1; chunk >= 1 frame |
| Chunk | first frame, interleaved float samples | contiguous, immutable once queued |
| StreamStats | firstChunkMs, chunksRendered, startupFrames, underruns, underrunFrames, peakBufferedFrames, framesRead, finished, cancelled, error | peakBufferedFrames <= chunksAhead x chunk frames |
| ReadResult | audioFrames, ended | the rest of a read is silence |

State: Idle, then `start(from)`, then Running. Running becomes Finished (every frame rendered), Errored (render error, stream ends) or Cancelled (`cancel`/destruction, worker joined). `start` from any state restarts at a frame.
