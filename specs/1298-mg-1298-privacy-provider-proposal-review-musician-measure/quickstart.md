# Quickstart: MG-1298

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0012\.ac01_history_erase_beyond_ascii|core\.composer_history|core\.text_fold)$"
```

Expected: "zoë" finds the Zoë/ZOË/zoë entries (duplicates marked), the erase leaves 0 matches and 0 stored texts with
the word, every revision's notes and every other record are identical before and after, and the ASCII-only plant is
detected. Planted workspace only; no provider.
