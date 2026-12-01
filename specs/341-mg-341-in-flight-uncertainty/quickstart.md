# Quickstart: MG-341 In-flight uncertainty

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "workspace"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R workspace
```

Expected: `workspace_inflight_check: OK`; `test_workspace_crash` adds two slots (kill after send: unknown with
Retry/Abandon, no resend, acknowledged retry sends exactly one new request; kill after intent: never_sent with
Send/Abandon). See [contracts/inflight.md](contracts/inflight.md).
