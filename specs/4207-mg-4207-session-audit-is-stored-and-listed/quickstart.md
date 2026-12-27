# Quickstart: MG-4207

Not built or run here (lead rule 2026-12-22). In the shared build:

```powershell
ctest --test-dir <drop>/build/windows-msvc-ninja -C Release -j 8 --timeout 900 -R "<plan.md test regex>"
```

Expected: the core check prints `mg4207_session_record_check: OK`; the studio test passes (Windows keeps one
transcript; other platforms keep none and the list names the cipher reason).
