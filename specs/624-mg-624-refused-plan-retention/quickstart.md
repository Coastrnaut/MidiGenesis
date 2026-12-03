# Quickstart: validate MG-624

Run in the slot worktree (Release + core release only):

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.refused_plan|test_refused_plan|core.llm_song_plan|core.ai_song_flow|test_ai_song_flow|test_workspace_archive|core.workspace_archive|core.workspace_backup" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "core.refused_plan|core.llm_song_plan|core.ai_song_flow"
```

Expected:
- `refused_plan_check: OK` - refused text kept, reason lines in range, repair invalid/valid, person-only, no extra sends.
- `test_refused_plan_archive` - default archive has no refused text and lists `local_only_drafts`; include keeps it;
  local backup keeps it; imported attempt reports the text missing.
- `test_refused_plan_view` - the step panel offers "Show refused plan"; the dialog shows reasons and text; "Check again"
  with a valid text moves the flow to Review; the mock provider count is unchanged.
