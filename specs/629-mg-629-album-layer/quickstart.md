# Quickstart: Album layer (MG-629)

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "^(core\.album|workspace\.album_cli)$"
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "^core\.album$"
```

Manual run (Release build tree, workspace in a scratch folder):

```powershell
midigenesis_ws create W --title "Lantern Hours"
midigenesis_ws album set W --file tests/fixtures/album/album.json
midigenesis_ws album add-track W --mgl tests/fixtures/album/03_squall_line.mgl --id squall-line --base <token>
# ... the other three tracks
midigenesis_ws album sequence W --apply --base <token>
midigenesis_ws album check W --json
midigenesis_ws album export W --out OUT
```

Expected: the sequence is ignition, long-watch, squall-line, first-light; check `pass: true`; OUT holds 4 .mid,
4 .mgl and manifest.json.
