# Quickstart: MG-4171 part A

No build or run in this change (lead instruction, 2026-12-22). The combined build runs:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target test_audit
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^test_audit$" -j 8 --timeout 900
```

Expected: test_audit passes, including toolCallsAreRedactedLikeText, flagIsTrueWhenAnythingWasRedacted and
nothingKeptWithoutTranscript.
