# Quickstart: MG-515

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "instrument_browser|test_instrument_preview|transport|ux\.inventory|^test_studio$"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.instrument_browser
```

Expected results:
- The search counts match.
- Every audition render ends with 200 ms of silence.
- After stop, preemption and play-out, the next transport read is silent.
- Applying an instrument is one undo step, and locked or drum tracks are refused.
- The UX inventory matches.
