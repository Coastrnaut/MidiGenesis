# Quickstart: validate MG-292

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "provider_studio|studio_prefs|provider_panel|key_file_panel|consent"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug
```

Expected: all selected tests pass offscreen; the provider studio tests report zero transport attempts at
startup, idle (1.2 s) and settings edits in every mode; declined consent sends nothing; the only server
contacted is a 127.0.0.1 mock. Manual: the "Provider studio" dock shows "Offline - nothing is contacted".
No real model is contacted by any test; mock results are labelled as such.
