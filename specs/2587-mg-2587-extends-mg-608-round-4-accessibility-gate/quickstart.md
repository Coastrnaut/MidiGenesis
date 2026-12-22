# Quickstart: MG-2587

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(backlog\.r8_314\.ac0[1-7]|backlog\.mg_3525\.ac02_enter_in_lists|test_accessible_alerts|test_start_screen|test_contrast_audit)$" -j 8
```
