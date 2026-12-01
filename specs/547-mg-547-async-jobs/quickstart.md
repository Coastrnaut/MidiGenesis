# Quickstart: MG-547 Async jobs

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.jobs|test_async_jobs|test_studio_autosave" -j 16
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.jobs
```

Expected: the core check prints peak running <= workers, 0 cancelled bodies run, cancel-to-stop p50/p95/max; the GUI test
prints UI turnaround p50/p95 under saturation and job states; logs saved under `.autonomy/evidence/MG-547/`.
