# Quickstart: MG-345 Graceful shutdown

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_shutdown|studio_shutdown|studio_autosave|studio_checkpoint|session_sqlite|test_studio$" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_shutdown|session"
```

Expected: `workspace_shutdown_check: OK` (order of steps; running → interrupted, with intent → uncertain, queued and
results unchanged; no resend; failure → not clean, no close checkpoint, nothing deleted; read-only writes nothing);
`test_studio_shutdown` passes on real temporary workspaces and legacy journals.
