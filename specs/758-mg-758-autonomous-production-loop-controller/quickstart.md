# Quickstart: MG-758

From the slot root (Git Bash), through the build token, Release only:

```bash
cmake --preset windows-msvc-ninja
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"
ctest --preset agent-ninja-release -N -R "^(core\.r6_auto_loop|core\.r6_auto_loop_draft_only|core\.r6_auto_loop_recheck|core\.r6_auto_loop_mock_scripts)"   # Total Tests: 4
ctest --preset agent-ninja-release --timeout 900 -R "^core\.r6_auto_loop"
```

Expected: the four tests pass; `core.r6_auto_loop_mock_scripts` prints one line per script (outcome and step count).
Evidence: `.autonomy/evidence/MG-758/auto-loop-transcripts.jsonl` (one JSON line per scripted run: script id, outcome,
step sequence, staged revisions) and the ctest log with its sha256.
