# Quickstart: MG-3013

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(core\.role_completion|core\.workspace_session_record_standalone|backlog\.cap_3013\..*|test_composer_session|test_approval_inbox_panel|test_proposal_detail_panel|test_ai_song_flow)$" -j 8
```
Expected: all pass, offline only.
