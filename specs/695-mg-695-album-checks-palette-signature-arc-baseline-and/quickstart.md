# Quickstart: validate MG-695

From the slot root, through the build token:

```bash
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R r6_album_(palette^|arc_shuffle^|dup_screen) -j 8 & call exit %^errorlevel%"
```

Expected: `core.r6_album_palette`, `core.r6_album_arc_shuffle`, `core.r6_album_dup_screen` pass and the existing
`core.album` and `core.album_metrics` still pass. See [contracts/album-checks.md](contracts/album-checks.md).
