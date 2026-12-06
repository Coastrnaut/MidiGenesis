# Quickstart: MG-878

```
cmake --build --preset agent-ninja-release
ctest --preset agent-ninja-release -R "^(cli\.r6_compose_empty_folder|cli\.midi_export_missing_input|cli\.r6_migration_note|cli\.r6_exit_codes_exact)$"
```
Expected: 4 tests pass. By hand: `midigenesis_ws compose out/nope ...` exits 3 and `out/nope` does not exist;
`midigenesis_ws create out/nope --title T` then exits 0. `midigenesis_ws import song.mgproj --into ws` prints
`migration: mgproj formatVersion 1 -> workspace schema 10; nothing dropped`.
