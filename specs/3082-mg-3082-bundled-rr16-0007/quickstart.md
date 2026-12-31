# Quickstart: MG-3082

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^backlog\.(rr16_0007\.ac01_notes100k_p95_required|cap_0010\..*)$" -j 8
```
Expected: 4 tests pass; the rr16 output prints the five notes100k p95 values.

The 33 ms promise (ruling 571), with nothing else running on the machine and the output kept as the named log:

```
<build>/Release/mg_core_tests whole_song_bench_check rr16_alone
```
