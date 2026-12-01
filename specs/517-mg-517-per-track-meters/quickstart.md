# Quickstart: MG-517 Per-track meters

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "meters|meter_service|track_mixer|transport" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "meters" -j 16
```

Expected:
- `test_meters`: stem levels equal the independent oracle within 0.01 dB; rest windows silent; inactive tracks have no windows; clip fixture latches and resets; logical label text asserted.
- `test_meter_service`: invalid reading after invalidation, preemption by an instrument preview and release; logical mode with `useDevice=false`; master equals measurement of the player's PCM.
- `test_track_mixer` (studio, RUN_SERIAL): Meter column texts, mode label shows the logical text, Reset clip clears CLIP.

Manual (owner, optional, not claimed): play a song with a device and watch the Meter column; device output is not measured.
