# Quickstart: MG-468 Role task cards

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "agentviz_task_cards|test_role_task_cards_panel" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R agentviz_task_cards
```

Expected: `agentviz_task_cards_check: OK` (fields equal stored rows; ledger model; unknown usage; mock labelled; card
follows a changed record; missing session refused; zero writes) and the panel test passes. See
[contract](contracts/task-cards.md).
