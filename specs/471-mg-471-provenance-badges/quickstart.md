# Quickstart: MG-471 Provenance badges

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "agentviz|provenance_badge|proposal_detail" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "agentviz|proposal_detail"
```

Expected: `agentviz_provenance_badges_check: OK` (every kind from stored records; mock and replay never a model; zero
writes), the badge label test passes, and the MG-455 proposal detail and MG-468 card checks still pass. See
[contract](contracts/provenance-badges.md).
