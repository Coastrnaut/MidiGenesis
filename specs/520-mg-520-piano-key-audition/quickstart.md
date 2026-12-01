# Quickstart: MG-520 Piano key audition

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "key_audition|test_edit|test_studio|transport|instrument|ux\."
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -j 16
```

Expected results:

- `test_key_audition`: pressing a key plays it, and every stop path leaves the transport idle with the next read silent. Mappings, keyboard access and the accessible name all work. The song is unchanged, and the cache reports a single render.
- The track panel program box is disabled on locked tracks, and the core refuses `edit.locked`.

Manual check (owner, optional, not claimed): click the keys with a real audio device and listen.
