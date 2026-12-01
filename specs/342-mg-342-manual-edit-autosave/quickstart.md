# Quickstart: MG-342 Manual edit autosave

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_autosave|studio_autosave|workspace_document_bridge|document_workspace" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R workspace_autosave
```

Expected: `workspace_autosave_check: OK` (one edit -> one version after 500 ms simulated; burst of 10 -> 1 version;
500 preview updates -> 0 writes; badge "saved" only when its version equals the stored head; failure kept and
retried; locked refusal discards); `test_studio_autosave` passes on a real workspace folder.
