# Quickstart: MG-451

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.composer_plan_card|test_plan_card_panel"
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R core.composer_plan_card
```

Expected: the advanced text re-parses to an equal plan for every fixture and generated plan; durations equal the
oracle; showing and previewing change no stored record. See [contracts/plan-card.md](contracts/plan-card.md).
