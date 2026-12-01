# Quickstart: MG-334 Library integration

```powershell
midigenesis_ws library rebuild --index $env:TEMP\songs.library.json --root D:\Songs
midigenesis_ws library opened D:\Songs\demo.mgworkspace --index $env:TEMP\songs.library.json
midigenesis_ws library list --index $env:TEMP\songs.library.json --recent 5
# after moving the folder:
midigenesis_ws library resolve wsp_... --index $env:TEMP\songs.library.json --root D:\Songs
```

Validation:

```powershell
ctest --preset windows-msvc-release -R "^(core\.workspace_library_standalone|test_ws_cli)$" -j 16
ctest --preset windows-msvc-core-debug -R "^core\.workspace_library_standalone$"
```

Expected: rebuild after deletion lists every song; moves resolve; copies are ambiguous; a different workspace at the
old location is rejected; crashed and unfinished sessions are marked; workspace files are byte-identical.
