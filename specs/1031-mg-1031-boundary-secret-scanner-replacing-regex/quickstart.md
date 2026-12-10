# Quickstart: MG-1031 validation

From the slot root, through the build token at below-normal priority (CLAUDE.md slot rules):

```text
cmake --preset windows-msvc-ninja
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -j 8 --timeout 900 -R \"secret_scan|redaction|privacy|claude_connect|key_accounts|credentials|key_file|ai_account|context_minimization|audit|provider_ops\" & call exit %^errorlevel%"
```

Expected:

- `core.secret_scan_golden`, `_unicode`, `_adversarial`, `_mask`: OK; adversarial prints each case's time (< 2 s).
- `core.redaction_parity`: OK; prints the case counts (hand, generated, identical, reviewed differences) and writes
  `build/windows-msvc-ninja/Release/mg1031_parity/differences.tsv`.
- `core.redaction_long_input`: OK on Windows with all five cases, total < 30 s; stderr shows the 1.2 MB case time.
- Regression tests listed in the plan: unchanged pass.
- `mg_repo_check regex-census` output lists no pattern in `src/ai/privacy.cpp` or `src/qt/credentials.cpp`.

No real key, no key file and no provider is used at any step.
