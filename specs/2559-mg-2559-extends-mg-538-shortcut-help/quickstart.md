# Quickstart: MG-2559

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(backlog\.r8_286\.ac01|test_ai_connection_wiring|test_connection_timeout_status)$" -j 8
```
