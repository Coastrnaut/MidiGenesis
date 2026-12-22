# Quickstart: MG-2585

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(backlog\.r8_312\..*|test_panel_help|core\.shell_song_content)$" -j 8
```
Expected: all pass offscreen; no provider.
