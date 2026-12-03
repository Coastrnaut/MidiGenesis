# Quickstart: Songwriter guide in role prompts (MG-628)

Run in the slot root after building Release and the Qt-free core in Release.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "^(core\.(songwriter_guide|prompt_kit|prompt_kit_plan|llm_song_plan|refused_plan)|docs\.songwriter_guide_ab)" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "core\.(songwriter_guide|prompt_kit)" -j 16
python -I scripts/songwriter_guide_ab_check.py
python -I scripts/songwriter_guide_ab_check.py --self-test
```

Expected:

- `songwriter_guide_check: OK` with the scenario count; pins of plan v1/v2 composed prompts equal the red-phase values.
- `prompt_kit_check: OK` with 29 pinned entries.
- `songwriter guide A/B MG-628: 6 briefs, 2 arms, 2 providers, 3 seeds, N metrics, N pinned prompts, N capped runs, 0 defects`.
- `self-test: N/N mutations detected`.

No step contacts a provider. See [contracts/ab-protocol.md](contracts/ab-protocol.md) for what a real run needs.
