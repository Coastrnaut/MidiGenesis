# Quickstart: validate MG-4670

From the slot root (agent build, Ninja preset):

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests mg_studio_tests -j 5
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^core\.mcp_session_song_mg3757$" -j 8
```

Expected: `mcp_session_song_check: OK`, including the cases: B committed with the new head is refused `ws.service.stale`,
the head and A's change are unchanged, B can be committed again only to the same refusal, and C on the head commits.

Studio regression (offscreen): `QT_QPA_PLATFORM=offscreen build/windows-msvc-ninja/Release/bin/mg_studio_tests
test_composer_session staleApprovalAndUndo` passes.
