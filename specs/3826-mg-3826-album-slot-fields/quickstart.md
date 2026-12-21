# Quickstart

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "mg_3826"
```

Expected: `backlog.mg_3826.ac01_album_slot_fields` passes. By hand: put the fields of the
[contract](contracts/album-slot-fields.md) into an album file, `studio album create --file`, add a song, `studio album check`.
