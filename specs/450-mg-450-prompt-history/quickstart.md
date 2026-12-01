# Quickstart: MG-450

```powershell
cmake --preset windows-msvc; cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.composer_history|test_prompt_history|core.workspace_schema|test_workspace_sqlite|workspace_schema"
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R "core.composer_history|core.workspace_schema"
```

Expected: history survives reopen; search equals the oracle; reuse returns the stored brief; deletion erases the text
(absent from the database file) while every song record is unchanged. See [contracts/prompt-history.md](contracts/prompt-history.md).
