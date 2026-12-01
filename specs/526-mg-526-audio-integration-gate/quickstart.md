# Quickstart: MG-526

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "audio_integration" -V
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core.audio_integration"
```

Expected: both tests pass; the log shows `[ACTUAL]` render fingerprints, `[LOGICAL]` playback lines, `[MOCK]` device-loss lines and the owner-pending list. Owner (optional, real validation): play the fixture song on speakers, import the exported folder into a DAW, unplug a real MIDI device during playback; record results separately.
