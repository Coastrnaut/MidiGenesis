# Quickstart: MG-503 Candidate annotations

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.candidate_annotations|test_candidate_annotations_sqlite|test_candidate_annotation_panel"
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.candidate_annotations
```

Expected: `candidate_annotations_check: OK`; the SQLite reopen test and the panel test pass. See
[contracts/candidate-annotations.md](contracts/candidate-annotations.md).
