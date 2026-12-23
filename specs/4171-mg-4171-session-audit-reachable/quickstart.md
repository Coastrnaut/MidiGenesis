# Quickstart: MG-4171 part A

No build or run in this change (lead instruction, 2026-12-22). The combined build runs:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target test_audit test_audit_replay test_mg3474_redaction_parity r6_studio_provider_check
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(test_audit|test_audit_replay|test_mg3474_redaction_parity|r6_studio_provider_check)$" -j 8 --timeout 900
```

Expected: all three pass; test_audit includes toolCallsAreRedactedLikeText, flagCoversWhatAReplayServes and
nothingKeptWithoutTranscript.
