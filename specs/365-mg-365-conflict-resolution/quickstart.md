# Quickstart: MG-365 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "test_conflict_resolution|core.conflict_resolution"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.conflict_resolution
```

Expected: each conflict kind staged for review with its reason and nothing stored; a disjoint candidate rebased,
revalidated and approvable with the intervening edit preserved; re-runs add nothing.
