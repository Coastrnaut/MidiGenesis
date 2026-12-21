# Quickstart

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis_ws
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "mg_3823|album.stage_contract"
midigenesis_ws studio album stage --help
```

Expected: `backlog.mg_3823.ac01_album_stage_command` and `album.stage_contract` pass; the help lists every record field.
