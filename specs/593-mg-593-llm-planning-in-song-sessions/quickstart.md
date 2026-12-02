# Quickstart: MG-593

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 6 --target llm_song_plan_check
ctest --preset windows-msvc-release -R "^core\.llm_song_plan$"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 6 --target llm_song_plan_check
ctest --preset windows-msvc-core-release -R "^core\.llm_song_plan$"
```

Expected: `llm_song_plan_check: OK` with the scenario counts; every provider is an `ai::ScriptedModelProvider` (isMock true); zero network. Scenarios map to spec stories 1-5 (see [contract](contracts/llm-song-plan.md)).
