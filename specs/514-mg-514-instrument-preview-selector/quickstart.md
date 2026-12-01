# Quickstart: MG-514

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "instrument_source|test_instrument_preview|test_fluidsynth|fluidsynth\.|ux\.inventory|transport"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core.instrument_source|core.fluidsynth"
```

Expected results: the decision table passes, the oscillator choice loads no library, the fallback banner is visible with a cause, the rights label and list follow the approvals, and the UX inventory matches the regenerated docs. The substitute library is never reported as FluidSynth evidence.
