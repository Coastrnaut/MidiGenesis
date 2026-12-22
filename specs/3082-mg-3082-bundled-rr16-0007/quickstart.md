# Quickstart: MG-3082

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^backlog\.(rr16_0007\.ac01_notes100k_p95_required|cap_0010\..*)$" -j 8
```
Expected: 4 tests pass; the rr16 output prints the notes100k p95.
