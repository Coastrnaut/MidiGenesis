# Quickstart: MG-335 Workspace health

```powershell
midigenesis_ws health song.mgworkspace
midigenesis_ws health song.mgworkspace --json --min-free-mb 500
```

Validation:

```powershell
ctest --preset windows-msvc-release -R "^(core\.workspace_health_standalone|test_ws_cli)$" -j 16
ctest --preset windows-msvc-core-debug -R "^core\.workspace_health_standalone$"
```

Expected: damaged copy -> exit 5 and writes refused with bytes unchanged; low space and injected disk-full -> writes
refused with identical history; recheck restores writing; held workspace reported read-only.
