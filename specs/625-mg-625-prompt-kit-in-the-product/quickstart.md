# Quickstart: MG-625 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.(prompt_kit|llm_song_plan|refused_plan|ai_song_flow)|test_prompt_kit_local_body|docs\.prompt_kit_ab|specialist|critic" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "core\.(prompt_kit|llm_song_plan|refused_plan)" -j 16
python -I scripts/prompt_kit_ab_check.py
```

Expected: `prompt_kit_check: OK`, `prompt_kit_plan_check: OK` (includes the mocked repair turn with the lint report),
the Qt body test passes, the A/B checker prints `prompt kit A/B MG-625: 6 briefs, 2 arms, 3 seeds, ... 0 defects`.
No provider is contacted (scripted providers only).
