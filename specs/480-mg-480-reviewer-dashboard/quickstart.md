# Quickstart: MG-480 Reviewer dashboard

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.reviewer_dashboard|test_reviewer_dashboard_panel"
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.reviewer_dashboard
```

Expected: `reviewer_dashboard_check: OK`. See [contracts/reviewer-dashboard.md](contracts/reviewer-dashboard.md).
