# Quickstart: validate MG-614

From the slot root (Release + Qt-free core only):

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "specialist_roles|role_tool_use|orch_coordination|ai_song_flow|task_success|journeys" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "specialist_roles|role_tool_use|full_song" -j 16
```

Expected: `specialist_roles_check: OK` - five specialists ran on their tracks with a tool loop and guard facts, at most
32 provider calls, each staged at least one proposal, nothing applied, song length within 10% of the plan, six
coordinator roles started. Mock provider only; no network.
