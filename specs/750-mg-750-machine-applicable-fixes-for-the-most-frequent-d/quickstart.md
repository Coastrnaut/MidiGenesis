# Quickstart: MG-750

```powershell
cmake --build --preset agent-ninja-release
ctest --preset agent-ninja-release -R "^(core\.r6_mgl_fixits|core\.r6_mgl_fixits_no_new_errors|cli\.r6_mgl_validate_fix_json)$"
# by hand
"MGL 1`nTRACK T { ENGINE bass_octav }" | Set-Content t.mgl
build/windows-msvc-ninja/Release/midigenesis.exe mgl validate t.mgl --json   # the diagnostic carries "fixes"
```

Expected: the three tests pass; the fix replaces `bass_octav` with `bass_octave`.
