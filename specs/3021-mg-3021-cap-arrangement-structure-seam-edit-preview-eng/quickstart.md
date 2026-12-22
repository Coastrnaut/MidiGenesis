# Quickstart: MG-3021

```
cmake --preset windows-msvc-ninja    (new source files)
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target seam_preview_check midigenesis
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core\.seam_edit_preview$"
```

By hand: `midigenesis seam-preview --seam 1 --out <new folder> <song.mgproj>` then open the audition files in any MIDI
player at the window start tick from seam-preview.json.
