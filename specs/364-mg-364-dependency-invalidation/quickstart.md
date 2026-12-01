# Quickstart: MG-364 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "test_dependency_invalidation|core.dependency_invalidation"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.dependency_invalidation
```

Expected: in the change matrix exactly the dependent tasks and candidates are stale (reasons name kind and bars/ids),
independent ones are retained; labels survive reopen and are not duplicated; stale candidates are not offered.
