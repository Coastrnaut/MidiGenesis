# Quickstart: MG-411 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll_raster" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_" -j 16
```

Expected: `pianoroll_multitrack_check: OK` (fixture equal, identity/front-most agree with hit testing, barrier
stacking, hidden layers absent, deterministic); `test_layered_roll_raster` passes `multiTrackPixelFixture` and
`widgetUsesLayerModel`. Regenerate the fixture only deliberately:
`pianoroll_multitrack_check --write-fixture tests/fixtures/pianoroll/multitrack_drawn_notes.txt` and review the diff.
