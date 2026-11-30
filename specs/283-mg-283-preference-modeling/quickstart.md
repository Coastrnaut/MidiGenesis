# Quickstart: MG-283

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "preference_model|audio_listening"
```

Expected: `test_preference_model` passes (closed form, recovery tau >= 0.9, insufficiency and labels, store round trips with `"upload": "never"`); the MG-093/MG-094 test `test_audio_listening` is unchanged and passes.
