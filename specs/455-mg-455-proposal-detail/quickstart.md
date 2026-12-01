# Quickstart: MG-455 Proposal detail

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.proposal_detail|test_proposal_detail_panel"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.proposal_detail
```

Expected: `proposal_detail_check: OK`. See [contracts/proposal-detail.md](contracts/proposal-detail.md).
