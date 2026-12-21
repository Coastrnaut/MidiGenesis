# Quickstart: MG-1535

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0180\.ac01_"
```

Expected `accompany_check: OK`: 92 BPM and 92-then-76 BPM parts give accompaniments with the same bar times, the
planted arpeggio's strong-beat notes are all chord tones, the bass plays roots, refusals carry their codes, and the
planted fixed-120 accompaniment fails the tempo check.
