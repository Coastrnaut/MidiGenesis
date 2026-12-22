# Quickstart: MG-3061

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_layered_roll_focus
set QT_QPA_PLATFORM=offscreen
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^test_layered_roll_focus$"
```

Expected: all slots pass, including `undoAfterTrackSwitchKeepsTrack`.
