# Quickstart: validate MG-4704

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests mg_studio_tests -j 5
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(core\.(collaborative_mode|autonomous_mode|mg4207_session_record_standalone)|backlog\.mg_4147\.)" -j 8
```

Expected: the partial, semantic, fast-forward, decision-kind and re-merge promotion cases pass; the old and new session
records load; after a reopen an offline-engine proposal is announced as "offline engines". Studio (offscreen): promote a
draft with a note locked on main and read the left-out line.
