# Quickstart: validate MG-4707

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests mg_studio_tests -j 5
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "factory_run|request_journal|claude_cli_studio_route|verb_reply_kept|workbench_workspace|mg4051|provider_studio|composer_session" -j 8
```

Expected: with the planted failing save every paid door counts zero requests; after recovery one request per action;
the Provider studio's real test call and batch send are refused while its mock test call runs; the factory stops with `factory.event_unsaved`; the workbench buttons are disabled for an unsaved preview.
