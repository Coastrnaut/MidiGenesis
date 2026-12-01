# Quickstart: MG-324 Single writer queue

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.workspace_writer_standalone|test_workspace_writer" -j 16
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.workspace_writer_standalone
```

Expected: "workspace_writer_check: OK" (prints observed latency maxima) and all QtTest functions pass.
Contract: contracts/writer-queue.md.
