# Quickstart: MG-370 Pause and resume

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "pause_resume" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "pause_resume" -j 16
```

Expected: pausing waits for running tasks and starts nothing; pending jobs cancelled; resume keeps completed tasks,
requeues interrupted ones and leaves unknown requests pending; identical after reopen. `core.pause_resume` prints
`pause_resume_check: OK`. See [contracts/pause-resume.md](contracts/pause-resume.md).
