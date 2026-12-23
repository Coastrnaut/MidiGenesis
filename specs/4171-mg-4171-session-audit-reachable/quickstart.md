# Quickstart: MG-4171 part A

No build or run in this change (lead instruction, 2026-12-22). The combined build runs:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_qt_tests mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(test_audit|test_audit_replay|test_privacy|test_mg3474_redaction_parity|core\.r6_tool_result_redaction|core\.r6_studio_(provider_select|consent_flag|no_fallback)|core\.mg4170_replay_tool_results)$" -j 8 --timeout 900
```

Expected: all pass; test_audit includes toolCallsAreRedactedLikeText, flagCoversWhatAReplayServes,
nothingKeptWithoutTranscript and credentialNamesAreRedactedInToolCalls; test_audit_replay includes
savedFileHoldsNoCredentialOfAToolCall.
