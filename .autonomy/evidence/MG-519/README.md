# MG-519 Streaming preview: evidence

Worktree agent run on 2026-11-30, on top of MG-518 (8a865cb).

- `red-phase-build.log`: before the implementation existed, the new tests failed to compile (C1083: `midigenesis/export/streaming.h` missing).
- `configure.log`, `build-release.log`: Release (/W4 /WX), clean.
- `ctest-release-targeted.log`: 44/44 passed, covering chunked render, streaming, transport, meters, render cache, audio/export, studio, track mixer, instrument and workbench.
- `ctest-release-full.log`: the full Release suite passed 533/533. Every existing audio and export test, including the fixed-hash and descriptor tests, still passes with `render()` now running through `renderRegion()`.
- `test_chunked_render-output.txt`, `test_streaming_preview-output.txt`: QtTest output with the measured values printed by the tests.
- `stability-repeat.log`: both threaded suites were run 15 times each, 30 runs with 0 failures.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset, including `core.streaming_standalone`.

Measured on this host on 2026-11-30, logical playback with no device. These are measurements, not targets:
- First-chunk latency was 0.680 ms for a 0.5 s chunk of the 32-bar fixture.
- `claimAndLoad` of a 90 s song returned after 0.27 ms while streaming. Before MG-519 this call rendered the whole song on the calling thread.

What is shown:
- Region renders and the concatenated stream are sample-identical to the whole render (0 differing samples), including drums and regions that start mid-note.
- With a throttled renderer, the start call returns before the render completes.
- Cancel stops chunk production and joins in under 2 s.
- Silence before the first chunk counts as startup wait. Silence after it counts as underruns, and the playhead stalls instead of skipping.
- A render error ends the stream with its code.
- Peak buffered audio stays at or below chunksAhead x chunk.
- Transport stop, seek, preemption, invalidation, release and destruction cancel or join the worker.
- The meters refuse streamed audio (`meters.streaming`).
- Songs of 60 s or less, and the FluidSynth backend, keep the single cached render.

Not claimed (owner-pending): device output latency, and audible dropouts on real hardware.
- `build-release-converge.log`, `ctest-release-converge.log`: convergence task T017 (streaming loop restarts at the loop start and the playhead stays inside the loop), 2/2 suites passed.
