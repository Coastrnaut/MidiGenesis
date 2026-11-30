# Quickstart: validate MG-222

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_melody_search|test_catalog|cli.catalog" --output-on-failure
ctest --preset windows-msvc-debug
cmake --build --preset windows-msvc-release -j 24; ctest --preset windows-msvc-release
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug; ctest --preset windows-msvc-core-debug
```

Expected: `test_melody_search` passes (oracle, impossible constraints, seeds, meters/keys/ranges,
signature properties, baseline fingerprints); `midigenesis catalog` prints `125 strategies`.
Regenerate fixtures only for new IDs: `build/windows-msvc/tests/Debug/catalog_tool.exe docs/catalog`, then
`git diff docs/catalog/fixtures.json` must show only added entries and the count.
