# Quickstart: MG-500 A/B playback

```powershell
cmake --build --preset windows-msvc-release -j 16 --target ab_audition_check test_ab_audition
ctest --preset windows-msvc-release -R "core.ab_audition|test_ab_audition" -j 16
cmake --build --preset windows-msvc-core-release -j 16 --target ab_audition_check
ctest --preset windows-msvc-core-release -R core.ab_audition
```

Expected: `ab_audition_check: OK`; `test_ab_audition` prints [ACTUAL] fingerprints, [LOGICAL] state and [MOCK] external
MIDI lines and passes. No speaker or hardware claim. See [contract](contracts/ab-playback.md).
