# Quickstart: MG-3122

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^backlog\.(rr05_0014\.ac01_view_back_bar12|cap_0570\.ac01_back_forward_view_history)$" -j 8
```
