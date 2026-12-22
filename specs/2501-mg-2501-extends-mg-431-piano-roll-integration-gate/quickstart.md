# Quickstart: MG-2501

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(backlog\.r8_228\.ac01|test_layered_roll_gate|test_accessible_alerts)$" -j 8
```
