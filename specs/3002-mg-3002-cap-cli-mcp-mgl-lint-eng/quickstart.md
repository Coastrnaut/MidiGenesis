# Quickstart: MG-3002

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -j 8 -R "^(mgl\.refused_word_shows_values|test_mgl_arrangement|core\.r6_mgl_fixits(_no_new_errors)?|core\.r6_mgl_diag_(registry|quality|locators)|governance\.r6_mgl_diag_registry_fresh|unit\.r6_mcp_validate_matches_cli)$"
```

Expected: 8 of 8 refused-word lines complete, the near case unchanged with its fix, both planted lines rejected. See
[contracts/refused-word-lines.md](contracts/refused-word-lines.md).
