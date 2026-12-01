# Quickstart: MG-519 Streaming preview

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "chunked_render|streaming|transport|meter|render_cache|test_studio|track_mixer|audio|export"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R "streaming|audio"
```

Expected results:
- `test_chunked_render`:
  - region slices and stream output equal the whole render
  - the start call returns before the render completes
  - cancel joins quickly
  - underruns are counted and the position stalls
  - the memory bound holds
  - first-chunk latency is printed (as a measurement on this host)
- `test_streaming_preview`:
  - a long song streams through the transport
  - stop, seek, preemption and release cancel the stream
  - the meters refuse streamed audio
  - short songs are unchanged

Owner-pending (not claimed): end-to-end device latency and audible dropouts on real hardware.
