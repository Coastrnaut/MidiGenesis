# Quickstart: MG-428 Playhead synchronization

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "pianoroll_playhead|layered_roll_playhead|layered_roll_navigation|transport" -j 16
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R pianoroll_playhead
```

Expected: `pianoroll_playhead_check: OK`; widget/bridge test passes with 0 edits after 1,000 updates.
See [contracts/playhead-contract.md](contracts/playhead-contract.md).
